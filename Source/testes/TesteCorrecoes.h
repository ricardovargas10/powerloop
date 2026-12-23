#pragma once

#include <JuceHeader.h>
#include "../motor/Corrente.h"
#include "../motor/Voz.h"
#include "../motor/Saida.h"
#include "../motor/Entradas.h"
#include "../motor/Calibrador.h"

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
                          "sat.ganho", "sat.tom", "sat.nivel", "chorus.vel", "chorus.prof", "chorus.nivel", "eco.rep", "eco.mix", "delay.rep", "delay.mix", "mola.decai", "mola.tom", "mola.mix", "rev.tamanho", "rev.tom", "rev.mix",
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

    static juce::String rodar()
    {
        TesteCorrecoes t;
        t.saida(); t.botoes(); t.invalidos(); t.entradas(); t.calibracao();
        t.txt << (t.falhas == 0 ? "TUDO CERTO" : "FALHAS: " + juce::String (t.falhas)) << "\n";
        return t.txt;
    }
};
