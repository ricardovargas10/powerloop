#pragma once

#include <JuceHeader.h>
#include <atomic>

// Teste da saída: um toque curto no lado esquerdo e outro no direito, somados ao que estiver tocando.
class TesteDeSaida
{
public:
    static constexpr double cada = 0.7;              // segundos de cada lado

    void prepare (double sampleRate) { fs = sampleRate; pos = -1; }
    void comecar() { pedido.store (true); }

    void process (float* l, float* r, int n, float volume) noexcept
    {
        if (pedido.exchange (false)) pos = 0;
        if (pos < 0) return;
        const int lado = (int) (cada * fs);
        for (int i = 0; i < n && pos >= 0; ++i)
        {
            const bool direito = pos >= lado;
            const double t = (double) (pos - (direito ? lado : 0)) / fs, dois = juce::MathConstants<double>::twoPi * t;
            const float y = (float) ((std::sin (dois * 660.0) + 0.5 * std::sin (dois * 990.0)) * 0.3 * juce::jmin (1.0, t / 0.004) * std::exp (-t / 0.16)) * volume;
            (direito ? r : l)[i] += y;
            if (++pos >= 2 * lado) pos = -1;
        }
    }

private:
    double fs = 48000;
    int pos = -1;
    std::atomic<bool> pedido { false };
};
