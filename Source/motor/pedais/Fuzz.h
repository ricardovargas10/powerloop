#pragma once

#include "../Base.h"

namespace efx
{
    // Fuzz: dois estágios bem saturados e o tom que tira o meio
    struct Fuzz
    {
        Biquad hp1, lp1, hp2, lp2, tomLp, tomHp;
        float ganho = 1, mistura = 0.5f, volume = 1;

        void limpar() { for (auto* b : { &hp1, &lp1, &hp2, &lp2, &tomLp, &tomHp }) b->reset(); }

        void ajustar (double fs, float sustentacao, float tom, float vol)
        {
            hp1.highPass (fs, 90); lp1.lowPass (fs, 6000);
            hp2.highPass (fs, 110); lp2.lowPass (fs, 5500);
            tomLp.lowPass (fs, 650); tomHp.highPass (fs, 1200);
            ganho = dbToGain (18.0f + sustentacao * 0.3f);
            mistura = tom / 100.0f;
            volume = dbToGain (-41.0f + vol * 0.36f);
        }

        float process (float s) noexcept
        {
            float w = std::tanh (hp1.process (s) * ganho);
            w = std::tanh (hp2.process (lp1.process (w)) * 6.0f);
            w = lp2.process (w);
            const float grave = tomLp.process (w), agudo = tomHp.process (w);
            return (grave * (1.0f - mistura) + agudo * mistura * 1.5f) * volume;
        }
    };
}
