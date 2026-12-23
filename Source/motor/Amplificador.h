#pragma once

#include "Base.h"

namespace efx
{
    // Uma oitava abaixo (duas leituras que se cruzam numa memória curta)
    struct OctaveDown
    {
        std::vector<float> buf;
        int mask = 0, w = 0;
        float phase = 0, inc = 0, win = 0;
        Biquad lp1, lp2;

        void prepare (double fs)
        {
            buf.assign (16384, 0.0f);
            mask = (int) buf.size() - 1;
            win = (float) (0.035 * fs);          // janela de 35 ms
            inc = 0.5f / win;                    // metade da velocidade = uma oitava abaixo
            lp1.lowPass (fs, 2800); lp2.lowPass (fs, 2800);
            lp1.reset(); lp2.reset();
        }

        float read (float delay) const noexcept
        {
            const float pos = (float) w - delay;
            const int i = (int) std::floor (pos);
            const float f = pos - (float) i;
            const float a = buf[(size_t) (i & mask)], b = buf[(size_t) ((i + 1) & mask)];
            return a + (b - a) * f;
        }

        float process (float x) noexcept
        {
            buf[(size_t) w] = x;
            const float p2 = phase + 0.5f >= 1.0f ? phase - 0.5f : phase + 0.5f;
            const float g1 = std::sin (pi * phase), g2 = std::sin (pi * p2);
            const float y = read (phase * win + 1) * g1 * g1 + read (p2 * win + 1) * g2 * g2;

            phase += inc;
            if (phase >= 1.0f) phase -= 1.0f;
            w = (w + 1) & mask;
            return lp2.process (lp1.process (y)) * 1.4f;
        }
    };

    // Amplificador e caixa simulada. A entrada (pre) roda em 4x; o tom e a caixa, na taxa da placa.
    struct Amplificador
    {
        Biquad preHp, estagioHp, semDc, grave, medio, agudo, presenca, caixa[6];
        float ganho = 1, repoe = 1, bias = 0.2f, volume = 1;
        int canal = 1;

        void limpar()
        {
            for (auto* b : { &preHp, &estagioHp, &semDc, &grave, &medio, &agudo, &presenca }) b->reset();
            for (auto& c : caixa) c.reset();
        }

        void ajustar (double fs, double osFs, bool baixo, float qualCanal, float g, float gr, float me, float ag, float pr, float vol)
        {
            canal = juce::jlimit (0, 2, (int) std::round (qualCanal));
            const float base[3] = { -2.0f, 14.0f, 22.0f }, range[3] = { 18.0f, 24.0f, 28.0f };
            const float makeup[3] = { 4.0f, 1.0f, 0.4f };
            ganho = dbToGain (base[canal] + g / 100.0f * range[canal] - (baixo ? 4.0f : 0.0f));
            bias = canal == 0 ? 0.05f : 0.25f;
            repoe = makeup[canal];
            preHp.highPass (osFs, baixo ? 35.0 : (canal == 0 ? 70.0 : 140.0));
            estagioHp.highPass (osFs, 250);

            semDc.highPass (fs, 25);
            grave.shelf (fs, baixo ? 80 : 120, (gr - 50) * 0.3, false);
            medio.peak (fs, baixo ? 500 : 700, 0.8, (me - 50) * 0.3);
            agudo.shelf (fs, baixo ? 2500 : 3000, (ag - 50) * 0.3, true);
            presenca.shelf (fs, 5000, (pr - 50) * 0.2, true);
            volume = dbToGain (-30.0f + vol * 0.36f);

            if (baixo)
            {
                caixa[0].highPass (fs, 40); caixa[1].peak (fs, 90, 1.0, 3); caixa[2].peak (fs, 600, 1.0, -2);
                caixa[3].peak (fs, 1800, 1.2, 2); caixa[4].lowPass (fs, 3500); caixa[5].lowPass (fs, 3800);
            }
            else
            {
                caixa[0].highPass (fs, 85); caixa[1].peak (fs, 115, 1.0, 3); caixa[2].peak (fs, 400, 1.0, -3);
                caixa[3].peak (fs, 2500, 1.5, 3); caixa[4].lowPass (fs, 5000); caixa[5].lowPass (fs, 5600);
            }
        }

        float pre (float s) noexcept
        {
            float w = preHp.process (s) * ganho;
            w = softClip (w, bias);
            if (canal == 2)
                w = softClip (estagioHp.process (w) * 3.5f, 0.1f);
            return w * repoe;
        }

        float tomECaixa (float s) noexcept
        {
            float w = semDc.process (s);
            w = agudo.process (medio.process (grave.process (w)));
            w = presenca.process (w) * volume;
            for (auto& c : caixa) w = c.process (w);
            return w;
        }
    };
}
