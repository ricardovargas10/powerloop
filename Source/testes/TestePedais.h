#pragma once

#include <JuceHeader.h>
#include "../motor/Corrente.h"

// Teste interno dos pedais em estéreo e da saturação (0.3.1). Cada linha diz o que mediu e se passou.
struct TestePedais
{
    using Set = std::vector<std::pair<const char*, float>>;
    struct Som { std::vector<float> l, r; };

    static Som passar (const std::vector<float>& in, double fs, const Set& set, std::function<void (GuitarChain&, int)> aCada = {})
    {
        juce::ScopedNoDenormals sem;
        auto ch = std::make_unique<GuitarChain>();
        for (auto& [id, v] : Set { { "delay.on", 0 }, { "rev.on", 0 } }) ch->setParam (GuitarChain::paramIndex (id), v);
        for (auto& [id, v] : set) ch->setParam (GuitarChain::paramIndex (id), v);
        ch->prepare (fs, 480);
        Som s; s.l.resize (in.size()); s.r.resize (in.size());
        for (size_t p = 0, b = 0; p < in.size(); p += 480, ++b)
        {
            if (aCada) aCada (*ch, (int) b);
            ch->process (in.data() + p, s.l.data() + p, s.r.data() + p, (int) juce::jmin ((size_t) 480, in.size() - p));
        }
        return s;
    }

    static double rms (const std::vector<float>& x, size_t a = 0, size_t b = 0)
    {
        if (b == 0) b = x.size();
        double s = 0; for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
        return std::sqrt (s / (double) juce::jmax ((size_t) 1, b - a));
    }
    static double db (double x) { return 20 * std::log10 (juce::jmax (1e-12, x)); }
    static std::vector<float> seno (double fs, double seg, double f, float amp)
    {
        std::vector<float> x ((size_t) (fs * seg));
        for (size_t i = 0; i < x.size(); ++i) x[i] = amp * (float) std::sin (2 * juce::MathConstants<double>::pi * f * (double) i / fs);
        return x;
    }
    static double thd (const std::vector<float>& x, double fs, double f)
    {
        const size_t a = x.size() / 2;
        auto pot = [&] (double fr)
        {
            double re = 0, im = 0;
            for (size_t i = a; i < x.size(); ++i) { const double ph = 2 * juce::MathConstants<double>::pi * fr * (double) i / fs; re += x[i] * std::cos (ph); im += x[i] * std::sin (ph); }
            return re * re + im * im;
        };
        double h = 0; for (int k = 2; k <= 10; ++k) h += pot (f * k);
        return 100 * std::sqrt (h / juce::jmax (1e-20, pot (f)));
    }
    // maior salto da curva (2ª diferença): um estalo aparece aqui
    static double estalo (const std::vector<float>& x, size_t a, size_t b)
    {
        double m = 0; for (size_t i = a + 2; i < b; ++i) m = juce::jmax (m, (double) std::abs (x[i] - 2 * x[i - 1] + x[i - 2]));
        return m;
    }

