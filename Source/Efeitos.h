#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>

// Peças de som da pedaleira (fase 2): filtros, noise gate, oitava abaixo, distorção,
// amplificador com caixa, delay e reverb. Tudo roda na thread de áudio, sem alocar memória.

namespace efx
{
    constexpr float pi = 3.14159265358979f;

    inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

    // Filtro biquad (fórmulas RBJ)
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() noexcept { z1 = z2 = 0; }

        void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
        {
            b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0);
            a1 = (float) (na1 / na0); a2 = (float) (na2 / na0);
        }

        void lowPass (double fs, double f, double q = 0.707)
        {
            f = juce::jmin (f, fs * 0.45);
            const double w = 2 * juce::MathConstants<double>::pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
            set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
        }

        void highPass (double fs, double f, double q = 0.707)
        {
            const double w = 2 * juce::MathConstants<double>::pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
            set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
        }

        void peak (double fs, double f, double q, double db)
        {
            const double A = std::pow (10.0, db / 40), w = 2 * juce::MathConstants<double>::pi * f / fs,
                         c = std::cos (w), al = std::sin (w) / (2 * q);
            set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
        }

        void shelf (double fs, double f, double db, bool high)
        {
            const double A = std::pow (10.0, db / 40), w = 2 * juce::MathConstants<double>::pi * f / fs,
                         c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;

            if (high)
                set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                     (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
            else
                set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                     (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
        }
    };

    // Liga/desliga sem estalo: vai de 0 a 1 em ~10 ms
    struct Fade
    {
        float value = 0, step = 0.002f;
        void prepare (double fs) { step = (float) (1.0 / (0.010 * fs)); }
        float next (bool on) noexcept
        {
            value = on ? juce::jmin (1.0f, value + step) : juce::jmax (0.0f, value - step);
            return value;
        }
    };

    // Noise gate: fecha quando a guitarra fica abaixo do limite
    struct Gate
    {
        double fs = 48000;
        float env = 0, gain = 1, thrOpen = 0.006f, thrClose = 0.003f, attack = 0.02f, release = 0.0005f;
        int hold = 0, holdLen = 480;

        void prepare (double sr) { fs = sr; holdLen = (int) (0.015 * fs); attack = (float) (1.0 - std::exp (-1.0 / (0.0007 * fs))); }

        void setup (float thresholdDb, float releaseMs)
        {
            thrOpen = dbToGain (thresholdDb);
            thrClose = thrOpen * 0.5f;   // 6 dB de folga: não fica abrindo e fechando
            release = (float) (1.0 - std::exp (-1.0 / (releaseMs * 0.001 * fs)));
        }

        float process (float x) noexcept
        {
            const float a = std::abs (x);
            env = a > env ? a : env * 0.9995f;

            float target = gain > 0.5f ? 1.0f : 0.0f;
            if (env > thrOpen)            { target = 1; hold = holdLen; }
            else if (env < thrClose)      { if (hold > 0) --hold; else target = 0; }

            gain += (target - gain) * (target > gain ? attack : release);
            return x * gain;
        }
    };

    // Uma oitava abaixo (duas leituras que se cruzam numa memória curta)
    struct OctaveDown
    {
        std::vector<float> buf;
        int mask = 0, w = 0;
        float phase = 0, inc = 0, win = 0;
        Biquad lp1, lp2;

        void prepare (double fs)
        {
            buf.assign (16384, 0.0f);
            mask = (int) buf.size() - 1;
            win = (float) (0.035 * fs);          // janela de 35 ms
            inc = 0.5f / win;                    // metade da velocidade = uma oitava abaixo
            lp1.lowPass (fs, 2800); lp2.lowPass (fs, 2800);
            lp1.reset(); lp2.reset();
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
            const float p2 = phase + 0.5f >= 1.0f ? phase - 0.5f : phase + 0.5f;
            const float g1 = std::sin (pi * phase), g2 = std::sin (pi * p2);
            const float y = read (phase * win + 1) * g1 * g1 + read (p2 * win + 1) * g2 * g2;

            phase += inc;
            if (phase >= 1.0f) phase -= 1.0f;
            w = (w + 1) & mask;
            return lp2.process (lp1.process (y)) * 1.4f;
        }
    };

    // Delay com repetições, no tempo da bateria
    struct Delay
    {
        std::vector<float> buf;
        int w = 0, size = 0;
        float cur = 0, target = 0, glide = 0.0005f;
        Biquad lp, hp;

        void prepare (double fs)
        {
            size = (int) (fs * 3.0);
            buf.assign ((size_t) size, 0.0f);
            w = 0;
            lp.lowPass (fs, 3500); hp.highPass (fs, 120);
            lp.reset(); hp.reset();
            glide = (float) (1.0 - std::exp (-1.0 / (0.05 * fs)));
        }

        void setTime (float samples)
        {
            target = juce::jlimit (1.0f, (float) size - 2, samples);
            if (cur <= 0) cur = target;
        }

        float process (float in, float feedback) noexcept
        {
            cur += (target - cur) * glide;
            float pos = (float) w - cur;
            if (pos < 0) pos += (float) size;
            const int i = (int) pos;
            const float f = pos - (float) i;
            const float a = buf[(size_t) i], b = buf[(size_t) ((i + 1) % size)];
            const float out = a + (b - a) * f;

            buf[(size_t) w] = in + hp.process (lp.process (out)) * feedback;
            if (++w >= size) w = 0;
            return out;
        }
    };

    // Curvas de saturação
    inline float softClip (float x, float bias) noexcept { return std::tanh (x + bias) - std::tanh (bias); }
}

