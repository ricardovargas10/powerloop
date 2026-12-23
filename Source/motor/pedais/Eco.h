#pragma once

#include "../Base.h"

namespace efx
{
    // Eco com três tipos. Analógico: cada repetição volta mais escura. Modulado: chorus só nas repetições.
    // Reverso: o que foi tocado volta de trás para frente.
    struct Eco
    {
        Linha linha;
        Biquad lpL[2], lpR[2], hp;
        double fs = 48000;
        int modo = 0, modoAlvo = 0;
        float tempo = 0, tempoAlvo = 0, glide = 0.0005f, rep = 0.3f, ganho = 1, passo = 0.002f, fase = 0, inc = 0;
        int revT = 0, revAntT = 0, revIni = 0, revAnt = 0, revI = 0, cruza = 480;

        void prepare (double sr)
        {
            fs = sr;
            linha.prepare ((int) (fs * 2.6));   // o reverso lê até 2 x 1,25 s para trás
            glide = (float) (1.0 - std::exp (-1.0 / (0.05 * fs)));
            passo = (float) (1.0 / (0.012 * fs));
            inc = (float) (0.65 / fs);
            cruza = (int) (0.012 * fs);
            hp.highPass (fs, 90);
            modo = modoAlvo; ganho = 1; fase = 0; tempo = tempoAlvo;
            filtros(); comecaReverso (true);
        }

        void setup (int m, float segundos, float repeticoes)
        {
            modoAlvo = m;
            tempoAlvo = juce::jlimit (0.02f, 1.25f, segundos) * (float) fs;
            if (tempo <= 0) tempo = tempoAlvo;
            rep = repeticoes * 0.92f;
        }

        void filtros()
        {
            const double f = modo == 0 ? 2600.0 : modo == 1 ? 3800.0 : 5200.0;
            for (auto* b : { &lpL[0], &lpR[0] }) { b->lowPass (fs, f, 0.60); b->reset(); }
            for (auto* b : { &lpL[1], &lpR[1] }) { b->lowPass (fs, f * 1.5, 0.707); b->reset(); }
            hp.reset();
        }

        void comecaReverso (bool doZero)
        {
            revAnt = doZero ? linha.w : revIni; revAntT = doZero ? 0 : revT;
            revIni = linha.w; revT = juce::jmax (2 * cruza, (int) tempoAlvo); revI = 0;
        }

        void process (float in, float& l, float& r) noexcept
        {
            // troca de tipo: abaixa, troca e sobe, sem estalo
            if (modo != modoAlvo) { ganho -= passo; if (ganho <= 0) { ganho = 0; modo = modoAlvo; filtros(); tempo = tempoAlvo; comecaReverso (true); } }
            else ganho = juce::jmin (1.0f, ganho + passo);

            if (modo == 2)
            {
                if (revI >= revT) comecaReverso (false);
                float s = linha.em (revIni - 1 - revI);
                if (revI < cruza)
                {
                    const float g = 0.5f - 0.5f * std::cos (pi * (float) revI / (float) cruza);
                    s = s * g + linha.em (revAnt - 1 - revAntT - revI) * (1.0f - g);
                }
                ++revI;
                l = r = lpL[1].process (lpL[0].process (s));
            }
            else
            {
                tempo += (tempoAlvo - tempo) * glide;
                fase += inc; if (fase >= 1.0f) fase -= 1.0f;
                const float m = modo == 1 ? std::sin (2 * pi * fase) * 0.0016f * (float) fs : 0.0f;
                l = lpL[1].process (lpL[0].process (linha.ler (tempo - 1 + m)));
                r = modo == 1 ? lpR[1].process (lpR[0].process (linha.ler (tempo - 1 - m))) : l;
            }

            const float g = ganho * ganho * (3.0f - 2.0f * ganho);
            l *= g; r *= g;
            const float volta = hp.process ((l + r) * 0.5f) * rep;
            linha.escrever (std::tanh ((in + volta) * 0.5f) * 2.0f);
        }

        float mix = 0.3f;

        void ajustar (float tipo, float atraso, float repeticoes, float quanto)
        {
            setup (juce::jlimit (0, 2, (int) std::round (tipo)), 0.060f + atraso / 100.0f * 1.190f, repeticoes / 100.0f);
            mix = quanto / 100.0f;
        }
    };
}
