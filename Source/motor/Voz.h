#pragma once

#include "Base.h"
#include "pedais/NoiseGate.h"
#include "pedais/Compressor.h"
#include "pedais/Delay.h"

// Microfone: canal de voz (limpeza, compressor, tom, efeitos) e canal de violão (som natural).
// Tudo roda na thread de áudio, sem alocar memória depois do prepare.

namespace efx
{
    // Muda a altura (duas leituras que se cruzam numa memória curta)
    struct PitchShift
    {
        std::vector<float> buf;
        int mask = 0, w = 0;
        float phase = 0, win = 1000, ratio = 1;

        void prepare (double fs)
        {
            buf.assign ((size_t) juce::nextPowerOfTwo ((int) (0.12 * fs)), 0.0f);
            mask = (int) buf.size() - 1;
            win = (float) (0.04 * fs);
            w = 0; phase = 0;
        }

        float read (float delay) const noexcept
        {
            const float pos = (float) w - delay;
            const int i = (int) std::floor (pos);
            const float f = pos - (float) i;
            const float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
            return a + (b - a) * f;
        }

        float process (float x) noexcept
        {
            buf[(size_t) w] = x;
            const bool up = ratio > 1.0f;
            auto atraso = [this, up] (float ph) { return (up ? 1.0f - ph : ph) * win + 2.0f; };
            const float p2 = phase + 0.5f >= 1.0f ? phase - 0.5f : phase + 0.5f;
            const float g1 = std::sin (pi * phase), g2 = std::sin (pi * p2);
            const float y = read (atraso (phase)) * g1 * g1 + read (atraso (p2)) * g2 * g2;
            phase += std::abs (1.0f - ratio) / win;
            if (phase >= 1.0f) phase -= 1.0f;
            w = (w + 1) & mask;
            return y;
        }
    };

    // Dobra: duas cópias atrasadinhas e balançando, uma de cada lado
    struct Dobra
    {
        std::vector<float> buf;
        int mask = 0, w = 0;
        float lfo = 0, lfoInc = 0, fs = 48000;

        void prepare (double sr)
        {
            fs = (float) sr;
            buf.assign ((size_t) juce::nextPowerOfTwo ((int) (0.06 * sr)), 0.0f);
            mask = (int) buf.size() - 1;
            w = 0; lfo = 0;
            lfoInc = (float) (2.0 * juce::MathConstants<double>::pi * 0.35 / sr);
        }

        float read (float delay) const noexcept
        {
            const float pos = (float) w - delay;
            const int i = (int) std::floor (pos);
            const float f = pos - (float) i;
            const float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
            return a + (b - a) * f;
        }

        void process (float x, float& l, float& r) noexcept
        {
            buf[(size_t) w] = x;
            l = read ((0.017f + 0.0016f * std::sin (lfo)) * fs);
            r = read ((0.025f + 0.0016f * std::sin (lfo + 1.7f)) * fs);
            lfo += lfoInc;
            if (lfo > 2.0f * pi) lfo -= 2.0f * pi;
            w = (w + 1) & mask;
        }
    };
}

// ---------- voz ----------
class VozChain
{
public:
    enum Param { efeitos, mudo, limpeza, compressor, grave, medio, agudo, reverb, eco, volume, dobra, harmonia, zoeira, numParams };

    static int paramIndex (const juce::String& id)
    {
        static const juce::String names[] = {
            "voz.on", "voz.mudo", "voz.limpeza", "voz.compressor", "voz.grave", juce::String::fromUTF8 ("voz.médio"),
            "voz.agudo", "voz.reverb", "voz.eco", "voz.volume", "voz.dobra", "voz.harmonia", "voz.zoeira"
        };
        for (int i = 0; i < numParams; ++i)
            if (id == names[i]) return i;
        return -1;
    }

    VozChain()
    {
        // os mesmos valores que a tela começa
        const float d[numParams] = { 1, 0, 50, 45, 50, 50, 55, 20, 10, 75, 35, 0, 0 };
        for (int i = 0; i < numParams; ++i) p[i].store (d[i]);
    }