// Corrente completa da guitarra: gate → (baixo) → distorção → amp → caixa → delay → reverb
class GuitarChain
{
public:
    enum Param
    {
        gateOn, gateLimite, gateSoltura,
        distOn, distDrive, distTom, distNivel,
        delayOn, delayTempo, delayRep, delayMix,
        revOn, revTamanho, revTom, revMix,
        ampOn, ampCanal, ampGanho, ampGrave, ampMedio, ampAgudo, ampPresenca, ampVolume,
        modoBaixo, bpm,
        numParams
    };

    static int paramIndex (const juce::String& id)
    {
        static const char* names[] = {
            "gate.on", "gate.limite", "gate.soltura",
            "dist.on", "dist.drive", "dist.tom", "dist.nivel",
            "delay.on", "delay.tempo", "delay.rep", "delay.mix",
            "rev.on", "rev.tamanho", "rev.tom", "rev.mix",
            "amp.on", "amp.canal", "amp.ganho", "amp.grave", "amp.medio", "amp.agudo", "amp.presenca", "amp.volume",
            "modo.baixo", "bpm"
        };

        for (int i = 0; i < numParams; ++i)
            if (id == names[i]) return i;

        return -1;
    }

    GuitarChain()
    {
        const float defaults[numParams] = { 1, 45, 30,   1, 65, 50, 70,   1, 62, 40, 25,   1, 55, 45, 30,
                                            1, 0, 62, 55, 48, 60, 40, 70,   0, 92 };   // amp sempre limpo (canal 0)
        for (int i = 0; i < numParams; ++i) p[i].store (defaults[i]);
    }

