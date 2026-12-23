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

    // Compressor simples (segura os picos e sobe o resto)
    struct Compressor
    {
        float env = 0, att = 0.01f, rel = 0.0005f, thrDb = -20, ratio = 3, makeup = 1;
        double fs = 48000;

        void prepare (double sr, float attackMs = 5, float releaseMs = 120) { fs = sr; setTimes (attackMs, releaseMs); env = 0; }

        void setTimes (float attackMs, float releaseMs)
        {
            att = (float) (1.0 - std::exp (-1.0 / (juce::jmax (0.1f, attackMs) * 0.001 * fs)));
            rel = (float) (1.0 - std::exp (-1.0 / (juce::jmax (1.0f, releaseMs) * 0.001 * fs)));
        }

        void setup (float thresholdDb, float r, float makeupDb) { thrDb = thresholdDb; ratio = juce::jmax (1.0f, r); makeup = dbToGain (makeupDb); }

        float process (float x) noexcept
        {
            const float a = std::abs (x);
            env += (a - env) * (a > env ? att : rel);
            const float db = 20.0f * std::log10 (env + 1.0e-9f);
            const float over = db - thrDb;
            const float g = over > 0 ? dbToGain (-over * (1.0f - 1.0f / ratio)) : 1.0f;
            return x * g * makeup;
        }
    };

    // Filtro de estado variável: dá o passa-faixa e o passa-baixa juntos, e aguenta mexer na frequência o tempo todo
    struct Svf
    {
        float ic1 = 0, ic2 = 0, g = 0.1f, k = 0.5f;

        void setup (double fs, double f, double q)
        {
            g = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (f, fs * 0.45) / fs);
            k = (float) (1.0 / q);
        }

        void reset() noexcept { ic1 = ic2 = 0; }

        // bp sai normalizado (pico 1 na frequência central)
        void process (float x, float& lp, float& bp) noexcept
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + g * a1 * v3;
            const float v2 = ic2 + g * v1;
            ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
            lp = v2; bp = v1 * k;
        }
    };

    // Wah wah: um filtro com ressonância que passeia entre o grave e o agudo.
    // Automático: abre com a força da palhetada. Parado: fica na posição escolhida.
    struct WahWah
    {
        Svf f, f2;
        double fs = 48000;
        float ganho = 2.4f;
        float env = 0, att = 0.1f, rel = 0.001f, glide = 0.01f, pos = 0.4f;
        float base = 0.4f, sens = 0.6f, q = 4.0f;
        bool automatico = true;
        int cnt = 0;

        void prepare (double sr)
        {
            fs = sr;
            att = (float) (1.0 - std::exp (-1.0 / (0.003 * fs)));
            rel = (float) (1.0 - std::exp (-1.0 / (0.18 * fs)));
            glide = (float) (1.0 - std::exp (-1.0 / (0.010 * fs)));
            f.reset(); f2.reset(); env = 0; pos = base; cnt = 0;
            ajusta();
        }

        void ajusta()
        {
            const double fc = 360.0 * std::pow (2600.0 / 360.0, (double) pos);
            f.setup (fs, fc, q);
            f2.setup (fs, fc * 1.3, 0.707);
        }

        float process (float x) noexcept
        {
            const float a = std::abs (x);
            env += (a - env) * (a > env ? att : rel);

            float alvo = base;
            if (automatico)
            {
                const float db = 20.0f * std::log10 (env + 1.0e-6f);
                const float forca = juce::jlimit (0.0f, 1.0f, (db + 46.0f) / 30.0f);   // nota fraca → forte
                alvo = juce::jlimit (0.0f, 1.0f, base + forca * sens);
            }
            pos += (alvo - pos) * glide;
            if ((++cnt & 15) == 0) ajusta();

            float lp, bp, l2, b2;
            f.process (x, lp, bp);
            f2.process (x, l2, b2);
            return l2 + bp * ganho;
        }
    };
}

#include "EfeitosEstereo.h"

namespace efx
{
    // Saturação: o som de uma entrada de mesa ou amplificador no limite. Palhetada leve sai limpa, forte satura.
    // Dois estágios (um suave e um mais seco) e volume compensado: subir o ganho não aumenta o volume.
    struct Saturacao
    {
        Biquad hp, dc, meio, lp;
        float g = 1, nivel = 1;

        static float seco (float x) noexcept { const float a = std::abs (x); return x / std::cbrt (1.0f + a * a * a); }

