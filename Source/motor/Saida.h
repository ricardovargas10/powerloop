#pragma once

#include "Base.h"

namespace efx
{
    // Limitador da saída: abaixo do limite, o som passa intacto. Um pico acima dele abaixa o volume na hora, sem atraso,
    // e o volume volta devagar. Valor inválido vira silêncio, para nunca chegar no ouvido.
    struct Limitador
    {
        static constexpr float limite = 0.89f;     // −1 dB
        float ganho = 1, volta = 0.0003f;
        int segura = 0, tempoSegura = 960;

        void prepare (double fs)
        {
            ganho = 1; segura = 0;
            volta = (float) (1.0 - std::exp (-1.0 / (0.12 * fs)));
            tempoSegura = (int) (0.02 * fs);       // segura entre um pico e outro do grave: sem isso, o volume treme e distorce
        }

        void process (float& l, float& r) noexcept
        {
            if (! std::isfinite (l) || ! std::isfinite (r)) l = r = 0.0f;
            const float pico = juce::jmax (std::abs (l), std::abs (r));
            const float maximo = pico > limite ? limite / pico : 1.0f;
            if (maximo <= ganho)      { ganho = maximo; if (maximo < 1.0f) segura = tempoSegura; }
            else if (segura > 0)      --segura;
            else if (ganho < 1.0f)    { ganho = juce::jmin (maximo, ganho + (1.0f - ganho) * volta); if (ganho > 0.9999f) ganho = juce::jmin (maximo, 1.0f); }
            l *= ganho; r *= ganho;
        }
    };
}
