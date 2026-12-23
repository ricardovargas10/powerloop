#pragma once

#include "../Base.h"

namespace efx
{
    // Wah wah: um filtro com ressonância que passeia entre o grave e o agudo.
    // Automático: abre com a força da palhetada. Parado: fica na posição escolhida.
    struct WahWah
    {
        Svf f, f2;
        double fs = 48000;
        float ganho = 2.4f;
        float env = 0, att = 0.1f, rel = 0.001f, glide = 0.01f, pos = 0.4f;
        float base = 0.4f, sens = 0.6f, q = 4.0f;
        bool automatico = true;
        int cnt = 0;

        void prepare (double sr)
        {
            fs = sr;
            att = (float) (1.0 - std::exp (-1.0 / (0.003 * fs)));
            rel = (float) (1.0 - std::exp (-1.0 / (0.18 * fs)));
            glide = (float) (1.0 - std::exp (-1.0 / (0.010 * fs)));
            f.reset(); f2.reset(); env = 0; pos = base; cnt = 0;
            ajusta();
        }

        void ajusta()
        {
            const double fc = 360.0 * std::pow (2600.0 / 360.0, (double) pos);
            f.setup (fs, fc, q);
            f2.setup (fs, fc * 1.3, 0.707);
        }

        float process (float x) noexcept
        {
            const float a = std::abs (x);
            env += (a - env) * (a > env ? att : rel);

            float alvo = base;
            if (automatico)
            {
                const float db = 20.0f * std::log10 (env + 1.0e-6f);
                const float forca = juce::jlimit (0.0f, 1.0f, (db + 46.0f) / 30.0f);   // nota fraca → forte
                alvo = juce::jlimit (0.0f, 1.0f, base + forca * sens);
            }
            pos += (alvo - pos) * glide;
            if ((++cnt & 15) == 0) ajusta();

            float lp, bp, l2, b2;
            f.process (x, lp, bp);
            f2.process (x, l2, b2);
            return l2 + bp * ganho;
        }

        void ajustar (float modo, float posicao, float abertura, float intensidade)
        {
            automatico = modo < 0.5f;
            base = posicao / 100.0f;
            sens = abertura / 100.0f * 0.9f;
            q = 2.0f + intensidade / 100.0f * 7.0f;
            ganho = 2.2f + intensidade / 100.0f * 2.4f;
        }
    };
}
