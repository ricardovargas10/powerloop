#pragma once

#include "../Base.h"

namespace efx
{
    // Distorção solo: a chave "Solo" realça o meio para o solo aparecer
    struct DistorcaoSolo
    {
        Biquad hp, meio, lp, lp2;
        float ganho = 1, nivel = 1;
        bool solo = false;

        void limpar() { for (auto* b : { &hp, &meio, &lp, &lp2 }) b->reset(); }

        void ajustar (double fs, float modo, float drive, float tom, float vol)
        {
            solo = modo > 0.5f;
            hp.highPass (fs, 100);
            meio.peak (fs, 900, 0.9, 9);
            ganho = dbToGain (16.0f + drive * 0.36f + (solo ? 3.0f : 0.0f));
            const double corte = 1400.0 * std::pow (5.0, tom / 100.0);
            lp.lowPass (fs, corte); lp2.lowPass (fs, corte * 1.6);
            nivel = dbToGain (-41.0f + vol * 0.34f - (solo ? 2.0f : 0.0f));
        }

        float process (float s) noexcept
        {
            float w = hp.process (s);
            if (solo) w = meio.process (w);
            w *= ganho;
            w = w > 0 ? std::tanh (w) : std::tanh (w * 0.85f) / 0.85f;   // um pouco diferente em cima e embaixo
            return lp2.process (lp.process (w)) * nivel;
        }
    };
}
