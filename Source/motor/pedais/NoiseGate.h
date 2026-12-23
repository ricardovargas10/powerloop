#pragma once

#include "../Base.h"

namespace efx
{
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

        void ajustar (float limite, float soltura) { setup (-80.0f + limite * 0.8f, 20.0f + soltura * 2.8f); }
    };
}
