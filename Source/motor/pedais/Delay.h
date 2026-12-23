#pragma once

#include "../Base.h"

namespace efx
{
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

        float repete = 0.3f, mix = 0.25f;

        void ajustar (double fs, float bpm, float tempo, float repeticoes, float quanto)
        {
            const float beat = 60.0f / juce::jlimit (40.0f, 240.0f, bpm);
            const float notes[5] = { 0.25f, 0.5f, 0.75f, 1.0f, 2.0f };
            setTime (beat * notes[juce::jlimit (0, 4, (int) std::round (tempo / 100.0f * 4))] * (float) fs);
            repete = repeticoes / 100.0f * 0.85f;
            mix = quanto / 100.0f;
        }
    };
}
