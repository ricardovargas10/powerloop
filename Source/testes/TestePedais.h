#pragma once

#include <JuceHeader.h>
#include "../motor/Corrente.h"

// Teste interno dos pedais em estéreo, da saturação (0.3.1), das oitavas, do phaser, do flanger e do tremolo (0.4.9). Cada linha diz o que mediu e se passou.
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

        // ---- volume percebido: ligar um pedal, nos valores de fábrica, não pode fazer o som saltar. Ponderação K, a dos medidores de LUFS
        {
            auto volume = [&] (const Som& s)
            {
                double e = 0;
                for (auto* lado : { &s.l, &s.r }) { efx::Biquad sh, hp; sh.shelf (fs, 1500, 4, true); hp.highPass (fs, 38, 0.5); for (float v : *lado) { const double y = hp.process (sh.process (v)); e += y * y; } }
                return 10 * std::log10 (e);
            };
            // quem toca mais fraco ou mais forte também conta: a guitarra direto no computador varia muito de uma para outra
            for (auto& [forca, folga, nome] : { std::tuple<float, double, const char*> { 1.0f, 0, "" }, { 0.4f, 6, ", toque leve" } })
            {
                auto x = dry; for (auto& v : x) v *= forca;
                const double zero = volume (passar (x, fs, {}));
                struct V { const char* id; const char* modo; double de, ate; };
                for (auto v : { V { "comp", nullptr, 0, 4.5 }, V { "sat", nullptr, 0, 5 }, V { "solo", nullptr, 0, 6 }, V { "solo", "solo.modo", 0, 7 }, V { "dist", nullptr, 0, 6 }, V { "fuzz", nullptr, 0, 6 }, V { "wah", nullptr, -3, 3 }, V { "wah", "wah.modo", -3, 3 },
                                V { "oitavas", nullptr, -2.5, 2 }, V { "phaser", nullptr, -2.5, 2 }, V { "phaser", "phaser.modo", -2.5, 2 }, V { "flanger", nullptr, -2.5, 2 }, V { "chorus", nullptr, -2, 2 }, V { "chorus", "chorus.modo", -2, 2 }, V { "tremolo", nullptr, -2, 2 }, V { "tremolo", "tremolo.modo", -2, 2 } })
                {
                    const auto liga = juce::String (v.id) + ".on"; Set s { { liga.toRawUTF8(), 1 } }; if (v.modo != nullptr) s.push_back ({ v.modo, 1 });
                    const double d = volume (passar (x, fs, s)) - zero;
                    ok ("volume ao ligar: " + juce::String (v.modo != nullptr ? v.modo : v.id) + nome, d >= v.de && d <= v.ate + (v.ate > 3 ? folga : 0), n1 (d) + " dB");      // distorção e compressor levantam o toque leve: é o que eles fazem
                }
            }
        }

        // ---- limpeza: compressor sem distorcer o grave, e pouco som falso (aliasing) nas distorções com nota aguda
        {
            for (float a : { 0.0f, 30.0f }) { const double t1 = thd (passar (seno (fs, 1.5, 82.41, 0.12f), fs, { { "amp.on", 0 }, { "gate.on", 0 }, { "comp.on", 1 }, { "comp.ataque", a } }).l, fs, 82.41); ok ("compressor: grave limpo, ataque " + juce::String (a, 0), t1 < (a > 0 ? 2.5 : 6.0), n1 (t1) + "% de distorcao"); }
            for (auto id : { "sat", "solo", "dist", "fuzz" })
            {
                const auto liga = juce::String (id) + ".on"; const double f = 1318.51; const auto y = passar (seno (fs, 1, f, 0.15f), fs, { { "amp.on", 0 }, { "gate.on", 0 }, { liga.toRawUTF8(), 1 }, { "sat.ganho", 100 }, { "solo.drive", 100 }, { "dist.drive", 100 }, { "fuzz.sust", 100 } }).l;
                std::vector<float> resto (y.begin() + (long) (fs * 0.5), y.end()); double centro = 0; for (float v : resto) centro += v / (double) resto.size(); for (auto& v : resto) v -= (float) centro; const double total = rms (resto);
                for (int k = 1; k * f < fs / 2; ++k) { double re = 0, im = 0; const double w = 2 * juce::MathConstants<double>::pi * f * k / fs, m = (double) resto.size(); for (size_t i = 0; i < resto.size(); ++i) { re += resto[i] * std::cos (w * (double) i); im += resto[i] * std::sin (w * (double) i); } for (size_t i = 0; i < resto.size(); ++i) resto[i] -= (float) (2 / m * (re * std::cos (w * (double) i) + im * std::sin (w * (double) i))); }
                const double d = db (rms (resto) / total); ok (juce::String (id) + ": sem som falso no agudo, ganho maximo", d < -38, n1 (d) + " dB");
            }
        }

        // ---- oitavas: cada voz na altura certa, também em acordes, e sem demora para aparecer
        {
            auto pot = [&] (const std::vector<float>& y, double f) { double re = 0, im = 0; const size_t a = y.size() / 3; for (size_t i = a; i < y.size(); ++i) { const double w = 0.5 - 0.5 * std::cos (2 * juce::MathConstants<double>::pi * (double) (i - a) / (double) (y.size() - a)), ph = 2 * juce::MathConstants<double>::pi * f * (double) i / fs; re += w * y[i] * std::cos (ph); im += w * y[i] * std::sin (ph); } return 4 * std::sqrt (re * re + im * im) / (double) (y.size() - a); };
            auto so = [&] (const std::vector<float>& x, float baixo, float cima) { efx::Oitavas o; o.ajustar (baixo, cima, 0); o.prepare (fs); std::vector<float> y (x.size()); for (size_t i = 0; i < x.size(); ++i) y[i] = o.process (x[i]); return y; };
            auto resto = [&] (const std::vector<float>& y, std::initializer_list<double> notas) { double e = 0; for (double f : notas) { const double a = pot (y, f); e += a * a / 2; } const double t2 = rms (y, y.size() / 3); return 10 * std::log10 (juce::jmax (1e-9, t2 * t2 - e) / (t2 * t2)); };
            double mnB = 99, mxB = -99, mnA = 99, mxA = -99, sjB = -99, sjA = -99;
            for (double f : { 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 440.0, 659.26, 880.0 })
            {
                const auto x = seno (fs, 0.9, f, 0.1f); const auto b = so (x, 100, 0), a = so (x, 0, 100);
                const double nb = db (pot (b, f / 2) / 0.1), na = db (pot (a, f * 2) / 0.1); mnB = juce::jmin (mnB, nb); mxB = juce::jmax (mxB, nb); mnA = juce::jmin (mnA, na); mxA = juce::jmax (mxA, na);
                sjB = juce::jmax (sjB, resto (b, { f / 2 })); sjA = juce::jmax (sjA, resto (a, { f * 2 }));
            }
            ok ("oitavas: a de baixo com volume parecido em todo o braco", mxB - mnB < 4 && mnB > -3 && mxB < 6, n1 (mnB) + " a " + n1 (mxB) + " dB");
            ok ("oitavas: a de cima com volume parecido em todo o braco", mxA - mnA < 5 && mnA > -4 && mxA < 6, n1 (mnA) + " a " + n1 (mxA) + " dB");
            ok ("oitavas: notas puras", sjB < -14 && sjA < -14, n1 (sjB) + " / " + n1 (sjA) + " dB de resto");
            std::vector<float> acorde ((size_t) (fs * 0.9)); for (double f : { 110.0, 164.81, 220.0, 277.18 }) { const auto x = seno (fs, 0.9, f, 0.05f); for (size_t i = 0; i < x.size(); ++i) acorde[i] += x[i]; }
            const double rb = resto (so (acorde, 100, 0), { 55, 82.41, 110, 138.59 }), ra = resto (so (acorde, 0, 100), { 220, 329.63, 440, 554.37 });
            ok ("oitavas: acorde continua acorde", rb < -8 && ra < -8, n1 (rb) + " / " + n1 (ra) + " dB de resto");
            auto demora = [&] (double f) { const auto y = so (seno (fs, 0.5, f, 0.1f), 0, 100); const size_t j = (size_t) (fs * 0.006); const double fim = rms (y, y.size() / 2); for (size_t i = 0; i + j < y.size(); i += 48) if (rms (y, i, i + j) > 0.7 * fim) return (double) (i + j) / fs * 1000; return 999.0; };
            const double g = demora (110), m = demora (330); ok ("oitavas: resposta rapida", g < 34 && m < 28, n1 (g) + " ms no grave, " + n1 (m) + " ms no meio");
            const auto y = passar (dry, fs, { { "oitavas.on", 1 } }); const double d = db (rms (y.l) / rLimpo); ok ("oitavas: volume parecido com o pedal desligado", std::abs (d) < 3.5, n1 (d) + " dB");
            const auto direto = passar (dry, fs, { { "oitavas.on", 1 }, { "oitavas.abaixo", 0 }, { "oitavas.acima", 0 }, { "oitavas.direto", 100 } }); double dif = 0; for (size_t i = (size_t) (fs * 0.3); i < direto.l.size(); ++i) dif = juce::jmax (dif, (double) std::abs (direto.l[i] - limpo.l[i])); ok ("oitavas: so com o Direto, o som nao muda", dif < 5.0e-4, juce::String (dif, 7));
        }

        // ---- phaser e flanger: vales que andam, dos dois lados, com volume parecido
        {
            // quanto a resposta varia de uma frequência para outra em um instante, e quanto ela anda com o tempo (chiado, por faixas)
            auto vales = [&] (const Set& set)
            {
                std::vector<float> x ((size_t) (fs * 6)); juce::Random r2 (3); for (auto& v : x) v = (r2.nextFloat() * 2 - 1) * 0.05f;
                Set todos { { "amp.on", 0 }, { "gate.on", 0 } }; auto semPedal = passar (x, fs, todos).l; for (auto& q : set) todos.push_back (q); auto com = passar (x, fs, todos).l;
                std::vector<std::vector<double>> m; const size_t jan = (size_t) (fs * 0.25);
                std::vector<double> fr; for (double f = 200; f < 5000; f *= 1.12) fr.push_back (f);
                for (size_t t0 = jan; t0 + jan < x.size(); t0 += jan * 2)
                {
                    std::vector<double> linha;
                    for (double f : fr) { efx::Svf a, b; a.setup (fs, f, 12); b.setup (fs, f, 12); double ea = 0, eb = 0; float lp, bp; for (size_t i = t0; i < t0 + jan; ++i) { a.process (semPedal[i], lp, bp); ea += bp * bp; b.process (com[i], lp, bp); eb += bp * bp; } linha.push_back (10 * std::log10 (eb / ea)); }
                    m.push_back (linha);
                }
                double fundo = 0, anda = 0; for (auto& l : m) { double mn = 99, mx = -99; for (double v : l) { mn = juce::jmin (mn, v); mx = juce::jmax (mx, v); } fundo += (mx - mn) / (double) m.size(); }
                for (size_t k = 0; k < fr.size(); ++k) { double mn = 99, mx = -99; for (auto& l : m) { mn = juce::jmin (mn, l[k]); mx = juce::jmax (mx, l[k]); } anda += (mx - mn) / (double) fr.size(); }
                return std::make_pair (fundo, anda);
            };
            for (auto [nome, set] : { std::pair<const char*, Set> { "phaser", { { "phaser.on", 1 } } }, { "phaser intenso", { { "phaser.on", 1 }, { "phaser.modo", 1 } } }, { "flanger", { { "flanger.on", 1 } } } })
            {
                const auto [fundo, anda] = vales (set); ok (juce::String (nome) + ": vales no timbre, em movimento", fundo > 6 && anda > 4, n1 (fundo) + " dB, andando " + n1 (anda) + " dB");
                const auto y = passar (dry, fs, set); std::vector<float> dif (y.l.size()); for (size_t i = 0; i < dif.size(); ++i) dif[i] = y.l[i] - y.r[i];
                ok (juce::String (nome) + ": lados diferentes, com volume parecido", rms (dif) > 0.12 * rms (y.l) && std::abs (db (rms (y.l) / rms (y.r))) < 2, n1 (rms (dif) / rms (y.l)) + ", " + n1 (db (rms (y.l) / rms (y.r))) + " dB");
                ok (juce::String (nome) + ": volume parecido com o pedal desligado", std::abs (db (rms (y.l) / rLimpo)) < 3, n1 (db (rms (y.l) / rLimpo)) + " dB");
            }
            // realimentação no máximo: não pode crescer nem ficar soando sozinha
            for (auto set : { Set { { "phaser.on", 1 }, { "phaser.modo", 1 }, { "phaser.res", 100 }, { "phaser.prof", 100 } }, Set { { "flanger.on", 1 }, { "flanger.intens", 100 }, { "flanger.prof", 100 } } })
            {
                auto x = seno (fs, 4, 330, 0.2f); for (size_t i = x.size() / 2; i < x.size(); ++i) x[i] = 0; const auto y = passar (x, fs, set).l; double pico = 0; for (float s : y) pico = juce::jmax (pico, (double) std::abs (s));
                ok (juce::String (set[0].first).upToFirstOccurrenceOf (".", false, false) + ": realimentacao no maximo, controlada", pico < 2 && rms (y, (size_t) (fs * 3)) < 1.0e-3, "pico " + n1 (pico) + ", depois " + juce::String (rms (y, (size_t) (fs * 3)), 6));
            }
        }

        // ---- tremolo: profundidade, velocidade e volume
        {
            auto envoltoria = [&] (const Set& set) { Set t2 { { "amp.on", 0 }, { "gate.on", 0 }, { "tremolo.on", 1 } }; for (auto& q : set) t2.push_back (q); const auto y = passar (seno (fs, 3, 1000, 0.1f), fs, t2).l; std::vector<double> e; const size_t j = (size_t) (fs / 1000 * 4); for (size_t i = (size_t) fs; i + j < y.size(); i += j) e.push_back (rms (y, i, i + j) / 0.0707); return e; };
            auto faixa = [] (const std::vector<double>& e) { return std::make_pair (*std::min_element (e.begin(), e.end()), *std::max_element (e.begin(), e.end())); };
            const auto zero = faixa (envoltoria ({ { "tremolo.prof", 0 } })), meio = faixa (envoltoria ({ { "tremolo.prof", 50 } })), cheio = faixa (envoltoria ({ { "tremolo.prof", 100 } }));
            ok ("tremolo: profundidade zero nao muda o volume", std::abs (zero.first - 1) < 0.02 && std::abs (zero.second - 1) < 0.02, n1 (zero.first) + " a " + n1 (zero.second));
            ok ("tremolo: profundidade segue o botao", meio.first / meio.second > 0.4 && meio.first / meio.second < 0.6 && cheio.first / cheio.second < 0.05, n1 (meio.first / meio.second) + " / " + n1 (cheio.first / cheio.second));
            auto ciclos = [&] (float vel) { const auto e = envoltoria ({ { "tremolo.prof", 100 }, { "tremolo.vel", vel } }); int n = 0; for (size_t i = 1; i < e.size(); ++i) if (e[i - 1] < 0.7 && e[i] >= 0.7) ++n; return n / 2.0; };
            const double lento = ciclos (0), rapido = ciclos (100); ok ("tremolo: de 1 a 12 vezes por segundo", std::abs (lento - 1) <= 0.5 && std::abs (rapido - 12) <= 1, n1 (lento) + " / " + n1 (rapido));
            const auto c = envoltoria ({ { "tremolo.prof", 100 }, { "tremolo.modo", 1 } }); int cheias = 0, mudas = 0; for (double v : c) { if (v > 1.3) ++cheias; if (v < 0.05) ++mudas; }
            ok ("tremolo cortado: liga e desliga", cheias > (int) c.size() * 0.35 && mudas > (int) c.size() * 0.35, juce::String (100 * cheias / (int) c.size()) + "% soando, " + juce::String (100 * mudas / (int) c.size()) + "% em silencio");
            for (float modo : { 0.0f, 1.0f }) { const double d = db (rms (passar (dry, fs, { { "tremolo.on", 1 }, { "tremolo.modo", modo } }).l) / rLimpo); ok (juce::String (modo > 0 ? "tremolo cortado" : "tremolo") + ": volume parecido com o pedal desligado", std::abs (d) < 2, n1 (d) + " dB"); }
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
            for (auto c : { C { "saturacao", "sat.on", nullptr, 4 }, C { "chorus", "chorus.on", "chorus.modo", 4 }, C { "eco", "eco.on", "eco.modo", 4 }, C { "reverb de mola", "mola.on", nullptr, 4 }, C { "oitavas", "oitavas.on", nullptr, 4 }, C { "phaser", "phaser.on", "phaser.modo", 4 }, C { "flanger", "flanger.on", nullptr, 4 }, C { "tremolo", "tremolo.on", "tremolo.modo", 4 } })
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
            const Set novos { { "sat.on", 1 }, { "chorus.on", 1 }, { "eco.on", 1 }, { "eco.modo", 1 }, { "mola.on", 1 } }, da049 { { "oitavas.on", 1 }, { "phaser.on", 1 }, { "phaser.modo", 1 }, { "flanger.on", 1 }, { "tremolo.on", 1 } };
            Set maximo = novos;
            for (auto& q : Set { { "wah.on", 1 }, { "comp.on", 1 }, { "fuzz.on", 1 }, { "solo.on", 1 }, { "dist.on", 1 }, { "delay.on", 1 }, { "rev.on", 1 }, { "sat.ganho", 100 }, { "sat.nivel", 100 }, { "chorus.vel", 100 }, { "chorus.prof", 100 }, { "chorus.nivel", 100 },
                                 { "eco.rep", 100 }, { "eco.mix", 100 }, { "mola.decai", 100 }, { "mola.mix", 100 }, { "delay.rep", 100 }, { "delay.mix", 100 }, { "rev.mix", 100 } }) maximo.push_back (q);
            for (auto& q : da049) maximo.push_back (q);
            for (auto& q : Set { { "oitavas.abaixo", 100 }, { "oitavas.acima", 100 }, { "oitavas.direto", 100 }, { "phaser.res", 100 }, { "phaser.prof", 100 }, { "flanger.intens", 100 }, { "flanger.prof", 100 }, { "tremolo.prof", 100 }, { "tremolo.nivel", 100 } }) maximo.push_back (q);
            Set antes { { "wah.on", 1 }, { "comp.on", 1 }, { "fuzz.on", 1 }, { "solo.on", 1 }, { "dist.on", 1 }, { "delay.on", 1 }, { "rev.on", 1 }, { "delay.rep", 100 }, { "delay.mix", 100 }, { "rev.mix", 100 } };
            const auto velho = passar (dry, fs, antes);
            double picoVelho = 0; for (float s : velho.l) picoVelho = juce::jmax (picoVelho, (double) std::abs (s));
            const auto y = passar (dry, fs, maximo);
            double pico = 0; bool finito = true;
            for (auto* v : { &y.l, &y.r }) for (float s : *v) { if (! std::isfinite (s)) finito = false; pico = juce::jmax (pico, (double) std::abs (s)); }
            ok ("todos os pedais no maximo: som controlado", finito && pico < 60, "pico " + n1 (pico) + "; so com os pedais da 0.2, " + n1 (picoVelho));

            const auto t0 = juce::Time::getMillisecondCounterHiRes(); passar (dry, fs, {});
            const auto t1 = juce::Time::getMillisecondCounterHiRes(); passar (dry, fs, novos);
            const auto t2 = juce::Time::getMillisecondCounterHiRes();
            const double dur = (double) dry.size() / fs * 1000;
            passar (dry, fs, da049); const auto t3 = juce::Time::getMillisecondCounterHiRes();
            ok ("processamento de oitavas, phaser, flanger e tremolo", (t3 - t2) / dur < 0.12, n1 (100 * (t3 - t2) / dur) + "% com eles, de um nucleo");
            ok ("processamento de saturacao, chorus, eco e reverb de mola", (t2 - t1) / dur < 0.12, n1 (100 * (t1 - t0) / dur) + "% sem eles, " + n1 (100 * (t2 - t1) / dur) + "% com eles, de um nucleo");
        }

        t << "\n" << (falhas == 0 ? juce::String ("TUDO CERTO") : juce::String (falhas) + " FALHA(S)") << "\n";
        return t;
    }
};