    void setParam (int index, float v)
    {
        if (index < 0 || index >= numParams) return;
        p[index].store (v);
        ++version;
    }

    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        maxBlock = juce::jmax (maxBlock, 64);

        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, false);
        oversampler->initProcessing ((size_t) maxBlock);
        osFs = fs * 4;

        mono.setSize (1, maxBlock, false, true, false);
        left.resize ((size_t) maxBlock); right.resize ((size_t) maxBlock);
        blockSize = maxBlock;

        gate.prepare (fs);
        octave.prepare (fs);
        delay.prepare (fs);
        reverb.setSampleRate (fs);
        reverb.reset();

        for (auto* f : { &fGate, &fDist, &fDelay, &fRev, &fAmp, &fAmpPre, &fBass }) f->prepare (fs);
        fGate.value = p[gateOn] > 0.5f; fDist.value = p[distOn] > 0.5f; fAmp.value = fAmpPre.value = p[ampOn] > 0.5f;
        fBass.value = p[modoBaixo] > 0.5f; fDelay.value = p[delayOn] > 0.5f; fRev.value = p[revOn] > 0.5f;

        seenVersion = -1;
        update();
        for (auto* b : allFilters()) b->reset();
    }

    int maxBlockSize() const { return blockSize; }

    // processa um bloco mono e devolve esquerda/direita
    void process (const float* in, float* outL, float* outR, int n)
    {
        if (seenVersion != version.load()) update();

        float* x = mono.getWritePointer (0);

        for (int i = 0; i < n; ++i)
        {
            float s = in != nullptr ? in[i] : 0.0f;

            // noise gate
            const float g = fGate.next (p[gateOn] > 0.5f);
            const float gated = gate.process (s);
            s += (gated - s) * g;

            // baixo: uma oitava abaixo
            const float b = fBass.next (bassMode);
            if (b > 0 || octaveWarm)
            {
                const float o = octave.process (s);
                s += (o - s) * b;
                octaveWarm = b > 0;
            }

            x[i] = s;
        }

        // distorção e pré do amp em 4x (som mais limpo, sem chiado digital)
        juce::dsp::AudioBlock<float> block (mono.getArrayOfWritePointers(), 1, (size_t) n);
        auto up = oversampler->processSamplesUp (block);
        float* u = up.getChannelPointer (0);
        const int un = (int) up.getNumSamples();
        const bool distWanted = p[distOn] > 0.5f, ampWanted = p[ampOn] > 0.5f;

        for (int i = 0; i < un; ++i)
        {
            float s = u[i];

            // pedal de distorção
            const float d = distFadeAt (i, distWanted);
            if (d > 0)
            {
                float w = distHp.process (s) * distGain;
                w = efx::softClip (w, 0.15f);
                w = distLp2.process (distLp.process (w)) * distLevel;
                s += (w - s) * d;
            }

            // pré do amplificador
            const float a = ampFadeAt (i, ampWanted);
            if (a > 0)
            {
                float w = preHp.process (s) * preGain;
                w = efx::softClip (w, bias);
                if (channel == 2)
                    w = efx::softClip (stageHp.process (w) * 3.5f, 0.1f);
                s += (w * preMakeup - s) * a;
            }

            u[i] = s;
        }

        oversampler->processSamplesDown (block);

        for (int i = 0; i < n; ++i)
        {
            float s = x[i];

            // tonalidade do amp + caixa
            const float a = fAmp.next (ampWanted);
            if (a > 0)
            {
                float w = dcBlock.process (s);
                w = trebleF.process (midF.process (bassF.process (w)));
                w = presF.process (w) * ampVol;
                for (auto& c : cab) w = c.process (w);
                s += (w - s) * a;
            }

            // delay (as repetições continuam soando depois de desligar)
            const float dl = fDelay.next (p[delayOn] > 0.5f);
            s += delay.process (s * dl, delayFeedback) * delayWet;

            left[(size_t) i] = s * fRev.next (p[revOn] > 0.5f);
            right[(size_t) i] = left[(size_t) i];
            outL[i] = outR[i] = s;
        }

        // reverb estéreo (a cauda também continua depois de desligar)
        reverb.processStereo (left.data(), right.data(), n);

        for (int i = 0; i < n; ++i)
        {
            outL[i] += left[(size_t) i] * revWet;
            outR[i] += right[(size_t) i] * revWet;
        }
    }