    void setParam (int i, float v) { if (i >= 0 && i < numParams && std::isfinite (v)) { p[i].store (juce::jlimit (0.0f, 100.0f, v)); ++version; } }
    bool quebrou() const { return quebrado.load(); }

    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        left.assign ((size_t) juce::jmax (64, maxBlock), 0.0f);
        right = left;
        gate.prepare (fs);
        comp.prepare (fs);
        harm.prepare (fs); zoeiraPitch.prepare (fs);
        dobraFx.prepare (fs);
        delay.prepare (fs);
        sala.setSampleRate (fs); sala.reset();
        fEfeitos.prepare (fs); fMudo.prepare (fs);
        fEfeitos.value = p[efeitos] > 0.5f; fMudo.value = p[mudo] > 0.5f ? 0.0f : 1.0f;
        seen = version.load();
        botoes.tempo = 0.030;
        botoes.jaNoLugar (p);
        update();
        quebrado = false;
        for (auto* b : { &hp, &eqG, &eqM, &eqA, &zBp1, &zBp2, &zPk, &zShelf, &robCombLp }) b->reset();
        carrier = 0;
        robBuf.assign ((size_t) juce::nextPowerOfTwo ((int) (0.02 * fs)), 0.0f);
        robW = 0;
    }

    // mono entra, estéreo sai
    void process (const float* in, float* outL, float* outR, int n)
    {
        if (const int v = version.load(); seen != v)
        {
            seen = v;
            botoes.pedir (p, fs, [] (int i) { return i != efeitos && i != mudo && i != harmonia && i != zoeira; });
            update();
        }
        for (int feito = 0; feito < n && ! quebrado; )
        {
            int m = n - feito;
            if (botoes.andando()) { m = juce::jmin (m, botoes.bloco); botoes.andar(); update(); }
            bloco (in != nullptr ? in + feito : nullptr, outL + feito, outR + feito, m);
            if (! efx::tudoFinito (outL + feito, m) || ! efx::tudoFinito (outR + feito, m)) quebrado = true;
            feito += m;
        }
        if (quebrado) { juce::FloatVectorOperations::clear (outL, n); juce::FloatVectorOperations::clear (outR, n); }
    }

