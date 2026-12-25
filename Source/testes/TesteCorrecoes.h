#pragma once

#include <JuceHeader.h>
#include "../motor/Corrente.h"
#include "../motor/Voz.h"
#include "../motor/Saida.h"
#include "../motor/Entradas.h"
#include "../motor/Calibrador.h"
#include "../motor/Transmissao.h"
#include "../motor/TesteDeSaida.h"
#include "../motor/loop/Loop.h"

// Teste interno das correções de som (0.3.9): saída limpa, botões suaves, valores inválidos, entrada de guitarra e calibração.
struct TesteCorrecoes
{
    juce::String txt;
    int falhas = 0;
    static constexpr double fs = 48000;

    void confere (const juce::String& nome, bool ok, const juce::String& obs = {})
    {
        txt << (ok ? "ok     " : "FALHOU ") << nome << (obs.isNotEmpty() ? "  [" + obs + "]" : juce::String()) << "\n";
        if (! ok) ++falhas;
    }

    // ---------- saída ----------
    static double distorcao (float amp, double hz)
    {
        efx::Limitador lim; lim.prepare (fs);
        const int n = (int) fs, a0 = n / 2;
        std::vector<float> y ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            float l = amp * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / fs), r = l;
            lim.process (l, r); y[(size_t) i] = l;
        }
        auto pot = [&] (double f) { double re = 0, im = 0; for (int i = a0; i < n; ++i) { const double w = juce::MathConstants<double>::twoPi * f * i / fs; re += y[(size_t) i] * std::cos (w); im += y[(size_t) i] * std::sin (w); } return re * re + im * im; };
        double h = 0; for (int k = 2; k <= 12; ++k) h += pot (hz * k);
        return 100.0 * std::sqrt (h / pot (hz));
    }

    void saida()
    {
        const double d1 = distorcao (0.3f, 200), d2 = distorcao (0.85f, 200), d3 = distorcao (1.5f, 80);
        confere ("volume medio: som intacto", d1 < 0.01, juce::String (d1, 4) + "% de distorcao");
        confere ("volume alto, abaixo do limite: som intacto", d2 < 0.01, juce::String (d2, 4) + "%");
        confere ("grave acima do limite: distorcao pequena", d3 < 2.0, juce::String (d3, 2) + "%");
        efx::Limitador lim; lim.prepare (fs);
        juce::Random rnd (3);
        float pico = 0; bool finito = true;
        for (int i = 0; i < (int) fs; ++i)
        {
            float l = (rnd.nextFloat() * 2 - 1) * 6.0f, r = (rnd.nextFloat() * 2 - 1) * 3.0f;
            if (i == 5000) l = std::numeric_limits<float>::quiet_NaN();
            if (i == 6000) r = std::numeric_limits<float>::infinity();
            lim.process (l, r);
            if (! std::isfinite (l) || ! std::isfinite (r)) finito = false; else pico = juce::jmax (pico, std::abs (l), std::abs (r));
        }
        confere ("nunca passa do limite", pico <= 0.9f, juce::String (pico, 3));
        confere ("valor invalido nao chega na placa", finito);
    }

    // ---------- botões: ir de 0 a 100 de uma vez não pode estalar ----------
    template <class Corrente, class Passar>
    double estalo (Corrente& c, int param, float de, float para, Passar passar)
    {
        const int bloco = 480, total = (int) (fs * 1.2), troca = (int) (fs * 0.6) / bloco * bloco;
        std::vector<float> x ((size_t) total), l ((size_t) total), r ((size_t) total);
        for (int i = 0; i < total; ++i) x[(size_t) i] = 0.05f * (float) std::sin (juce::MathConstants<double>::twoPi * 220 * i / fs);
        c.setParam (param, de);
        for (int p = 0; p < total; p += bloco)
        {
            if (p == troca) c.setParam (param, para);
            passar (x.data() + p, l.data() + p, r.data() + p, bloco);
        }
        // agudo que só um estalo tem: passa-altas de 9 kHz, no maior pedaço de 1 ms
        efx::Biquad h1, h2; h1.highPass (fs, 9000, 0.54); h2.highPass (fs, 9000, 1.31);
        auto maior = [&] (int a, int b) { double m = 0, s = 0; int k = 0; for (int i = a; i < b; ++i) { s += (double) l[(size_t) i] * l[(size_t) i]; if (++k == 48) { m = juce::jmax (m, s); s = 0; k = 0; } } return std::sqrt (m / 48); };
        double nivel = 1.0e-4; for (int i = troca - 4800; i < troca; ++i) nivel = juce::jmax (nivel, (double) std::abs (l[(size_t) i]));
        for (int i = total - 4800; i < total; ++i) nivel = juce::jmax (nivel, (double) std::abs (l[(size_t) i]));
        for (auto& v : l) v = h2.process (h1.process (v));
        const double normal = juce::jmax (maior (troca - 9600, troca - 480), maior (total - 9600, total));
        return juce::jmax (0.0, maior (troca - 48, troca + 4800) - normal) / nivel * 100.0;
    }

    void botoes()
    {
        double pior = 0; juce::String qual;
        for (auto* id : { "gate.limite", "wah.posicao", "wah.sens", "wah.intens", "comp.sust", "comp.ataque", "comp.nivel", "fuzz.sust", "fuzz.tom", "fuzz.volume", "solo.drive", "solo.tom", "solo.nivel", "dist.drive", "dist.tom", "dist.nivel",
                          "sat.ganho", "sat.tom", "sat.nivel", "chorus.vel", "chorus.prof", "chorus.nivel", "oitavas.abaixo", "oitavas.acima", "oitavas.direto", "phaser.vel", "phaser.prof", "phaser.res", "flanger.vel", "flanger.prof", "flanger.intens", "tremolo.vel", "tremolo.prof", "tremolo.nivel", "eco.rep", "eco.mix", "delay.rep", "delay.mix", "mola.decai", "mola.tom", "mola.mix", "rev.tamanho", "rev.tom", "rev.mix",
                          "amp.ganho", "amp.grave", "amp.medio", "amp.agudo", "amp.presenca", "amp.volume" })
        {
            const juce::String nome (id);
            for (bool sobe : { true, false })
            {
                auto c = std::make_unique<GuitarChain>();
                for (auto* d : { "gate.on", "delay.on", "rev.on" }) c->setParam (GuitarChain::paramIndex (d), 0);
                c->setParam (GuitarChain::paramIndex (nome.upToFirstOccurrenceOf (".", false, false) + ".on"), 1);
                c->setParam (GuitarChain::paramIndex (nome), sobe ? 0.0f : 100.0f);
                c->prepare (fs, 1024);
                const double e = estalo (*c, GuitarChain::paramIndex (nome), sobe ? 0.0f : 100.0f, sobe ? 100.0f : 0.0f, [&] (const float* i, float* l, float* r, int n) { c->process (i, l, r, n); });
                if (e > pior) { pior = e; qual = nome; }
            }
        }
        confere ("pedais e amplificador: girar de uma vez nao estala", pior < 0.8, "o maior e " + qual + ", " + juce::String (pior, 2) + "% do som");

        pior = 0; qual = {};
        for (int p : { (int) VozChain::grave, (int) VozChain::medio, (int) VozChain::agudo, (int) VozChain::reverb, (int) VozChain::eco, (int) VozChain::volume, (int) VozChain::dobra })
        {
            auto c = std::make_unique<VozChain>();
            c->setParam (VozChain::limpeza, 0); c->setParam (p, 0);
            c->prepare (fs, 1024);
            const double e = estalo (*c, p, 0.0f, 100.0f, [&] (const float* i, float* l, float* r, int n) { c->process (i, l, r, n); });
            if (e > pior) { pior = e; qual = juce::String (p); }
        }
        confere ("voz: girar de uma vez nao estala", pior < 0.8, "o maior e o " + qual + ", " + juce::String (pior, 2) + "%");
    }

    // ---------- valores inválidos ----------
    void invalidos()
    {
        auto c = std::make_unique<GuitarChain>();
        c->prepare (fs, 1024);
        std::vector<float> x (480, 0.05f), l (480), r (480);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        auto rodar = [&] (int blocos) { bool ok = true; float soma = 0; for (int b = 0; b < blocos; ++b) { for (size_t i = 0; i < 480; ++i) x[i] = 0.05f * (float) std::sin (0.03 * (double) (b * 480 + (int) i)); if (b == 1) x[7] = x[9] = nan; c->process (x.data(), l.data(), r.data(), 480); for (size_t i = 0; i < 480; ++i) { if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) ok = false; soma += std::abs (l[i]); } } return ok && soma > 1.0f; };
        confere ("entrada invalida: o som continua", rodar (20));
        c->setParam (GuitarChain::ampVolume, nan); c->setParam (GuitarChain::ampGrave, 1.0e30f); c->setParam (GuitarChain::revMix, -std::numeric_limits<float>::infinity());
        confere ("botao com valor invalido: ignorado", rodar (40));
        confere ("nada para reparar", ! c->quebrou());
    }

    // ---------- entrada da guitarra no modo automático ----------
    void entradas()
    {
        auto g = [] (std::initializer_list<const char*> l) { juce::StringArray a; for (auto* x : l) a.add (juce::String::fromUTF8 (x)); return Entradas::guitarra (a); };
        auto v = [] (std::initializer_list<const char*> l) { juce::StringArray a; for (auto* x : l) a.add (juce::String::fromUTF8 (x)); return Entradas::voz (a); };
        const char *placa = "Entrada (Realtek(R) Audio)", *mic = "Microfone (fifine Microphone)", *cam = "Microfone (HD Webcam USB)", *cabo = "Voicemeeter Out B1 (VB-Audio Voicemeeter VAIO)", *mix = "Mixagem estéreo (Realtek(R) Audio)",
                   *usb = "Analogue 1 + 2 (USB Audio Interface)", *codec = "Microfone (USB Audio CODEC)", *linha = "Linha (2- Interface USB)", *guit = "Microfone (USB Guitar Adapter)", *fone = "Headset (Fone Bluetooth Hands-Free)";
        confere ("placa do computador", g ({ mic, cabo, placa, cam }) == placa, g ({ mic, cabo, placa, cam }));
        confere ("sem guitarra: nenhuma", g ({ mic, cabo, cam, fone }).isEmpty(), g ({ mic, cabo, cam, fone }));
        confere ("interface USB", g ({ mic, cabo, usb }) == usb && g ({ linha, mic }) == linha && g ({ cam, codec }) == codec && g ({ mic, guit }) == guit);
        confere ("interface USB tem preferencia sobre a placa", g ({ placa, mic, usb }) == usb);
        confere ("mixagem estereo nao e guitarra", g ({ mix, mic }).isEmpty());
        confere ("microfone da voz", v ({ placa, cabo, cam, mic }) == mic && v ({ usb, mic }) == mic && v ({ usb, placa, cam }).isEmpty(), v ({ usb, placa, cam }));
    }

    // ---------- calibração: o som volta pela entrada com um atraso conhecido ----------
    void calibracao()
    {
        auto medir = [] (int atrasoG, float ganhoG, int atrasoM, float ganhoM, float chiado)
        {
            auto c = std::make_unique<Calibrador>();
            c->preparar (fs);
            c->comecar();
            juce::Random rnd (5);
            std::vector<float> saiu, g (480), m (480), l (480), r (480);
            for (int b = 0; b < 600 && ! c->terminou(); ++b)
            {
                for (int i = 0; i < 480; ++i)
                {
                    auto volta = [&] (int a, float k) { const int j = (int) saiu.size() + i - a; return (j >= 0 && j < (int) saiu.size() ? saiu[(size_t) j] * k : 0.0f) + (rnd.nextFloat() * 2 - 1) * chiado; };
                    g[(size_t) i] = volta (atrasoG, ganhoG); m[(size_t) i] = volta (atrasoM, ganhoM);
                }
                c->processar (g.data(), nullptr, m.data(), l.data(), r.data(), 480, 0.36f);
                saiu.insert (saiu.end(), l.begin(), l.end());
            }
            return std::pair { c->resultado (Calibrador::guitarra), c->resultado (Calibrador::microfone) };
        };
        auto obs = [] (std::pair<int, int> x) { return juce::String (x.first) + " / " + juce::String (x.second); };
        const auto a = medir (2117, 0.02f, 9000, 0.0f, 0.0004f), b = medir (900, 0.0f, 12345, 0.3f, 0.002f), c = medir (0, 0, 0, 0, 0.01f), d = medir (6240, -0.01f, 7000, 0.05f, 0.0003f);
        confere ("sinal fraco na guitarra", std::abs (a.first - 2117) <= 2 && a.second < 0, obs (a));
        confere ("so o microfone captou", b.first < 0 && std::abs (b.second - 12345) <= 2, obs (b));
        confere ("so chiado: nao inventa valor", c.first < 0 && c.second < 0, obs (c));
        confere ("os dois, com a fase invertida", std::abs (d.first - 6240) <= 2 && std::abs (d.second - 7000) <= 2, obs (d));
    }

    // ---------- transmissão: cada parte com um nível próprio, para saber quem está na mistura ----------
    void transmissao()
    {
        constexpr int n = 480;
        auto sai = [] (std::initializer_list<std::pair<const char*, float>> ajustes, bool violao = false)
        {
            Transmissao t; t.prepare (fs);
            for (auto& [qual, v] : ajustes) t.ajustar (qual, v);
            std::vector<float> inst (n, 0.1f), mic (n, 0.02f), toca (n, 0.004f), l (n), r (n);
            for (int b = 0; b < 40; ++b) t.process (inst.data(), inst.data(), mic.data(), mic.data(), violao, toca.data(), toca.data(), l.data(), r.data(), n);
            return l.back() == r.back() ? l.back() / 0.9f : -1.0f;
        };
        auto perto = [] (float a, float b) { return std::abs (a - b) < 0.0002f; };
        auto x = [] (float v) { return juce::String (v, 4); };
        const float tudo = sai ({}), soVoz = sai ({ { "instrumento", 0.0f }, { "loops", 0.0f } }), semVoz = sai ({ { "voz", 0.0f } }), soLoops = sai ({ { "instrumento", 0.0f }, { "voz", 0.0f } }), nada = sai ({ { "instrumento", 0.0f }, { "voz", 0.0f }, { "loops", 0.0f } });
        confere ("transmissao: tudo ligado", perto (tudo, 0.124f), x (tudo));
        confere ("so a voz, sem a voz, so os loops, nada", perto (soVoz, 0.02f) && perto (semVoz, 0.104f) && perto (soLoops, 0.004f) && perto (nada, 0.0f), x (soVoz) + " " + x (semVoz) + " " + x (soLoops) + " " + x (nada));
        confere ("violao pelo microfone conta como instrumento", perto (sai ({ { "voz", 0.0f } }, true), 0.124f) && perto (sai ({ { "instrumento", 0.0f } }, true), 0.004f));
        const float zero = sai ({ { "nivel", 0.0f } }), meio = sai ({ { "nivel", 40.0f } }), alto = sai ({ { "nivel", 100.0f } });
        confere ("nivel de envio: 0, 40 e 100", perto (zero, 0.0f) && perto (meio, 0.031f) && perto (alto, 0.1938f), x (zero) + " " + x (meio) + " " + x (alto));

        // desligar uma parte tocando não estala, e nada passa do limite
        Transmissao t; t.prepare (fs);
        std::vector<float> a (n, 0.8f), z (n, 0.0f), l (n), r (n);
        float salto = 0, antes = 0.72f, topo = 0;
        for (int b = 0; b < 60; ++b)
        {
            if (b == 20) t.ajustar ("instrumento", 0.0f);
            if (b == 40) { t.ajustar ("instrumento", 1.0f); t.ajustar ("nivel", 100.0f); }
            t.process (a.data(), a.data(), z.data(), z.data(), false, a.data(), a.data(), l.data(), r.data(), n);
            for (int i = 0; i < n; ++i) { if (b > 2 && b < 40) salto = juce::jmax (salto, std::abs (l[(size_t) i] - antes)); antes = l[(size_t) i]; topo = juce::jmax (topo, antes); }
        }
        confere ("ligar e desligar sem estalo, dentro do limite", salto < 0.01f && topo < 0.9f, x (salto) + " " + x (topo));

        // o metrônomo fica de fora: com ele ligado, a parte dos loops e da bateria não muda; o som ao vivo também não entra
        auto partes = [] (bool metronomo, bool bateria)
        {
            auto g = std::make_unique<Groove>(); g->prepare (fs, 0, 0); g->setMetronomo (metronomo); g->setPattern (0, 0x1111); g->setDrums (bateria);
            float fone = 0, toca = 0;
            for (int b = 0; b < 200; ++b)
            {
                std::vector<float> l2 (n, 0.25f), r2 (n, 0.25f), tl (n), tr (n);
                g->process (l2.data(), r2.data(), nullptr, nullptr, n, tl.data(), tr.data());
                for (size_t i = 0; i < (size_t) n; ++i) { fone = juce::jmax (fone, std::abs (l2[i] - 0.25f)); toca = juce::jmax (toca, std::abs (tl[i])); }
            }
            return std::pair { fone, toca };
        };
        const auto clique = partes (true, false), bat = partes (false, true);
        confere ("metronomo so no fone", clique.first > 0.1f && clique.second == 0.0f, x (clique.first) + " " + x (clique.second));
        confere ("bateria no fone e na transmissao", bat.first > 0.1f && std::abs (bat.first - bat.second) < 0.0001f, x (bat.first) + " " + x (bat.second));
    }

    void testeDeSaida()
    {
        TesteDeSaida t; t.prepare (fs);
        auto lados = [&t] (double segundos)
        {
            std::pair<float, float> m { 0.0f, 0.0f };
            for (int b = 0; b < (int) (segundos * 100); ++b)
            {
                std::vector<float> l (480, 0.0f), r (480, 0.0f);
                t.process (l.data(), r.data(), 480, 0.5f);
                for (size_t i = 0; i < 480; ++i) { m.first = juce::jmax (m.first, std::abs (l[i])); m.second = juce::jmax (m.second, std::abs (r[i])); }
            }
            return m;
        };
        const auto antes = lados (0.5); t.comecar();
        const auto esquerdo = lados (0.7), direito = lados (0.7), depois = lados (0.5);
        confere ("teste de saida: esquerdo, direito e silencio", antes.first == 0 && antes.second == 0 && esquerdo.first > 0.08f && esquerdo.second == 0 && direito.first == 0 && direito.second > 0.08f && depois.first == 0 && depois.second == 0,
                 juce::String (esquerdo.first, 3) + " " + juce::String (direito.second, 3));
    }

    // ---------- os pedais em outras taxas de amostragem: a placa pode ser de 44,1, 96 ou 192 kHz ----------
    void taxas()
    {
        auto nivel = [] (double taxa, const char* id, bool& finito)
        {
            GuitarChain c; for (auto* d : { "gate.on", "delay.on", "rev.on" }) c.setParam (GuitarChain::paramIndex (d), 0);
            if (id != nullptr) c.setParam (GuitarChain::paramIndex (juce::String (id) + ".on"), 1);
            c.prepare (taxa, 512);
            double e = 0; const int total = (int) (taxa * 4) / 512; std::vector<float> x (512), l (512), r (512);
            for (int b = 0; b < total; ++b)
            {
                for (size_t i = 0; i < 512; ++i) { const double t = (double) (b * 512 + (int) i) / taxa, a = std::exp (-2.0 * std::fmod (t, 1.0)); x[i] = (float) (a * (0.08 * std::sin (juce::MathConstants<double>::twoPi * 196 * t) + 0.05 * std::sin (juce::MathConstants<double>::twoPi * 392 * t) + 0.03 * std::sin (juce::MathConstants<double>::twoPi * 880 * t))); }
                c.process (x.data(), l.data(), r.data(), 512);
                for (size_t i = 0; i < 512; ++i) { if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) finito = false; e += l[i] * l[i] + r[i] * r[i]; }
            }
            return 10 * std::log10 (e / taxa);
        };
        for (double taxa : { 44100.0, 96000.0, 192000.0 })
        {
            double pior = 0; juce::String qual; bool finito = true;
            for (auto* id : { (const char*) nullptr, "oitavas", "wah", "comp", "fuzz", "solo", "dist", "sat", "phaser", "flanger", "chorus", "tremolo", "eco", "delay", "mola", "rev" })
                if (const double d = std::abs (nivel (taxa, id, finito) - nivel (fs, id, finito)); d > pior) { pior = d; qual = id != nullptr ? id : "sem pedais"; }
            confere ("pedais iguais em " + juce::String (taxa / 1000, 1) + " kHz", finito && pior < 1.5, "a maior diferenca e " + qual + ", " + juce::String (pior, 2) + " dB");
        }
    }

    // ---------- loop: comandos ao acaso, um atrás do outro, como em um ensaio agitado ----------
    void loopAoAcaso()
    {
        int comandos = 0; bool finito = true, marcador = true, tamanho = true; float pico = 0;
        for (int semente = 1; semente <= 4; ++semente)
        {
            juce::Random r (semente); auto g = std::make_unique<Groove>(); g->prepare (fs, 960, 480);
            juce::Array<int> ids; int proximo = 1; for (int i = 0; i < 4; ++i) { g->addTrack (proximo); ids.add (proximo++); }
            auto uma = [&] { return ids[r.nextInt (ids.size())]; };
            juce::AudioBuffer<float> io (2, 480);
            for (int b = 0, falta = 0; b < 6000; ++b)      // 60 s
            {
                if (--falta <= 0)
                {
                    ++comandos; falta = 3 + r.nextInt (60);
                    switch (r.nextInt (17))
                    {
                        case 0: case 1: case 2: case 3: g->pressRec (uma(), r.nextInt (30)); break;
                        case 4: g->stopAll(); break;
                        case 5: case 6: g->playAll(); break;
                        case 7: g->undo(); break;
                        case 8: g->setMuted (uma(), r.nextBool()); break;
                        case 9: g->clearTrack (uma()); break;
                        case 10: { const double a = r.nextDouble() * 0.6, z = a + 0.1 + r.nextDouble() * (0.9 - a); juce::Array<juce::var> par { a + (z - a) * 0.3, a + (z - a) * 0.5 }, aparos { juce::var (par) }; g->setCorte (a, z, r.nextBool() ? juce::var (aparos) : juce::var()); break; }
                        case 11: g->autoCorte(); break;
                        case 12: g->setPosicao (r.nextDouble()); break;
                        case 13: g->setDrums (r.nextBool()); g->requestFill(); break;
                        case 14: g->setMetronomo (r.nextBool()); g->setCountIn (r.nextBool()); g->setBpm (60.0f + r.nextFloat() * 120.0f); break;
                        case 15: { const int id = uma(); g->hideTrack (id, true); g->hideTrack (id, false); g->setTrackVolume (id, r.nextFloat() * 100.0f); break; }
                        default: if (ids.size() < 8) { g->addTrack (proximo); ids.add (proximo++); } break;
                    }
                }
                for (int i = 0; i < 480; ++i) { const float v = 0.1f * (float) std::sin (0.02 * (double) (b * 480 + i)); io.setSample (0, i, v); io.setSample (1, i, v); }
                g->service(); g->process (io.getWritePointer (0), io.getWritePointer (1), nullptr, nullptr, 480);
                if (! efx::tudoFinito (io.getReadPointer (0), 480) || ! efx::tudoFinito (io.getReadPointer (1), 480)) finito = false;
                pico = juce::jmax (pico, io.getMagnitude (0, 480));
                if (b % 50 == 0) { const auto d = g->describe(); const double pos = d["pos"], dur = d["dur"]; if (pos < 0 || pos > 1) marcador = false; if (dur < 0 || dur > 200) tamanho = false; }
            }
        }
        confere ("loop: comandos ao acaso, som sempre valido", finito && pico < 40, juce::String (comandos) + " comandos, pico " + juce::String (pico, 2));
        confere ("loop: marcador e tamanho sempre dentro do loop", marcador && tamanho);
    }

    static juce::String rodar()
    {
        TesteCorrecoes t;
        t.saida(); t.botoes(); t.invalidos(); t.entradas(); t.calibracao(); t.transmissao(); t.testeDeSaida(); t.taxas(); t.loopAoAcaso();
        t.txt << (t.falhas == 0 ? "TUDO CERTO" : "FALHAS: " + juce::String (t.falhas)) << "\n";
        return t.txt;
    }
};
