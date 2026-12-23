#pragma once

#include "../Base.h"

namespace efx
{
    // Reverb de mola: três molas. Em cada uma, uma sequência de filtros atrasa mais os agudos que os graves
    // (é o que dá o som de mola) e o resultado volta para a entrada, refletindo de uma ponta à outra.
    struct ReverbMola
    {
        static constexpr int secoes = 64, kMax = 32;

        struct Mola
        {
            float mem[kMax][secoes] {};
            int k = 6, pos = 0;
            Linha laco;
            Biquad lp[3], hp;
            float atraso = 1500, volta = 0.7f, entrada = 0.5f, fase = 0, inc = 0, mod = 4;

            void prepare (double fs, double ms, double hz)
            {
                k = juce::jlimit (2, kMax, (int) std::lround (fs / 8000.0));   // molas não passam de uns 4 kHz
                const double corte = 0.92 * fs / (2.0 * k), qs[3] = { 0.518, 0.707, 1.932 };
                for (int i = 0; i < 3; ++i) lp[i].lowPass (fs, corte, qs[i]);
                hp.highPass (fs, 90);
                atraso = (float) (ms * 0.001 * fs);
                mod = (float) (0.00010 * fs); inc = (float) (hz / fs);
                laco.prepare ((int) atraso + 64);
                limpar();
            }

            void limpar()
            {
                for (auto& linhaMem : mem) for (auto& v : linhaMem) v = 0;
                for (auto& f : lp) f.reset();
                hp.reset(); laco.limpar(); pos = 0;
            }

            float process (float x) noexcept
            {
                constexpr float coef = 0.62f;
                fase += inc; if (fase >= 1.0f) fase -= 1.0f;
                float y = x * entrada - volta * laco.ler (atraso + mod * std::sin (2 * pi * fase));
                float* m = mem[pos];
                for (int s = 0; s < secoes; ++s)
                {
                    const float v = m[s], u = y - coef * v;
                    m[s] = u;
                    y = coef * u + v;
                }
                if (++pos >= k) pos = 0;
                for (auto& f : lp) y = f.process (y);
                y = hp.process (y);
                laco.escrever (std::tanh (y));
                return y;
            }
        };

        Mola a, b, c;
        Biquad entra, tomL, tomR;
        double fs = 48000;

        void prepare (double sr)
        {
            fs = sr;
            a.prepare (fs, 33, 0.31); b.prepare (fs, 41, 0.43); c.prepare (fs, 37, 0.23);
            entra.highPass (fs, 140); entra.reset(); tomL.reset(); tomR.reset();
        }

        void limpar() { a.limpar(); b.limpar(); c.limpar(); entra.reset(); tomL.reset(); tomR.reset(); }

        void setup (float decaimento, float tom)
        {
            const double t60 = 0.9 * std::pow (4.5, (double) decaimento);   // 0,9 a 4 s
            for (auto* m : { &a, &b, &c })
            {
                m->volta = (float) std::pow (10.0, -3.0 * (m->atraso / fs + 0.003) / t60);
                m->entrada = std::sqrt (1.0f - m->volta * m->volta);   // cauda longa não aumenta o volume
            }
            const double f = 1300.0 * std::pow (4.0, (double) tom);
            tomL.lowPass (fs, f); tomR.lowPass (fs, f);
        }

        void process (float x, float& l, float& r) noexcept
        {
            x = entra.process (x);
            const float meio = c.process (x) * 0.7f;
            l = tomL.process (a.process (x) + meio);
            r = tomR.process (b.process (x) + meio);
        }

        float mix = 0.3f;

        void ajustar (float decaimento, float tom, float quanto)
        {
            setup (decaimento / 100.0f, tom / 100.0f);
            mix = quanto / 100.0f * 0.8f;
        }
    };
}
