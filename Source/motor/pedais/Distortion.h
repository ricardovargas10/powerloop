#pragma once

#include "../Base.h"

namespace efx
{
    struct Distortion
    {
        Biquad hp, lp, lp2;
        float ganho = 1, nivel = 1;

        void limpar() { for (auto* b : { &hp, &lp, &lp2 }) b->reset(); }

        void ajustar (double fs, float drive, float tom, float vol)
        {
            hp.highPass (fs, 120);
            ganho = dbToGain (drive * 0.46f);
            const double corte = 800.0 * std::pow (10.0, tom / 100.0 * 1.0);
            lp.lowPass (fs, corte); lp2.lowPass (fs, corte * 1.5);
            nivel = dbToGain (-38.0f + vol * 0.32f);
        }

        float process (float s) noexcept
        {
            float w = hp.process (s) * ganho;
            w = softClip (w, 0.15f);
            return lp2.process (lp.process (w)) * nivel;
        }
    };
}
