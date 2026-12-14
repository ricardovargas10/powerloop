#pragma once
#include <JuceHeader.h>

// Afinador: a thread de áudio só guarda o som (reduzido para ~12 kHz) num anel; a análise (YIN) roda na
// thread da tela, 15 vezes por segundo. Alcança de ~25 Hz (baixo de 5 cordas) a ~1.400 Hz.
class Afinador
{
public:
    struct Leitura { bool ok = false; float freq = 0, cents = 0, nivel = 0; int nota = 0, oitava = 0; };

    std::atomic<bool> ligado { false };

    void preparar (double sampleRate)
    {
        passo = juce::jmax (1, (int) std::round (sampleRate / 12000.0));
        taxa = sampleRate / passo;
        acum = 0.0f; contagem = 0;
    }

    // thread da tela
    void ligar (bool sim)
    {
        inicio = escrita.load (std::memory_order_acquire);   // só vale o som de agora em diante
        suave = 0;
        ligado.store (sim);
    }

    // thread de áudio
    void escrever (const float* x, int n)
    {
        if (x == nullptr) return;
        auto w = escrita.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            acum += x[i];
            if (++contagem == passo)
            {
                anel[(size_t) (w & (tam - 1))] = acum / (float) passo;
                ++w; acum = 0.0f; contagem = 0;
            }
        }
        escrita.store (w, std::memory_order_release);
    }

    // thread da tela
    Leitura analisar()
    {
        Leitura r;
        const auto w = escrita.load (std::memory_order_acquire);
        if (w - inicio < (uint32_t) janela) return r;

        double media = 0, soma = 0;
        for (int i = 0; i < janela; ++i) { buf[(size_t) i] = anel[(size_t) ((w - (uint32_t) janela + (uint32_t) i) & (tam - 1))]; media += buf[(size_t) i]; }
        media /= janela;
        for (auto& v : buf) { v -= (float) media; soma += (double) v * v; }
        r.nivel = (float) std::sqrt (soma / janela);
        if (r.nivel < 0.002f) { suave = 0; return r; }

        // YIN: diferença normalizada; o primeiro vale abaixo do limite é o período (evita erro de oitava)
        constexpr int W = janela / 2;
        const int tauMin = juce::jmax (2, (int) (taxa / 1400.0));
        double acumulado = 0;
        d[0] = 1.0f;
        for (int tau = 1; tau < W; ++tau)
        {
            double s = 0;
            for (int j = 0; j < W; ++j) { const float df = buf[(size_t) j] - buf[(size_t) (j + tau)]; s += (double) df * df; }
            acumulado += s;
            d[(size_t) tau] = acumulado > 0 ? (float) (s * tau / acumulado) : 1.0f;
        }
        int tau = -1;
        for (int t = tauMin; t < W - 1; ++t)
            if (d[(size_t) t] < 0.15f)
            {
                while (t + 1 < W - 1 && d[(size_t) (t + 1)] < d[(size_t) t]) ++t;
                tau = t;
                break;
            }
        if (tau < 0) { suave = 0; return r; }

        const float a = d[(size_t) (tau - 1)], b = d[(size_t) tau], c = d[(size_t) (tau + 1)];
        const float den = a - 2.0f * b + c;
        const double t = tau + (std::abs (den) > 1e-9f ? 0.5 * (a - c) / den : 0.0);
        r.freq = (float) (taxa / t);

        // suaviza só dentro da mesma nota, pra o ponteiro não tremer
        const double midi = 69.0 + 12.0 * std::log2 (r.freq / 440.0);
        suave = (suave > 0 && std::abs (midi - suave) < 0.5) ? suave * 0.6 + midi * 0.4 : midi;
        const int nn = (int) std::lround (suave);
        r.nota = ((nn % 12) + 12) % 12;
        r.oitava = nn / 12 - 1;
        r.cents = (float) ((suave - nn) * 100.0);
        r.ok = true;
        return r;
    }

private:
    static constexpr int tam = 4096, janela = 1024;
    std::array<float, tam> anel {};
    std::atomic<uint32_t> escrita { 0 };
    uint32_t inicio = 0;
    int passo = 4, contagem = 0;
    float acum = 0.0f;
    double taxa = 12000.0, suave = 0;
    std::array<float, janela> buf {};
    std::array<float, janela / 2> d {};
};
