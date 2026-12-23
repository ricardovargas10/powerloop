#pragma once

// Pedais em estéreo (0.3.1): chorus, eco e reverb de mola.
// Incluído pelo Efeitos.h, depois das peças básicas (Biquad, Fade). Roda na thread de áudio, sem alocar memória.

namespace efx
{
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
    };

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
    };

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
    };
}
