#pragma once

#include "../Base.h"

namespace efx
{
    // Phaser: o som passa por filtros que só mudam a fase e volta a se somar ao original. Os vales que surgem andam devagar
    // pelo timbre. Suave: 4 filtros. Intenso: 8. O ciclo do lado direito fica um quarto de volta à frente do esquerdo.
    struct Phaser
    {
        static constexpr int maximo = 8;
        struct Lado { float z[maximo] {}, volta = 0, a = 0, aPasso = 0; };
        Lado e, d;
        double fs = 48000;
        float fase = 0, inc = 0, prof = 0, profAlvo = 0.6f, res = 0, resAlvo = 0.3f, tipo = 0, suave = 0.001f;
        bool intenso = false;
        int conta = 0;

        void prepare (double sr)
        {
            fs = sr; fase = 0; prof = profAlvo; res = resAlvo; tipo = intenso ? 1.0f : 0.0f;
            suave = (float) (1.0 - std::exp (-1.0 / (0.020 * fs)));
            limpar();
        }
        void limpar() { e = {}; d = {}; conta = 0; e.a = coeficiente (0); d.a = coeficiente (0.25f); }

        // onde estão os vales: de 220 Hz a 220 Hz x 2^(4 x profundidade)
        float coeficiente (float avanco) const noexcept
        {
            const float s = 0.5f - 0.5f * std::cos (2 * pi * (fase + avanco)), f = 220.0f * std::exp2 (4.0f * prof * s), t = std::tan (pi * juce::jmin (f, (float) fs * 0.4f) / (float) fs);
            return (t - 1) / (t + 1);
        }

        float lado (Lado& q, float x) noexcept
        {
            q.a += q.aPasso;
            float y = x + q.volta, meio = 0;
            for (int i = 0; i < maximo; ++i)
            {
                const float v = q.a * y + q.z[i];
                q.z[i] = y - q.a * v; y = v;
                if (i == 3) meio = y;
            }
            const float w = meio + (y - meio) * tipo;
            q.volta = std::tanh (w * 0.8f) * 1.25f * res;
            return (x + w) * 0.72f * (1.0f - 0.28f * res);
        }

        void process (float xl, float xr, float& l, float& r) noexcept
        {
            if ((conta++ & 15) == 0)      // os filtros mudam em rampas de 16 amostras
            {
                e.aPasso = (coeficiente (0) - e.a) / 16.0f; d.aPasso = (coeficiente (0.25f) - d.a) / 16.0f;
                fase += inc * 16.0f; if (fase >= 1.0f) fase -= 1.0f;
            }
            prof += (profAlvo - prof) * suave; res += (resAlvo - res) * suave; tipo += ((intenso ? 1.0f : 0.0f) - tipo) * suave;
            l = lado (e, xl); r = lado (d, xr);
        }

        void ajustar (float modo, float velocidade, float profundidade, float ressonancia)
        {
            intenso = modo > 0.5f;
            inc = (float) (0.08 * std::pow (75.0, velocidade / 100.0) / fs);      // 0,08 a 6 Hz
            profAlvo = profundidade / 100.0f; resAlvo = ressonancia / 100.0f * 0.72f;
        }
    };
}
