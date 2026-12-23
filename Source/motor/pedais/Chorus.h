#pragma once

#include "../Base.h"

namespace efx
{
    // Chorus: uma cópia do som com o atraso variando devagar, somada ao som direto. Cada lado recebe uma
    // proporção diferente das duas, como em dois amplificadores. Vibrato: só a cópia.
    struct Chorus
    {
        Linha linha;
        Biquad lp1, lp2;
        double fs = 48000;
        float fase = 0, inc = 0, suave = 0.001f;
        float amp = 0, ampMeio = 0, ampAlvo = 0, base = 300, baseMeio = 300, baseAlvo = 300, vib = 0, vibMeio = 0, nivel = 1, nivelAlvo = 1;
        bool vibrato = false;

        void prepare (double sr)
        {
            fs = sr;
            linha.prepare ((int) (fs * 0.030));
            lp1.lowPass (fs, 6500, 0.541); lp2.lowPass (fs, 6500, 1.307);   // a cópia analógica tem menos agudo
            lp1.reset(); lp2.reset();
            suave = (float) (1.0 - std::exp (-1.0 / (0.040 * fs)));
            fase = 0; amp = ampMeio = ampAlvo; base = baseMeio = baseAlvo; vib = vibMeio = vibrato ? 1.0f : 0.0f; nivel = nivelAlvo;
        }

        void setup (bool modoVibrato, float velocidade, float profundidade, float nivelDb)
        {
            vibrato = modoVibrato;
            const double hz = 0.15 * std::pow (50.0, (double) velocidade);   // 0,15 a 7,5 Hz
            inc = (float) (hz / fs);
            // a variação do atraso é limitada pelo desvio de afinação que ela causa
            const double desvio = profundidade * (vibrato ? 0.030 : 0.014);
            const double seg = juce::jmin (profundidade * 0.0045, desvio / ((vibrato ? 6.2832 : 4.0) * hz));
            ampAlvo = (float) (seg * fs);
            baseAlvo = (float) ((vibrato ? seg + 0.0012 : 0.0075) * fs);
            nivelAlvo = dbToGain (nivelDb);
        }

        void guardar (float x) noexcept { linha.escrever (x); }   // desligado: só mantém a memória em dia

        void process (float x, float& l, float& r) noexcept
        {
            linha.escrever (x);
            ampMeio += (ampAlvo - ampMeio) * suave;                       amp += (ampMeio - amp) * suave;
            baseMeio += (baseAlvo - baseMeio) * suave;                    base += (baseMeio - base) * suave;
            vibMeio += ((vibrato ? 1.0f : 0.0f) - vibMeio) * suave;       vib += (vibMeio - vib) * suave;
            nivel += (nivelAlvo - nivel) * suave;

            fase += inc; if (fase >= 1.0f) fase -= 1.0f;
            const float s = std::sin (2 * pi * fase);
            const float tri = std::asin (s * 0.97f) * 0.7513f;       // triângulo com as pontas arredondadas
            const float lfo = tri + (s - tri) * vib;

            float w = linha.ler (juce::jmax (1.0f, base + amp * lfo));
            w = lp2.process (lp1.process (std::tanh (w * 0.5f) * 2.0f));

            const float cl = x * 0.92f + w * 0.35f, cr = x * 0.58f + w * 0.75f;
            l = (cl + (w - cl) * vib) * nivel;
            r = (cr + (w - cr) * vib) * nivel;
        }

        void ajustar (float tipo, float velocidade, float profundidade, float vol) { setup (tipo > 0.5f, velocidade / 100.0f, profundidade / 100.0f, (vol - 50.0f) * 0.12f); }
    };
}
