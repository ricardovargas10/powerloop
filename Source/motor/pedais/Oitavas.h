#pragma once

#include "../Base.h"

namespace efx
{
    // Oitavas: uma voz uma oitava abaixo e outra uma acima, também em acordes. O som é dividido em 40 faixas estreitas e cada
    // uma tem a altura mudada pela fase: dobrar a fase sobe uma oitava, dividir por dois desce. Sem as emendas de quem
    // muda a altura cortando o som em pedaços. Roda em cerca de 12 kHz: a oitava de cima vai até perto de 5,5 kHz.
    struct Oitavas
    {
        static constexpr int faixas = 40;
        struct Faixa { float re = 0, im = 0, g = 0, a[3] {}, b[3] {}, antes = 0, lado = 1; };
        Faixa f[faixas];
        Biquad entra[2], saiA[3], saiB[3];
        int passo = 4, conta = 0;
        float suave = 0.01f, abaixo = 0, abaixoAlvo = 0.6f, acima = 0, acimaAlvo = 0.4f, direto = 1, diretoAlvo = 0.7f;

        void prepare (double fs)
        {
            passo = juce::jmax (1, (int) std::round (fs / 12000.0));
            const double fb = fs / passo, c = 600.0, de = std::log (60.0 + c), ate = std::log (2800.0 + c), d = (ate - de) / (faixas - 1);
            for (int k = 0; k < faixas; ++k)
            {
                const double centro = std::exp (de + d * k) - c, largura = 2.0 * d * (centro + c), r = std::exp (-juce::MathConstants<double>::pi * largura / fb), w = 2 * juce::MathConstants<double>::pi * centro / fb;
                f[k].re = (float) (r * std::cos (w)); f[k].im = (float) (r * std::sin (w)); f[k].g = (float) (1 - r);
            }
            const double q4[2] = { 0.541, 1.307 }, q6[3] = { 0.518, 0.707, 1.932 };
            for (int i = 0; i < 2; ++i) entra[i].lowPass (fs, 3600, q4[i]);
            for (int i = 0; i < 3; ++i) { saiA[i].lowPass (fs, 5200, q6[i]); saiB[i].lowPass (fs, 2200, q6[i]); }
            suave = (float) (1.0 - std::exp (-1.0 / (0.010 * fs)));
            abaixo = abaixoAlvo; acima = acimaAlvo; direto = diretoAlvo;
            limpar();
        }

        void limpar()
        {
            for (auto& x : f) { for (int i = 0; i < 3; ++i) x.a[i] = x.b[i] = 0; x.antes = 0; x.lado = 1; }
            for (auto& b : entra) b.reset();
            for (int i = 0; i < 3; ++i) { saiA[i].reset(); saiB[i].reset(); }
            conta = 0;
        }

        float process (float x) noexcept
        {
            const float limitado = entra[1].process (entra[0].process (x));
            float cima = 0, baixo = 0;
            if (conta == 0)
            {
                for (auto& q : f)
                {
                    float re = limitado, im = 0;
                    for (int i = 0; i < 3; ++i)      // três ressonadores iguais, um depois do outro
                    {
                        const float a = q.re * q.a[i] - q.im * q.b[i] + q.g * re, b = q.re * q.b[i] + q.im * q.a[i] + q.g * im;
                        q.a[i] = re = a; q.b[i] = im = b;
                    }
                    const float m = std::sqrt (re * re + im * im) + 1.0e-9f;
                    cima += (re * re - im * im) / m;
                    if (re < 0 && (im >= 0) != (q.antes >= 0)) q.lado = -q.lado;      // a fase deu a volta: a metade dela troca de sinal
                    q.antes = im;
                    baixo += q.lado * std::sqrt (juce::jmax (0.0f, (m + re) * 0.5f * m));
                }
                cima *= (float) passo; baixo *= (float) passo;
            }
            if (++conta >= passo) conta = 0;
            for (auto& b : saiA) cima = b.process (cima);
            for (auto& b : saiB) baixo = b.process (baixo);

            abaixo += (abaixoAlvo - abaixo) * suave; acima += (acimaAlvo - acima) * suave; direto += (diretoAlvo - direto) * suave;
            return x * direto + baixo * abaixo + cima * acima;
        }

        void ajustar (float voltaAbaixo, float voltaAcima, float som)
        {
            abaixoAlvo = voltaAbaixo / 100.0f * 2.2f; acimaAlvo = voltaAcima / 100.0f * 2.4f; diretoAlvo = som / 100.0f;
        }
    };
}
