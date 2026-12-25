#pragma once

#include "../Base.h"

namespace efx
{
    // Tremolo: o volume sobe e desce. Suave: em onda. Cortado: liga e desliga, com as pontas arredondadas para não estalar.
    struct Tremolo
    {
        double fs = 48000;
        float fase = 0, inc = 0, prof = 0, profAlvo = 0.6f, tipo = 0, nivel = 1, nivelAlvo = 1, suave = 0.001f;
        bool cortado = false;

        void prepare (double sr)
        {
            fs = sr; fase = 0; prof = profAlvo; nivel = nivelAlvo; tipo = cortado ? 1.0f : 0.0f;
            suave = (float) (1.0 - std::exp (-1.0 / (0.020 * fs)));
        }

        // o ganho da amostra, o mesmo nos dois lados
        float process() noexcept
        {
            prof += (profAlvo - prof) * suave; nivel += (nivelAlvo - nivel) * suave; tipo += ((cortado ? 1.0f : 0.0f) - tipo) * suave;
            const float s = std::cos (2 * pi * fase), onda = 0.5f + 0.5f * s, corte = 0.5f + 0.5f * std::tanh (s * 9.0f);
            fase += inc; if (fase >= 1.0f) fase -= 1.0f;
            return (1.0f - prof * (1.0f - (onda + (corte - onda) * tipo))) * nivel * (1.0f + 0.45f * prof);      // o volume médio fica perto do original
        }

        void ajustar (float modo, float velocidade, float profundidade, float vol)
        {
            cortado = modo > 0.5f;
            inc = (float) (1.0 * std::pow (12.0, velocidade / 100.0) / fs);      // 1 a 12 Hz
            profAlvo = profundidade / 100.0f; nivelAlvo = dbToGain ((vol - 50.0f) * 0.12f);
        }
    };
}
