#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <vector>

// Ponte entre dois aparelhos de som com relógios diferentes
// (ex.: microfone USB → placa do PC, ou placa do PC → cabo virtual da chamada).
// Um lado escreve e o outro lê. Quem lê acerta a velocidade bem de leve (no máximo 0,4%)
// pra fila não encher nem esvaziar com o tempo. Não aloca memória depois de criada.
//
// A fila é medida contando também o que o outro aparelho já captou e ainda não entregou
// (pelo tempo desde a última entrega): assim a medida não pula a cada bloco e a afinação não balança.
class Ponte
{
public:
    Ponte()
    {
        L.assign ((size_t) cap, 0.0f);
        R.assign ((size_t) cap, 0.0f);
    }

    // pede pra quem lê recomeçar; blocos = bloco de quem escreve + bloco de quem lê (em amostras)
    void reiniciar (int blocos, double taxa)
    {
        fsMs.store (taxa / 1000.0);
        const int a = juce::jlimit (64, cap / 4, 2 * blocos + 96);
        pedidoFeito.store (a);
        pedido.store (a);
    }

    // quanto de atraso a ponte põe (em amostras), pra compensar na gravação
    int atraso() const { return pedidoFeito.load(); }

    // ===== lado que escreve =====
    void escrever (const float* l, const float* r, int n, double agoraMs = -1) noexcept
    {
        const int64_t wi = w.load (std::memory_order_relaxed);
        const int64_t ri = lido.load (std::memory_order_acquire);
        if (wi + n - ri > cap - 8)
            return;   // cheia (quem lê parou): perde este pedaço

        for (int i = 0; i < n; ++i)
        {
            const size_t k = (size_t) ((wi + i) & mask);
            L[k] = l[i];
            R[k] = r != nullptr ? r[i] : l[i];
        }
        ultimoBloco.store (n, std::memory_order_relaxed);
        tEscrita.store (agoraMs >= 0 ? agoraMs : juce::Time::getMillisecondCounterHiRes(), std::memory_order_relaxed);
        w.store (wi + n, std::memory_order_release);
    }

    // ===== lado que lê: sempre devolve n amostras (silêncio quando não tem) =====
    void ler (float* l, float* r, int n, double agoraMs = -1) noexcept
    {
        const int64_t wi = w.load (std::memory_order_acquire);
        const double tw = tEscrita.load (std::memory_order_relaxed);
        const int bw = ultimoBloco.load (std::memory_order_relaxed);

        const int pd = pedido.exchange (-1);
        if (pd > 0) { alvo = pd; pos = (double) wi; pronto = false; razao = 1.0; integ = 0.0; suaveOk = false; }

        double fila = (double) wi - pos;

        if (fila > cap / 2)                 // ficou muito pra trás: pula pra perto do fim
        {
            pos = (double) wi - alvo;
            fila = alvo;
        }

        if (! pronto)
        {
            if (fila < alvo) { silencio (l, r, 0, n); publicar(); return; }
            pronto = true;
        }

        // fila "de verdade": o que chegou + o que o outro lado já captou desde a última entrega
        const double agora = agoraMs >= 0 ? agoraMs : juce::Time::getMillisecondCounterHiRes();
        const double captado = juce::jlimit (0.0, 2.0 * bw, (agora - tw) * fsMs.load());
        const double virt = fila + captado;
        if (! suaveOk) { suave = virt; suaveOk = true; }
        suave += (virt - suave) * 0.02;

        const double e = suave - alvo;
        integ = juce::jlimit (-0.003, 0.003, integ + e * 5.0e-9);
        razao = 1.0 + juce::jlimit (-0.004, 0.004, e * 5.0e-6 + integ);

        for (int i = 0; i < n; ++i)
        {
            if (pos + 1.0 >= (double) wi)   // acabou o que tinha: espera encher de novo
            {
                silencio (l, r, i, n);
                pronto = false;
                break;
            }

            const int64_t k = (int64_t) pos;
            const float f = (float) (pos - (double) k);
            const size_t a = (size_t) (k & mask), b = (size_t) ((k + 1) & mask);
            l[i] = L[a] + (L[b] - L[a]) * f;
            if (r != nullptr) r[i] = R[a] + (R[b] - R[a]) * f;
            pos += razao;
        }

        publicar();
    }

private:
    void publicar() noexcept { lido.store ((int64_t) pos, std::memory_order_release); }

    static void silencio (float* l, float* r, int de, int n) noexcept
    {
        for (int i = de; i < n; ++i) { l[i] = 0.0f; if (r != nullptr) r[i] = 0.0f; }
    }

    static constexpr int cap = 1 << 15, mask = cap - 1;   // ~0,7 s a 48 kHz
    std::vector<float> L, R;
    std::atomic<int64_t> w { 0 }, lido { 0 };
    std::atomic<int> pedido { 2016 }, pedidoFeito { 2016 }, ultimoBloco { 480 };
    std::atomic<double> tEscrita { 0.0 }, fsMs { 48.0 };

    // só de quem lê
    double pos = 0.0, razao = 1.0, integ = 0.0, suave = 0.0;
    int alvo = 2016;
    bool pronto = false, suaveOk = false;
};