        void setup (double fs, float ganho, float tom, float nivelDb)
        {
            hp.highPass (fs, 70); dc.highPass (fs, 30); meio.peak (fs, 900, 0.7, 2.5);
            lp.lowPass (fs, 2200.0 * std::pow (4.0, (double) tom));
            g = dbToGain (2.0f + ganho * 34.0f);
            constexpr float ref = 0.12f;   // palhetada firme
            // com muito ganho o som fica mais cheio e sustenta mais: desconta para o volume percebido não subir
            nivel = ref / seco (softClip (ref * g, 0.18f) * 1.7f) * dbToGain (nivelDb - 7.0f * ganho * ganho);
        }

        float process (float x) noexcept
        {
            const float w = dc.process (softClip (hp.process (x) * g, 0.18f)) * 1.7f;
            return lp.process (meio.process (seco (w))) * nivel;
        }
    };
}

// Corrente completa da guitarra:
// gate → (baixo) → wah wah → compressor → fuzz → distorção solo → distorção → saturação → amp → caixa
// → chorus → eco → delay → reverb de mola → reverb   (do chorus em diante, em estéreo)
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
        wahOn, wahModo, wahPosicao, wahSens, wahIntens,
        compOn, compSust, compAtaque, compNivel,
        fuzzOn, fuzzSust, fuzzTom, fuzzVolume,
        soloOn, soloModo, soloDrive, soloTom, soloNivel,
        satOn, satGanho, satTom, satNivel,
        chorusOn, chorusModo, chorusVel, chorusProf, chorusNivel,
        ecoOn, ecoModo, ecoTempo, ecoRep, ecoMix,
        molaOn, molaDecai, molaTom, molaMix,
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
            "modo.baixo", "bpm",
            "wah.on", "wah.modo", "wah.posicao", "wah.sens", "wah.intens",
            "comp.on", "comp.sust", "comp.ataque", "comp.nivel",
            "fuzz.on", "fuzz.sust", "fuzz.tom", "fuzz.volume",
            "solo.on", "solo.modo", "solo.drive", "solo.tom", "solo.nivel",
            "sat.on", "sat.ganho", "sat.tom", "sat.nivel",
            "chorus.on", "chorus.modo", "chorus.vel", "chorus.prof", "chorus.nivel",
            "eco.on", "eco.modo", "eco.tempo", "eco.rep", "eco.mix",
            "mola.on", "mola.decai", "mola.tom", "mola.mix"
        };

        for (int i = 0; i < numParams; ++i)
            if (id == names[i]) return i;

        return -1;
    }

    GuitarChain()
    {
        const float defaults[numParams] = { 1, 45, 30,   0, 65, 50, 70,   1, 62, 40, 25,   1, 55, 45, 30,
                                            1, 0, 62, 55, 48, 60, 40, 70,   0, 92,     // amp sempre limpo (canal 0)
                                            0, 0, 35, 60, 50,                         // wah wah (desligado)
                                            0, 55, 30, 50,                            // compressor
                                            0, 60, 45, 55,                            // fuzz
                                            0, 0, 55, 55, 55,                         // distorção solo
                                            0, 45, 55, 50,                            // saturação
                                            0, 0, 30, 50, 50,                         // chorus
                                            0, 0, 28, 35, 30,                         // eco
                                            0, 40, 60, 30 };                          // reverb de mola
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

        wah.prepare (fs);
        comp.prepare (fs, 10, 150);
        chorus.prepare (fs); eco.prepare (fs); mola.prepare (fs);
        molaResto = 0;
        for (auto* f : { &fGate, &fDist, &fDelay, &fRev, &fAmp, &fAmpPre, &fBass, &fWah, &fComp, &fFuzz, &fSolo, &fSat, &fChorus, &fEco, &fMola }) f->prepare (fs);
        fSat.value = p[satOn] > 0.5f; fChorus.value = p[chorusOn] > 0.5f; fEco.value = p[ecoOn] > 0.5f; fMola.value = p[molaOn] > 0.5f;
        fWah.value = p[wahOn] > 0.5f; fComp.value = p[compOn] > 0.5f; fFuzz.value = p[fuzzOn] > 0.5f; fSolo.value = p[soloOn] > 0.5f;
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

            // wah wah
            const float wv = fWah.next (p[wahOn] > 0.5f);
            if (wv > 0) { const float w = wah.process (s); s += (w - s) * wv; }

            // compressor
            const float cv = fComp.next (p[compOn] > 0.5f);
            if (cv > 0) { const float c = comp.process (s); s += (c - s) * cv; }

            x[i] = s;
        }

        // distorção e pré do amp em 4x (som mais limpo, sem chiado digital)
        juce::dsp::AudioBlock<float> block (mono.getArrayOfWritePointers(), 1, (size_t) n);
        auto up = oversampler->processSamplesUp (block);
        float* u = up.getChannelPointer (0);
        const int un = (int) up.getNumSamples();
        const bool distWanted = p[distOn] > 0.5f, ampWanted = p[ampOn] > 0.5f;
        const bool fuzzWanted = p[fuzzOn] > 0.5f, soloWanted = p[soloOn] > 0.5f, satWanted = p[satOn] > 0.5f;

        for (int i = 0; i < un; ++i)
        {
            float s = u[i];

            // fuzz: dois estágios bem saturados e o tom que tira o meio
            const float fz = osFade (fFuzz, fFuzzOs, i, fuzzWanted);
            if (fz > 0)
            {
                float w = std::tanh (fzHp1.process (s) * fuzzGain);
                w = std::tanh (fzHp2.process (fzLp1.process (w)) * 6.0f);
                w = fzLp2.process (w);
                const float grave = fzTomLp.process (w), agudo = fzTomHp.process (w);
                w = (grave * (1.0f - fuzzTomMix) + agudo * fuzzTomMix * 1.5f) * fuzzVol;
                s += (w - s) * fz;
            }

            // distorção solo: chave "Solo" realça o meio pro solo aparecer
            const float so = osFade (fSolo, fSoloOs, i, soloWanted);
            if (so > 0)
            {
                float w = soHp.process (s);
                if (soloMeio) w = soMid.process (w);
                w *= soloGain;
                w = w > 0 ? std::tanh (w) : std::tanh (w * 0.85f) / 0.85f;   // um pouco diferente em cima e embaixo
                w = soLp2.process (soLp.process (w)) * soloLevel;
                s += (w - s) * so;
            }

            // pedal de distorção
            const float d = distFadeAt (i, distWanted);
            if (d > 0)
            {
                float w = distHp.process (s) * distGain;
                w = efx::softClip (w, 0.15f);
                w = distLp2.process (distLp.process (w)) * distLevel;
                s += (w - s) * d;
            }

            // saturação
            const float sa = osFade (fSat, fSatOs, i, satWanted);
            if (sa > 0) s += (sat.process (s) - s) * sa;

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
        const bool chorusWanted = p[chorusOn] > 0.5f, ecoWanted = p[ecoOn] > 0.5f, molaWanted = p[molaOn] > 0.5f;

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

            // chorus: daqui em diante o som é estéreo
            float sl = s, sr = s;
            const float cf = fChorus.next (chorusWanted);
            if (cf > 0)
            {
                const float ch = cf * cf * (3.0f - 2.0f * cf);   // entra e sai em curva: a cópia pode estar em outra fase
                float wl, wr;
                chorus.process (s, wl, wr);
                sl += (wl - s) * ch; sr += (wr - s) * ch;
            }
            else chorus.guardar (s);

            // eco (as repetições continuam soando depois de desligar)
            {
                float el, er;
                eco.process ((sl + sr) * 0.5f * fEco.next (ecoWanted), el, er);
                sl += el * ecoWet; sr += er * ecoWet;
            }

            // delay (as repetições continuam soando depois de desligar)
            const float dl = fDelay.next (p[delayOn] > 0.5f);
            const float dw = delay.process ((sl + sr) * 0.5f * dl, delayFeedback) * delayWet;
            sl += dw; sr += dw;

            // reverb de mola: depois de desligar, a cauda termina e as molas param de ser calculadas
            const float mo = fMola.next (molaWanted);
            if (mo > 0) molaResto = (int) (fs * 5);
            if (molaResto > 0)
            {
                float ml, mr;
                mola.process ((sl + sr) * 0.5f * mo, ml, mr);
                sl += ml * molaWet; sr += mr * molaWet;
                if (--molaResto == 0) mola.limpar();
            }

            const float rv = fRev.next (p[revOn] > 0.5f);
            left[(size_t) i] = sl * rv;
            right[(size_t) i] = sr * rv;
            outL[i] = sl; outR[i] = sr;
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
    static float osFade (efx::Fade& f, float& held, int i, bool on) { if ((i & 3) == 0) held = f.next (on); return held; }
    float ampFadeAt (int i, bool on)  { if ((i & 3) == 0) fAmpOs = fAmpPre.next (on); return fAmpOs; }

    std::vector<efx::Biquad*> allFilters()
    {
        std::vector<efx::Biquad*> v { &distHp, &distLp, &distLp2, &preHp, &stageHp, &dcBlock, &bassF, &midF, &trebleF, &presF,
                                      &fzHp1, &fzLp1, &fzHp2, &fzLp2, &fzTomLp, &fzTomHp, &soHp, &soMid, &soLp, &soLp2,
                                      &sat.hp, &sat.dc, &sat.meio, &sat.lp };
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

        // wah wah
        wah.automatico = v (wahModo) < 0.5f;
        wah.base = v (wahPosicao) / 100.0f;
        wah.sens = v (wahSens) / 100.0f * 0.9f;
        wah.q = 2.0f + v (wahIntens) / 100.0f * 7.0f;
        wah.ganho = 2.2f + v (wahIntens) / 100.0f * 2.4f;

        // compressor: sustentação = quanto segura; ataque lento deixa a palhetada passar
        {
            const float sust = v (compSust) / 100.0f;
            const float thr = -18.0f - sust * 30.0f, ratio = 3.0f + sust * 7.0f;
            const float ref = -20.0f;   // palhetada firme na placa do PC: sai no mesmo volume, e o que é fraco sobe
            const float repoe = ref > thr ? (ref - thr) * (1.0f - 1.0f / ratio) : 0.0f;
            comp.setup (thr, ratio, repoe + (v (compNivel) - 50.0f) * 0.24f);
            comp.setTimes (1.0f + v (compAtaque) / 100.0f * 39.0f, 160.0f);
        }

        // fuzz
        fzHp1.highPass (osFs, 90); fzLp1.lowPass (osFs, 6000);
        fzHp2.highPass (osFs, 110); fzLp2.lowPass (osFs, 5500);
        fzTomLp.lowPass (osFs, 650); fzTomHp.highPass (osFs, 1200);
        fuzzGain = efx::dbToGain (18.0f + v (fuzzSust) * 0.3f);
        fuzzTomMix = v (fuzzTom) / 100.0f;
        fuzzVol = efx::dbToGain (-41.0f + v (fuzzVolume) * 0.36f);

        // distorção solo
        soloMeio = v (soloModo) > 0.5f;
        soHp.highPass (osFs, 100);
        soMid.peak (osFs, 900, 0.9, 9);
        soloGain = efx::dbToGain (16.0f + v (soloDrive) * 0.36f + (soloMeio ? 3.0f : 0.0f));
        const double soTom = 1400.0 * std::pow (5.0, v (soloTom) / 100.0);
        soLp.lowPass (osFs, soTom); soLp2.lowPass (osFs, soTom * 1.6);
        soloLevel = efx::dbToGain (-41.0f + v (soloNivel) * 0.34f - (soloMeio ? 2.0f : 0.0f));

        // saturação
        sat.setup (osFs, v (satGanho) / 100.0f, v (satTom) / 100.0f, (v (satNivel) - 50.0f) * 0.24f);

        // chorus, eco e reverb de mola
        chorus.setup (v (chorusModo) > 0.5f, v (chorusVel) / 100.0f, v (chorusProf) / 100.0f, (v (chorusNivel) - 50.0f) * 0.12f);
        eco.setup (juce::jlimit (0, 2, (int) std::round (v (ecoModo))), 0.060f + v (ecoTempo) / 100.0f * 1.190f, v (ecoRep) / 100.0f);
        ecoWet = v (ecoMix) / 100.0f;
        mola.setup (v (molaDecai) / 100.0f, v (molaTom) / 100.0f);
        molaWet = v (molaMix) / 100.0f * 0.8f;

        // amplificador
        bassMode = v (modoBaixo) > 0.5f;
        channel = juce::jlimit (0, 2, (int) std::round (v (ampCanal)));
        const float gain = v (ampGanho);
        const float base[3] = { -2.0f, 14.0f, 22.0f }, range[3] = { 18.0f, 24.0f, 28.0f };
        const float makeup[3] = { 4.0f, 1.0f, 0.4f };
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
    efx::Fade fGate, fDist, fDelay, fRev, fAmp, fAmpPre, fBass, fWah, fComp, fFuzz, fSolo, fSat, fChorus, fEco, fMola;
    float fDistOs = 0, fAmpOs = 0, fFuzzOs = 0, fSoloOs = 0, fSatOs = 0;
    efx::Saturacao sat;
    efx::Chorus chorus;
    efx::Eco eco;
    efx::ReverbMola mola;
    float ecoWet = 0.3f, molaWet = 0.3f;
    int molaResto = 0;
    efx::WahWah wah;
    efx::Compressor comp;
    bool octaveWarm = false, bassMode = false;

    efx::Biquad distHp, distLp, distLp2, preHp, stageHp, dcBlock, bassF, midF, trebleF, presF, cab[6];
    float distGain = 1, distLevel = 1, preGain = 1, preMakeup = 1, bias = 0.2f, ampVol = 1;
    efx::Biquad fzHp1, fzLp1, fzHp2, fzLp2, fzTomLp, fzTomHp, soHp, soMid, soLp, soLp2;
    float fuzzGain = 1, fuzzTomMix = 0.5f, fuzzVol = 1, soloGain = 1, soloLevel = 1;
    bool soloMeio = false;
    float delayFeedback = 0.3f, delayWet = 0.25f, revWet = 0.3f;
    int channel = 1;
};
