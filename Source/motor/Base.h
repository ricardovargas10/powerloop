#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>

// Peças básicas do motor, usadas pelos pedais, pelo amplificador, pela voz e pela bateria.
// Tudo roda na thread de áudio, sem alocar memória depois do prepare.

namespace efx
{
    constexpr float pi = 3.14159265358979f;

    inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

    // Curvas de saturação
    inline float softClip (float x, float bias) noexcept { return std::tanh (x + bias) - std::tanh (bias); }

    // Filtro biquad (fórmulas RBJ)
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() noexcept { z1 = z2 = 0; }

        void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
        {
            b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0);
            a1 = (float) (na1 / na0); a2 = (float) (na2 / na0);
        }

        void lowPass (double fs, double f, double q = 0.707)
        {
            f = juce::jmin (f, fs * 0.45);
            const double w = 2 * juce::MathConstants<double>::pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
            set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
        }

        void highPass (double fs, double f, double q = 0.707)
        {
            const double w = 2 * juce::MathConstants<double>::pi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q);
            set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
        }

        void peak (double fs, double f, double q, double db)
        {
            const double A = std::pow (10.0, db / 40), w = 2 * juce::MathConstants<double>::pi * f / fs,
                         c = std::cos (w), al = std::sin (w) / (2 * q);
            set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
        }

        void shelf (double fs, double f, double db, bool high)
        {
            const double A = std::pow (10.0, db / 40), w = 2 * juce::MathConstants<double>::pi * f / fs,
                         c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;

            if (high)
                set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                     (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
            else
                set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                     (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
        }
    };

    // Liga/desliga sem estalo: vai de 0 a 1 em ~10 ms
    struct Fade
    {
        float value = 0, step = 0.002f;
        void prepare (double fs) { step = (float) (1.0 / (0.010 * fs)); }
        float next (bool on) noexcept
        {
            value = on ? juce::jmin (1.0f, value + step) : juce::jmax (0.0f, value - step);
            return value;
        }
    };

    // Filtro de estado variável: dá o passa-faixa e o passa-baixa juntos, e aguenta mexer na frequência o tempo todo
    struct Svf
    {
        float ic1 = 0, ic2 = 0, g = 0.1f, k = 0.5f;

        void setup (double fs, double f, double q)
        {
            g = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (f, fs * 0.45) / fs);
            k = (float) (1.0 / q);
        }

        void reset() noexcept { ic1 = ic2 = 0; }

        // bp sai normalizado (pico 1 na frequência central)
        void process (float x, float& lp, float& bp) noexcept
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + g * a1 * v3;
            const float v2 = ic2 + g * v1;
            ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
            lp = v2; bp = v1 * k;
        }
    };

    // Memória circular com leitura em qualquer ponto entre duas amostras (interpolação cúbica)
    struct Linha
    {
        std::vector<float> buf;
        int mask = 0, w = 0;

        void prepare (int minimo)
        {
            int t = 16;
            while (t < minimo) t <<= 1;
            buf.assign ((size_t) t, 0.0f);
            mask = t - 1; w = 0;
        }

        void limpar() { std::fill (buf.begin(), buf.end(), 0.0f); }
        void escrever (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }
        float em (int indice) const noexcept { return buf[(size_t) (indice & mask)]; }

        // atraso em amostras, contado da última escrita (mínimo 1)
        float ler (float atraso) const noexcept
        {
            const int i = (int) atraso;
            const float f = atraso - (float) i;
            const int b = w - 1 - i;
            const float xm = em (b + 1), x0 = em (b), x1 = em (b - 1), x2 = em (b - 2);
            const float c = 0.5f * (x1 - xm), v = x0 - x1, ww = c + v, a = ww + v + 0.5f * (x2 - x0);
            return ((a * f - (ww + a)) * f + c) * f + x0;
        }
    };
}
