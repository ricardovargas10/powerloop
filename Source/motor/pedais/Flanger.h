#pragma once

#include "../Base.h"

namespace efx
{
    // Flanger: uma cópia com atraso bem curto, que varia devagar e volta para a entrada. Com a intensidade alta, o som ganha
    // o tom metálico de avião passando. Os dois lados ficam um quarto de ciclo separados.
    struct Flanger
    {
        struct Lado { Linha linha; Biquad hp, lp; float volta = 0; };
        Lado e, d;
        double fs = 48000;
        float fase = 0, inc = 0, prof = 0, profMeio = 0, profAlvo = 0.6f, inten = 0, intenAlvo = 0.5f, suave = 0.001f;

        void prepare (double sr)
        {
            fs = sr; fase = 0; prof = profMeio = profAlvo; inten = intenAlvo;
            suave = (float) (1.0 - std::exp (-1.0 / (0.030 * fs)));
            for (auto* q : { &e, &d }) { q->linha.prepare ((int) (fs * 0.012)); q->hp.highPass (fs, 120); q->lp.lowPass (fs, 7500); }
            limpar();
        }
        void limpar() { for (auto* q : { &e, &d }) { q->linha.limpar(); q->hp.reset(); q->lp.reset(); q->volta = 0; } }

        void guardar (float l, float r) noexcept { e.linha.escrever (l); d.linha.escrever (r); e.volta = d.volta = 0; }      // desligado: só mantém a memória em dia

        float lado (Lado& q, float x, float avanco) noexcept
        {
            q.linha.escrever (x + q.volta);
            const float s = 0.5f - 0.5f * std::cos (2 * pi * (fase + avanco));
            const float ms = 0.45f + prof * 7.0f * s * s;      // passa mais tempo perto do zero, onde o efeito aparece mais
            const float w = q.lp.process (q.linha.ler (juce::jmax (1.0f, ms * 0.001f * (float) fs)));
            q.volta = std::tanh (q.hp.process (w) * inten);
            return (x + w * (1.0f - 0.25f * inten)) * 0.74f * (1.0f - 0.18f * inten);
        }

        void process (float xl, float xr, float& l, float& r) noexcept
        {
            profMeio += (profAlvo - profMeio) * suave; prof += (profMeio - prof) * suave; inten += (intenAlvo - inten) * suave;
            fase += inc; if (fase >= 1.0f) fase -= 1.0f;
            l = lado (e, xl, 0); r = lado (d, xr, 0.25f);
        }

        void ajustar (float velocidade, float profundidade, float intensidade)
        {
            inc = (float) (0.05 * std::pow (100.0, velocidade / 100.0) / fs);      // 0,05 a 5 Hz
            profAlvo = profundidade / 100.0f; intenAlvo = intensidade / 100.0f * 0.86f;
        }
    };
}
