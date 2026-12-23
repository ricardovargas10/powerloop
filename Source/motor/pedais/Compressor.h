#pragma once

#include "../Base.h"

namespace efx
{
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

        // sustentação = quanto segura; ataque lento deixa a palhetada passar
        void ajustar (float sustentacao, float ataque, float nivel)
        {
            const float sust = sustentacao / 100.0f;
            const float thr = -18.0f - sust * 30.0f, razao = 3.0f + sust * 7.0f;
            const float ref = -20.0f;   // palhetada firme na placa do PC: sai no mesmo volume, e o que é fraco sobe
            const float repoe = ref > thr ? (ref - thr) * (1.0f - 1.0f / razao) : 0.0f;
            setup (thr, razao, repoe + (nivel - 50.0f) * 0.24f);
            setTimes (1.0f + ataque / 100.0f * 39.0f, 160.0f);
        }
    };
}