private:
    void bloco (const float* in, float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float entrou = in != nullptr ? in[i] : 0.0f;
            float s = hp.process (std::isfinite (entrou) ? entrou : 0.0f);

            if (limpezaOn) s = gate.process (s);
            if (compOn) s = comp.process (s);
            s = eqA.process (eqM.process (eqG.process (s)));

            const float fx = fEfeitos.next (p[efeitos] > 0.5f);
            float l = s, r = s;

            if (fx > 0)
            {
                float z = zoeiraProcess (s);
                float h = harmOn ? harm.process (z) * 0.55f : 0.0f;
                float dl = 0, dr = 0;
                if (dobraAmt > 0) dobraFx.process (z, dl, dr);
                float wl = z + h + dl * dobraAmt, wr = z + h + dr * dobraAmt;
                l += (wl - l) * fx;
                r += (wr - r) * fx;
            }

            // eco e reverb (a cauda continua depois de desligar)
            const float ecoIn = (l + r) * 0.5f * fx * ecoAmt;
            const float e = delay.process (ecoIn, 0.35f);
            l += e; r += e;

            const float m = fMudo.next (p[mudo] < 0.5f) * vol;
            left[(size_t) i] = (l + r) * 0.5f * fx * revAmt;
            right[(size_t) i] = left[(size_t) i];
            outL[i] = l * m;
            outR[i] = r * m;
        }

        sala.processStereo (left.data(), right.data(), n);
        const float m = fMudo.value * vol;
        for (int i = 0; i < n; ++i)
        {
            outL[i] += left[(size_t) i] * m;
            outR[i] += right[(size_t) i] * m;
        }
    }

    float zoeiraProcess (float s) noexcept
    {
        switch (zMode)
        {
            case 1:   // rádio
                return std::tanh (zBp2.process (zBp1.process (s)) * 2.5f) * 0.55f;
            case 2:   // megafone
                return std::tanh (zPk.process (zBp2.process (zBp1.process (s))) * 9.0f) * 0.3f;
            case 3:   // robô: modulação + eco metálico curtinho
            {
                carrier += carrierInc; if (carrier > 2.0f * efx::pi) carrier -= 2.0f * efx::pi;
                const float rm = s * std::sin (carrier) * 1.6f;
                const int d = (int) (0.0085 * fs);
                const float back = robBuf[(size_t) ((robW - d) & ((int) robBuf.size() - 1))];
                const float y = rm + robCombLp.process (back) * 0.55f;
                robBuf[(size_t) robW] = y;
                robW = (robW + 1) & ((int) robBuf.size() - 1);
                return y;
            }
            case 4:   // voz grossa
            case 5:   // voz fina
                return zShelf.process (zoeiraPitch.process (s));
            default:
                return s;
        }
    }

    void update()
    {
        auto v = [this] (Param i) { return botoes.agora[i]; };

        hp.highPass (fs, 80);

        // limpeza: tira o chiado quando você não está falando
        limpezaOn = v (limpeza) > 1;
        gate.setup (-75.0f + v (limpeza) * 0.4f, 150.0f);

        compOn = v (compressor) > 1;
        const float c = v (compressor) / 100.0f;
        comp.setup (-6.0f - c * 26.0f, 2.0f + c * 4.0f, c * 10.0f);

        eqG.shelf (fs, 150, (v (grave) - 50) * 0.24, false);
        eqM.peak (fs, 1000, 0.8, (v (medio) - 50) * 0.2);
        eqA.shelf (fs, 5000, (v (agudo) - 50) * 0.24, true);

        revAmt = v (reverb) / 100.0f * 1.4f;
        ecoAmt = v (eco) / 100.0f * 0.8f;
        delay.setTime ((float) (0.3 * fs));
        vol = efx::dbToGain ((v (volume) - 75.0f) * 0.4f);
        dobraAmt = v (dobra) / 100.0f * 0.7f;

        const int h = juce::jlimit (0, 3, (int) std::round (v (harmonia)));
        harmOn = h > 0;
        const float ratios[4] = { 1.0f, 1.2599f, 1.4983f, 2.0f };   // 3ª maior, 5ª, oitava
        harm.ratio = ratios[h];

        zMode = juce::jlimit (0, 5, (int) std::round (v (zoeira)));
        if (zMode == 1) { zBp1.highPass (fs, 450); zBp2.lowPass (fs, 3200); }
        if (zMode == 2) { zBp1.highPass (fs, 650); zBp2.lowPass (fs, 2600); zPk.peak (fs, 1500, 1.2, 6); }
        if (zMode == 3) { robCombLp.lowPass (fs, 3000); carrierInc = (float) (2.0 * juce::MathConstants<double>::pi * 70.0 / fs); }
        if (zMode == 4) { zoeiraPitch.ratio = 0.74f; zShelf.shelf (fs, 200, 4, false); }
        if (zMode == 5) { zoeiraPitch.ratio = 1.45f; zShelf.shelf (fs, 300, -3, false); }

        juce::Reverb::Parameters rp;
        rp.roomSize = 0.6f; rp.damping = 0.45f; rp.wetLevel = 0.33f; rp.dryLevel = 0.0f; rp.width = 1.0f;
        sala.setParameters (rp);
    }

    std::atomic<float> p[numParams];
    std::atomic<int> version { 0 };
    int seen = -1;
    efx::Botoes<numParams, 8> botoes;
    std::atomic<bool> quebrado { false };
    double fs = 48000;

    efx::Biquad hp, eqG, eqM, eqA, zBp1, zBp2, zPk, zShelf, robCombLp;
    efx::Gate gate;
    efx::Compressor comp;
    efx::PitchShift harm, zoeiraPitch;
    efx::Dobra dobraFx;
    efx::Delay delay;
    efx::Fade fEfeitos, fMudo;
    juce::Reverb sala;
    std::vector<float> left, right, robBuf;
    int robW = 0, zMode = 0;
    float carrier = 0, carrierInc = 0;
    bool limpezaOn = true, compOn = true, harmOn = false;
    float revAmt = 0.3f, ecoAmt = 0.1f, vol = 1, dobraAmt = 0.25f;
};

// ---------- violão no microfone: som natural ----------
class ViolaoChain
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        hp.highPass (fs, 75);
        caixa.peak (fs, 250, 1.0, -3);     // tira o som de "caixa" do microfone perto do violão
        brilho.shelf (fs, 4500, 2, true);
        comp.prepare (fs, 8, 150);
        comp.setup (-20, 3, 4);
        for (auto* b : { &hp, &caixa, &brilho }) b->reset();
    }

    void process (const float* in, float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float s = comp.process (brilho.process (caixa.process (hp.process (in != nullptr ? in[i] : 0.0f))));
            outL[i] = outR[i] = s;
        }
    }

private:
    double fs = 48000;
    efx::Biquad hp, caixa, brilho;
    efx::Compressor comp;
};