private:
    // os fades da parte 4x andam a cada 4 amostras
    float distFadeAt (int i, bool on) { if ((i & 3) == 0) fDistOs = fDist.next (on); return fDistOs; }
    float ampFadeAt (int i, bool on)  { if ((i & 3) == 0) fAmpOs = fAmpPre.next (on); return fAmpOs; }

    std::vector<efx::Biquad*> allFilters()
    {
        std::vector<efx::Biquad*> v { &distHp, &distLp, &distLp2, &preHp, &stageHp, &dcBlock, &bassF, &midF, &trebleF, &presF };
        for (auto& c : cab) v.push_back (&c);
        return v;
    }

    // recalcula filtros e ganhos quando algum botão muda
    void update()
    {
        seenVersion = version.load();
        auto v = [this] (Param i) { return p[i].load(); };

        gate.setup (-80.0f + v (gateLimite) * 0.8f, 20.0f + v (gateSoltura) * 2.8f);

        // distorção
        distHp.highPass (osFs, 120);
        distGain = efx::dbToGain (v (distDrive) * 0.46f);
        const double tone = 800.0 * std::pow (10.0, v (distTom) / 100.0 * 1.0);
        distLp.lowPass (osFs, tone); distLp2.lowPass (osFs, tone * 1.5);
        distLevel = efx::dbToGain (-38.0f + v (distNivel) * 0.32f);

        // amplificador
        bassMode = v (modoBaixo) > 0.5f;
        channel = juce::jlimit (0, 2, (int) std::round (v (ampCanal)));
        const float gain = v (ampGanho);
        const float base[3] = { 10.0f, 14.0f, 22.0f }, range[3] = { 18.0f, 24.0f, 28.0f };
        const float makeup[3] = { 2.8f, 1.0f, 0.4f };
        preGain = efx::dbToGain (base[channel] + gain / 100.0f * range[channel] - (bassMode ? 4.0f : 0.0f));
        bias = channel == 0 ? 0.05f : 0.25f;
        preMakeup = makeup[channel];
        preHp.highPass (osFs, bassMode ? 35.0 : (channel == 0 ? 70.0 : 140.0));
        stageHp.highPass (osFs, 250);

        dcBlock.highPass (fs, 25);
        bassF.shelf (fs, bassMode ? 80 : 120, (v (ampGrave) - 50) * 0.3, false);
        midF.peak (fs, bassMode ? 500 : 700, 0.8, (v (ampMedio) - 50) * 0.3);
        trebleF.shelf (fs, bassMode ? 2500 : 3000, (v (ampAgudo) - 50) * 0.3, true);
        presF.shelf (fs, 5000, (v (ampPresenca) - 50) * 0.2, true);
        ampVol = efx::dbToGain (-30.0f + v (ampVolume) * 0.36f);

        // caixa simulada
        if (bassMode)
        {
            cab[0].highPass (fs, 40); cab[1].peak (fs, 90, 1.0, 3); cab[2].peak (fs, 600, 1.0, -2);
            cab[3].peak (fs, 1800, 1.2, 2); cab[4].lowPass (fs, 3500); cab[5].lowPass (fs, 3800);
        }
        else
        {
            cab[0].highPass (fs, 85); cab[1].peak (fs, 115, 1.0, 3); cab[2].peak (fs, 400, 1.0, -3);
            cab[3].peak (fs, 2500, 1.5, 3); cab[4].lowPass (fs, 5000); cab[5].lowPass (fs, 5600);
        }

        // delay no tempo da bateria
        const float beat = 60.0f / juce::jlimit (40.0f, 240.0f, v (bpm));
        const float notes[5] = { 0.25f, 0.5f, 0.75f, 1.0f, 2.0f };
        delay.setTime (beat * notes[juce::jlimit (0, 4, (int) std::round (v (delayTempo) / 100.0f * 4))] * (float) fs);
        delayFeedback = v (delayRep) / 100.0f * 0.85f;
        delayWet = v (delayMix) / 100.0f;

        // reverb
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.3f + v (revTamanho) / 100.0f * 0.68f;
        rp.damping = 1.0f - v (revTom) / 100.0f;
        rp.wetLevel = 0.33f;
        rp.dryLevel = 0.0f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        revWet = v (revMix) / 100.0f * 1.2f;
    }

    std::atomic<float> p[numParams];
    std::atomic<int> version { 0 };
    int seenVersion = -1;

    double fs = 48000, osFs = 192000;
    int blockSize = 0;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> mono;
    std::vector<float> left, right;

    efx::Gate gate;
    efx::OctaveDown octave;
    efx::Delay delay;
    juce::Reverb reverb;
    efx::Fade fGate, fDist, fDelay, fRev, fAmp, fAmpPre, fBass;
    float fDistOs = 0, fAmpOs = 0;
    bool octaveWarm = false, bassMode = false;

    efx::Biquad distHp, distLp, distLp2, preHp, stageHp, dcBlock, bassF, midF, trebleF, presF, cab[6];
    float distGain = 1, distLevel = 1, preGain = 1, preMakeup = 1, bias = 0.2f, ampVol = 1;
    float delayFeedback = 0.3f, delayWet = 0.25f, revWet = 0.3f;
    int channel = 1;
};
