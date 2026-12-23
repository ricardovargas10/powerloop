#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <vector>

// O que o Loop Station guarda: o loop (um só para todas as faixas), as camadas de som e as faixas.
struct LoopTipos
{
    static constexpr int chunkBits = 19, chunkLen = 1 << chunkBits, chunkMask = chunkLen - 1;   // pedaços de ~11 s
    static constexpr int maxChunks = 600;                                                        // até ~109 min
    static constexpr int peakBits = 10;                                                          // 1 pico a cada 1024 amostras
    static constexpr int numBins = 140;
    static constexpr int maxCamadas = 40, maxAparos = 8;
    static constexpr float quieto = 0.008f;                                                      // abaixo disso é só chiado: não grava nem aparece na onda

    enum Estado { Vazia = 0, Contagem, Gravando, ComSom };

    // trechos aparados (fora do loop), em amostras do loop inteiro, em ordem e sem sobrepor
    struct Aparos { int n = 0, ini[maxAparos] {}, fim[maxAparos] {}; };

    // O loop é um só para todas as faixas. "cheio" é a primeira gravação inteira.
    // Toca a janela [ini, ini + vao) sem os trechos aparados: "len" amostras, emendadas.
    struct Laco
    {
        int cheio = 0, ini = 0, vao = 0, len = 0, autoIni = 0, autoLen = 0;
        Aparos ap;

        void janela (int novoIni, int novoVao, const Aparos& a) noexcept
        {
            ini = novoIni; vao = len = novoVao; ap = a;
            for (int i = 0; i < ap.n; ++i) len -= ap.fim[i] - ap.ini[i];
        }

        int ponto (int p) const noexcept      // ponto p do que toca -> amostra do loop inteiro
        {
            int k = ini + p;
            for (int i = 0; i < ap.n && k >= ap.ini[i]; ++i) k += ap.fim[i] - ap.ini[i];
            return k;
        }

        int toca (int k) const noexcept       // o contrário; dentro de um trecho aparado, vale a emenda
        {
            int p = k - ini;
            for (int i = 0; i < ap.n && k > ap.ini[i]; ++i) p -= std::min (k, ap.fim[i]) - ap.ini[i];
            return juce::jlimit (0, juce::jmax (0, len - 1), p);
        }

        bool igual (const Laco& o) const noexcept
        {
            if (cheio != o.cheio || ini != o.ini || vao != o.vao || ap.n != o.ap.n) return false;
            for (int i = 0; i < ap.n; ++i) if (ap.ini[i] != o.ap.ini[i] || ap.fim[i] != o.ap.fim[i]) return false;
            return true;
        }
    };

    // Uma camada de som. A primeira gravação cresce em pedaços; as outras já nascem do tamanho do loop.
    struct Audio
    {
        float* L[maxChunks] {};
        float* R[maxChunks] {};
        std::vector<std::unique_ptr<float[]>> own;
        std::atomic<int> chunks { 0 };
        std::vector<float> peaks;
        int zero = 0;                    // amostra em que o loop inteiro começa (a primeira gravação compensa o atraso aqui)
        int janIni = 0, janVao = -1;     // janela do loop em que a volta (fim -> começo) já é contínua nesta camada
        bool completa = false;           // tem som de verdade fora da janela (a primeira gravação)
        float pico = 0;

        explicit Audio (int amostras = 0)
        {
            peaks.assign (amostras > 0 ? (size_t) (amostras >> peakBits) + 2 : (size_t) maxChunks << (chunkBits - peakBits), 0.0f);
            while (amostras > 0 && capacity() < amostras && addChunk()) {}
        }

        bool addChunk()
        {
            const int c = chunks.load();
            if (c >= maxChunks) return false;
            auto l = std::make_unique<float[]> ((size_t) chunkLen);
            auto r = std::make_unique<float[]> ((size_t) chunkLen);
            L[c] = l.get(); R[c] = r.get();
            own.push_back (std::move (l)); own.push_back (std::move (r));
            chunks.store (c + 1, std::memory_order_release);
            return true;
        }

        int capacity() const noexcept { return chunks.load (std::memory_order_acquire) << chunkBits; }

        void escreve (int i, float l, float r, bool soma = false) noexcept
        {
            float& a = L[i >> chunkBits][i & chunkMask];
            float& b = R[i >> chunkBits][i & chunkMask];
            a = soma ? a + l : l;
            b = soma ? b + r : r;
            const float m = juce::jmax (std::abs (a), std::abs (b));
            if (const auto p = (size_t) (i >> peakBits); p < peaks.size()) peaks[p] = juce::jmax (peaks[p], m);
            pico = juce::jmax (pico, m);
        }

        float l (int i) const noexcept { return L[i >> chunkBits][i & chunkMask]; }
        float r (int i) const noexcept { return R[i >> chunkBits][i & chunkMask]; }
    };

    struct Track
    {
        Track() { camadas.reserve ((size_t) maxCamadas + 8); }

        int id = 0;
        std::atomic<int> estado { Vazia };
        std::atomic<bool> muted { false }, hidden { false }, dirty { true };
        std::atomic<float> volume { 1.0f };
        std::atomic<int> instrumento { 0 };      // 0 guitarra, 1 baixo, 2 violão, 3 voz
        std::atomic<bool> detalhe { false };     // a tela pediu a onda de perto (zoom do corte)
        double detDe = 0, detAte = 1;            // o trecho pedido (fração do loop inteiro)

        // com a trava
        std::vector<std::unique_ptr<Audio>> camadas;   // o que toca: todas somadas
        std::unique_ptr<Audio> grava, reserva;         // a camada em gravação e a próxima, já separada
        Audio* escrevendo = nullptr;
        Audio* anterior = nullptr;                     // camada que fechou agora: termina com um fade enquanto a próxima começa
        Laco guardado;                                 // o loop de quando a faixa foi removida (para restaurar)
        bool primeira = false, exata = false;          // primeira gravação (define o loop); exata = começou pela contagem
        int atraso = 0, pos = 0, escritas = 0, desde = 0, cauda = 0, caudaAnterior = 0, contagem = 0, somEm = -1;
        float ganho = 0.0f;

        std::atomic<int> escritasShared { 0 }, somShared { -1 };
        std::atomic<bool> encheu { false }, querReserva { false };
    };
};