    static juce::String rodar (const std::vector<float>& dry, double fs)
    {
        juce::String t; int falhas = 0;
        auto ok = [&] (const juce::String& nome, bool passou, const juce::String& medida)
        { if (! passou) ++falhas; t << (passou ? "ok     " : "FALHA  ") << nome << "  [" << medida << "]\n"; };
        auto n1 = [] (double v) { return juce::String (v, 2); };

        const auto limpo = passar (dry, fs, {});
        const double rLimpo = rms (limpo.l);

        // ---- saturação
        {
            double th[3][2]; int i = 0;
            for (float g : { 10.0f, 45.0f, 100.0f })
            {
                int j = 0;
                for (float a : { 0.03f, 0.2f })
                    th[i][j++] = thd (passar (seno (fs, 0.5, 196, a), fs, { { "sat.on", 1 }, { "sat.ganho", g } }).l, fs, 196);
                ++i;
            }
            ok ("saturacao: ganho baixo e toque leve saem limpos", th[0][0] < 3, n1 (th[0][0]) + "%");
            ok ("saturacao: no meio, toque leve limpo e forte satura", th[1][0] < 8 && th[1][1] > 12 && th[1][1] > th[1][0] * 2.5, n1 (th[1][0]) + "% / " + n1 (th[1][1]) + "%");
            ok ("saturacao: ganho maximo satura bastante", th[2][1] > 20, n1 (th[2][1]) + "%");
            for (float g : { 0.0f, 45.0f, 100.0f })
            {
                const auto x = seno (fs, 0.5, 330, 0.12f);
                const double d = db (rms (passar (x, fs, { { "sat.on", 1 }, { "sat.ganho", g } }).l, x.size() / 2) / rms (passar (x, fs, {}).l, x.size() / 2));
                ok ("saturacao: volume parecido com o pedal desligado, ganho " + juce::String (g, 0), std::abs (d) < 4, n1 (d) + " dB");
            }
        }

        // ---- chorus
        {
            const auto c = passar (dry, fs, { { "chorus.on", 1 } });
            std::vector<float> dif (c.l.size()); for (size_t i = 0; i < dif.size(); ++i) dif[i] = c.l[i] - c.r[i];
            ok ("chorus: esquerda e direita diferentes", rms (dif) > 0.2 * rms (c.l), n1 (rms (dif) / rms (c.l)));
            ok ("chorus: lados com volume parecido", std::abs (db (rms (c.l) / rms (c.r))) < 2, n1 (db (rms (c.l) / rms (c.r))) + " dB");
            ok ("chorus: volume parecido com o pedal desligado", std::abs (db (rms (c.l) / rLimpo)) < 2.5, n1 (db (rms (c.l) / rLimpo)) + " dB");

            // vibrato: mede a afinação ciclo a ciclo
            auto desvio = [&] (float vel, float prof)
            {
                const auto y = passar (seno (fs, 4, 440, 0.05f), fs, { { "chorus.on", 1 }, { "chorus.modo", 1 }, { "chorus.vel", vel }, { "chorus.prof", prof } }).l;
                double ant = -1, mn = 1e9, mx = 0;
                std::vector<double> cru;
                for (size_t i = (size_t) fs; i + 1 < y.size(); ++i)
                    if (y[i] <= 0 && y[i + 1] > 0) cru.push_back ((double) i + (double) (-y[i]) / (double) (y[i + 1] - y[i]));
                juce::ignoreUnused (ant);
                for (size_t k = 8; k < cru.size(); ++k) { const double f = 8 * fs / (cru[k] - cru[k - 8]); mn = juce::jmin (mn, f); mx = juce::jmax (mx, f); }
                return 1200 * std::log2 (mx / mn) / 2;
            };
            const double d0 = desvio (60, 0), d5 = desvio (60, 50), d10 = desvio (60, 100);
            ok ("vibrato: profundidade zero nao desafina", d0 < 1, n1 (d0) + " cents");
            ok ("vibrato: profundidade aumenta a variacao", d5 > 8 && d10 > d5 * 1.5 && d10 < 70, n1 (d5) + " / " + n1 (d10) + " cents");
        }

        // ---- eco: um toque curto e as repetições
        {
            for (int modo = 0; modo < 2; ++modo)
            {
                efx::Eco e; e.fs = fs; e.setup (modo, 0.4f, 0.5f); e.prepare (fs); e.setup (modo, 0.4f, 0.5f); e.tempo = e.tempoAlvo;
                std::vector<float> y;
                for (int i = 0; i < (int) (fs * 2); ++i)
                {
                    float l, r; const double ti = i / fs;
                    e.process (ti < 0.02 ? 0.5f * (float) (std::sin (2 * 3.14159265 * 600 * ti) * std::sin (3.14159265 * ti / 0.02)) : 0.0f, l, r);
                    y.push_back ((l + r) * 0.5f);
                }
                auto pico = [&] (double a, double b, double& onde) { double m = 0; for (size_t i = (size_t) (a * fs); i < (size_t) (b * fs); ++i) if (std::abs (y[i]) > m) { m = std::abs (y[i]); onde = (double) i / fs; } return m; };
                double t1 = 0, t2 = 0, tx = 0; const double p1 = pico (0.3, 0.6, t1), p2 = pico (0.7, 1.0, t2), nada = pico (0.03, 0.38, tx);
                ok (juce::String (modo == 0 ? "eco analogico" : "eco modulado") + ": repeticao no tempo escolhido (400 ms)", std::abs (t1 - 0.410) < 0.004 && std::abs (t2 - t1 - 0.4) < 0.004, n1 (t1 * 1000) + " ms, depois +" + n1 ((t2 - t1) * 1000));
                ok (juce::String (modo == 0 ? "eco analogico" : "eco modulado") + ": cada repeticao mais baixa e nada no meio", p2 < p1 * 0.6 && p2 > p1 * 0.2 && nada < p1 * 0.01, n1 (p1) + " > " + n1 (p2));
            }

            // repetições no máximo: não pode crescer sem parar
            efx::Eco e; e.fs = fs; e.setup (0, 0.1f, 1.0f); e.prepare (fs); e.setup (0, 0.1f, 1.0f);
            double fim = 0, meio = 0;
            for (int i = 0; i < (int) (fs * 24); ++i)
            {
                float l, r; e.process (i < (int) fs * 2 ? std::sin (0.05f * (float) i) : 0.0f, l, r);
                if (i > fs * 3 && i < fs * 4) meio = juce::jmax (meio, (double) std::abs (l));
                if (i > fs * 23) fim = juce::jmax (fim, (double) std::abs (l));
            }
            ok ("eco: repeticoes no maximo param sozinhas", meio < 2.1 && fim < 0.02, n1 (meio) + " > " + juce::String (fim, 5));

            // reverso: um som que cresce tem que voltar diminuindo
            efx::Eco rv; rv.fs = fs; rv.setup (2, 0.5f, 0.0f); rv.prepare (fs); rv.setup (2, 0.5f, 0.0f); rv.comecaReverso (true);
            const int T = (int) (fs * 0.5); std::vector<float> ent ((size_t) (4 * T)), sai ((size_t) (4 * T));
            for (int i = 0; i < 4 * T; ++i)
            {
                const float forca = i < T ? (float) i / (float) T : 0.0f; float l, r;
                ent[(size_t) i] = 0.4f * forca * std::sin (2 * efx::pi * 500 * (float) i / (float) fs);
                rv.process (ent[(size_t) i], l, r); sai[(size_t) i] = l;
            }
            const double comeco = rms (sai, (size_t) (T * 1.05), (size_t) (T * 1.3)), final = rms (sai, (size_t) (T * 1.7), (size_t) (T * 1.95));
            ok ("eco reverso: o som volta de tras para frente", comeco > final * 2.5 && final > 0, n1 (comeco) + " > " + n1 (final));
            ok ("eco reverso: emendas sem estalo", estalo (sai, (size_t) (T * 0.9), (size_t) (T * 2.2)) < 0.02, juce::String (estalo (sai, (size_t) (T * 0.9), (size_t) (T * 2.2)), 4));
        }

        // ---- reverb de mola: quanto tempo a cauda leva para cair 60 dB
        {
            auto medir = [&] (float decai, bool& finito)
            {
                auto m = std::make_unique<efx::ReverbMola>(); m->prepare (fs); m->setup (decai, 0.6f);
                std::vector<float> e; finito = true;
                for (int i = 0; i < (int) (fs * 6); ++i)
                {
                    float l, r; m->process (i < 200 ? 0.5f * std::sin (2 * efx::pi * 700 * (float) i / (float) fs) : 0.0f, l, r);
                    if (! std::isfinite (l) || ! std::isfinite (r)) finito = false;
                    e.push_back (l);
                }
                std::vector<double> ac (e.size() + 1, 0.0);
                for (size_t i = e.size(); i-- > 0;) ac[i] = ac[i + 1] + (double) e[i] * e[i];
                size_t a = 0, b = 0;
                for (size_t i = 0; i < e.size(); ++i) { const double d = 10 * std::log10 (ac[i] / ac[0] + 1e-30); if (a == 0 && d < -5) a = i; if (b == 0 && d < -35) { b = i; break; } }
                return b > a ? 2.0 * (double) (b - a) / fs : 99.0;
            };
            bool f1, f2, f3; const double c = medir (0, f1), m = medir (0.4f, f2), l = medir (1, f3);
            ok ("reverb de mola: decaimento segue o botao", f1 && f2 && f3 && c > 0.6 && c < 1.3 && m > c * 1.4 && l > m * 1.5 && l < 5.5, n1 (c) + " / " + n1 (m) + " / " + n1 (l) + " s");
            const auto y = passar (dry, fs, { { "mola.on", 1 } });
            std::vector<float> so (y.l.size()); for (size_t i = 0; i < so.size(); ++i) so[i] = y.l[i] - limpo.l[i];
            const double rel = db (rms (so) / rLimpo);
            ok ("reverb de mola: volume da ambiencia no ponto padrao", rel > -20 && rel < -7, n1 (rel) + " dB");
        }

        // ---- ligar, desligar e trocar de tipo com som tocando: sem estalo
        {
            const auto x = seno (fs, 2.4, 220, 0.05f);
            const double parado = estalo (passar (x, fs, {}).l, (size_t) (fs * 0.5), x.size());
            struct C { const char* nome; const char* on; const char* modo; float lim; };
            for (auto c : { C { "saturacao", "sat.on", nullptr, 4 }, C { "chorus", "chorus.on", "chorus.modo", 4 }, C { "eco", "eco.on", "eco.modo", 4 }, C { "reverb de mola", "mola.on", nullptr, 4 } })
            {
                const auto y = passar (x, fs, {}, [&] (GuitarChain& ch, int b)
                {
                    if (b == 80) ch.setParam (GuitarChain::paramIndex (c.on), 1);
                    if (c.modo != nullptr && b == 120) ch.setParam (GuitarChain::paramIndex (c.modo), 1);
                    if (c.modo != nullptr && b == 150 && juce::String (c.on) == "eco.on") ch.setParam (GuitarChain::paramIndex (c.modo), 2);
                    if (b == 190) ch.setParam (GuitarChain::paramIndex (c.on), 0);
                });
                const double e = estalo (y.l, (size_t) (fs * 0.5), x.size());
                ok (juce::String (c.nome) + ": liga, troca e desliga sem estalo", e < parado * c.lim, n1 (e / parado) + "x o som normal");
            }
        }

        // ---- tudo no máximo: não pode explodir, e quanto processamento gasta
        {
            const Set novos { { "sat.on", 1 }, { "chorus.on", 1 }, { "eco.on", 1 }, { "eco.modo", 1 }, { "mola.on", 1 } };
            Set maximo = novos;
            for (auto& q : Set { { "wah.on", 1 }, { "comp.on", 1 }, { "fuzz.on", 1 }, { "solo.on", 1 }, { "dist.on", 1 }, { "delay.on", 1 }, { "rev.on", 1 }, { "sat.ganho", 100 }, { "sat.nivel", 100 }, { "chorus.vel", 100 }, { "chorus.prof", 100 }, { "chorus.nivel", 100 },
                                 { "eco.rep", 100 }, { "eco.mix", 100 }, { "mola.decai", 100 }, { "mola.mix", 100 }, { "delay.rep", 100 }, { "delay.mix", 100 }, { "rev.mix", 100 } }) maximo.push_back (q);
            Set antes { { "wah.on", 1 }, { "comp.on", 1 }, { "fuzz.on", 1 }, { "solo.on", 1 }, { "dist.on", 1 }, { "delay.on", 1 }, { "rev.on", 1 }, { "delay.rep", 100 }, { "delay.mix", 100 }, { "rev.mix", 100 } };
            const auto velho = passar (dry, fs, antes);
            double picoVelho = 0; for (float s : velho.l) picoVelho = juce::jmax (picoVelho, (double) std::abs (s));
            const auto y = passar (dry, fs, maximo);
            double pico = 0; bool finito = true;
            for (auto* v : { &y.l, &y.r }) for (float s : *v) { if (! std::isfinite (s)) finito = false; pico = juce::jmax (pico, (double) std::abs (s)); }
            ok ("todos os pedais no maximo: som controlado", finito && pico < 30, "pico " + n1 (pico) + "; so com os pedais da 0.2, " + n1 (picoVelho));

            const auto t0 = juce::Time::getMillisecondCounterHiRes(); passar (dry, fs, {});
            const auto t1 = juce::Time::getMillisecondCounterHiRes(); passar (dry, fs, novos);
            const auto t2 = juce::Time::getMillisecondCounterHiRes();
            const double dur = (double) dry.size() / fs * 1000;
            ok ("processamento dos 4 pedais novos", (t2 - t1) / dur < 0.12, n1 (100 * (t1 - t0) / dur) + "% sem eles, " + n1 (100 * (t2 - t1) / dur) + "% com eles, de um nucleo");
        }

        t << "\n" << (falhas == 0 ? juce::String ("TUDO CERTO") : juce::String (falhas) + " FALHA(S)") << "\n";
        return t;
    }
};
