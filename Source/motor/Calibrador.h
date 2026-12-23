#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <vector>

// Mede o atraso de verdade entre o que sai no fone e o que volta pela entrada: toca 6 cliques, grava a guitarra e o microfone
// e procura cada clique na gravação. Não aloca memória na thread de áudio.
class Calibrador
{
public:
    enum Entrada { guitarra = 0, microfone };

    void preparar (double sampleRate)
    {
        ligado = false;
        fs = sampleRate;
        intervalo = (int) (0.6 * fs); busca = (int) (0.5 * fs);
        clique.resize ((size_t) (0.012 * fs));                 // varredura curta de 700 a 5000 Hz, com começo e fim suaves
        double fase = 0;
        for (size_t i = 0; i < clique.size(); ++i)
        {
            const double t = (double) i / (double) clique.size();
            fase += juce::MathConstants<double>::twoPi * (700.0 + 4300.0 * t) / fs;
            clique[i] = (float) (std::sin (fase) * std::pow (std::sin (juce::MathConstants<double>::pi * t), 2.0));
        }
        for (auto& g : gravado) g.assign ((size_t) (intervalo * vezes), 0.0f);
    }

    void comecar()              { pos = 0; pronto = false; ligado = true; }
    void parar()                { ligado = false; }
    bool medindo() const        { return ligado.load(); }
    bool terminou() const       { return pronto.load(); }

    // thread de áudio: só o clique sai; as entradas são guardadas
    void processar (const float* g1, const float* g2, const float* mic, float* l, float* r, int n, float volume) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            float s = 0;
            if (pos < intervalo * vezes)
            {
                const auto k = (size_t) (pos % intervalo);
                if (k < clique.size()) s = clique[k] * volume;
                gravado[guitarra][(size_t) pos]  = (g1 != nullptr ? g1[i] : 0.0f) + (g2 != nullptr ? g2[i] : 0.0f);
                gravado[microfone][(size_t) pos] = mic != nullptr ? mic[i] : 0.0f;
                ++pos;
            }
            else if (ligado) { ligado = false; pronto = true; }
            l[i] = s; r[i] = s;
        }
    }

    // thread da tela, depois de terminar: o atraso em amostras, ou −1 se o clique não foi captado
    int resultado (Entrada qual) const
    {
        const auto& x = gravado[qual];
        std::vector<int> achados;
        std::vector<float> c ((size_t) busca);
        const int m = (int) clique.size();
        for (int k = 0; k < vezes; ++k)
        {
            const int ini = k * intervalo;
            double soma = 0; float maior = 0; int onde = 0;
            for (int d = 0; d < busca; ++d)
            {
                float s = 0;
                for (int i = 0; i < m && ini + d + i < (int) x.size(); ++i) s += x[(size_t) (ini + d + i)] * clique[(size_t) i];
                s = std::abs (s); c[(size_t) d] = s; soma += (double) s * s;
                if (s > maior) { maior = s; onde = d; }
            }
            const double media = std::sqrt (soma / busca);
            if (maior > 1.0e-6f && maior > 6.0 * media) achados.push_back (onde);
        }
        if ((int) achados.size() < 4) return -1;
        std::sort (achados.begin(), achados.end());
        const int meio = achados[achados.size() / 2], perto = (int) (0.001 * fs);
        double soma = 0; int quantos = 0;
        for (int a : achados) if (std::abs (a - meio) <= perto) { soma += a; ++quantos; }
        return quantos >= 4 ? (int) std::round (soma / quantos) : -1;
    }

private:
    static constexpr int vezes = 6;
    double fs = 48000;
    int intervalo = 28800, busca = 24000, pos = 0;
    std::vector<float> clique, gravado[2];
    std::atomic<bool> ligado { false }, pronto { false };
};
