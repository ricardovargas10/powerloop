#pragma once

#include "../Base.h"

namespace efx
{
    // Reverb de sala, em estéreo
    struct Reverb
    {
        juce::Reverb sala;
        float mix = 0.3f;

        void prepare (double fs) { sala.setSampleRate (fs); sala.reset(); }

        void ajustar (float tamanho, float tom, float quanto)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = 0.3f + tamanho / 100.0f * 0.68f;
            rp.damping = 1.0f - tom / 100.0f;
            rp.wetLevel = 0.33f;
            rp.dryLevel = 0.0f;
            rp.width = 1.0f;
            sala.setParameters (rp);
            mix = quanto / 100.0f * 1.2f;
        }

        void process (float* l, float* r, int n) noexcept { sala.processStereo (l, r, n); }
    };
}
