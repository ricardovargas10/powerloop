#pragma once

#include "../Base.h"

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

        void limpar() { for (auto* b : { &hp, &dc, &meio, &lp }) b->reset(); }
        void ajustar (double fs, float ganho, float tom, float vol) { setup (fs, ganho / 100.0f, tom / 100.0f, (vol - 50.0f) * 0.24f); }
    };
}
