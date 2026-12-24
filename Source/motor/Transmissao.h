#pragma once

#include "Saida.h"
#include <atomic>

// O que vai para a saída de transmissão (Discord, OBS, videochamadas): instrumento, voz e loops com bateria, cada um ligado
// ou não, com nível próprio. O volume do fone (Master) e o metrônomo não entram nela.
class Transmissao
{
public:
    enum Parte { Instrumento = 0, Voz, Loops, numPartes };

    void prepare (double fs) { limite.prepare (fs); for (int p = 0; p < numPartes; ++p) ganho[p] = alvo (p); }

    // qual: "instrumento", "voz" ou "loops" (0 ou 1) e "nivel" (0 a 100; 80 é o nível de sempre)
    void ajustar (const juce::String& qual, float v)
    {
        if (! std::isfinite (v)) return;
        static const char* nomes[numPartes] = { "instrumento", "voz", "loops" };
        for (int p = 0; p < numPartes; ++p) if (qual == nomes[p]) liga[p].store (v > 0.5f);
        if (qual == "nivel") { const float g = juce::jlimit (0.0f, 100.0f, v) / 80.0f; nivel.store (g * g * 0.9f); }
    }

    // instL/instR: o que se toca ao vivo; mic: a voz (ou o violão, que também é instrumento); tocaL/tocaR: loops e bateria
    void process (const float* instL, const float* instR, const float* micL, const float* micR, bool micEhInstrumento,
                  const float* tocaL, const float* tocaR, float* outL, float* outR, int n) noexcept
    {
        const int mic = micEhInstrumento ? Instrumento : Voz;
        float maior = 0;
        for (int i = 0; i < n; ++i)
        {
            for (int p = 0; p < numPartes; ++p) ganho[p] += (alvo (p) - ganho[p]) * 0.002f;      // sem estalo ao ligar e desligar
            float l = instL[i] * ganho[Instrumento] + micL[i] * ganho[mic] + tocaL[i] * ganho[Loops];
            float r = instR[i] * ganho[Instrumento] + micR[i] * ganho[mic] + tocaR[i] * ganho[Loops];
            limite.process (l, r);
            outL[i] = l; outR[i] = r;
            maior = juce::jmax (maior, std::abs (l), std::abs (r));
        }
        if (maior > pico.load()) pico.store (maior);
    }

    float takePico() { return pico.exchange (0.0f); }

private:
    float alvo (int p) const noexcept { return liga[p].load (std::memory_order_relaxed) ? nivel.load (std::memory_order_relaxed) : 0.0f; }

    std::atomic<bool> liga[numPartes] { true, true, true };
    std::atomic<float> nivel { 0.9f }, pico { 0.0f };
    float ganho[numPartes] { 0.9f, 0.9f, 0.9f };
    efx::Limitador limite;
};
