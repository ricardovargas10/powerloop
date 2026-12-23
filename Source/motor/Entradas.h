#pragma once

#include <JuceHeader.h>

// Qual entrada é a guitarra e qual é o microfone, pelo nome que o Windows dá ao aparelho (modo Automático).
struct Entradas
{
    static juce::String guitarra (const juce::StringArray& nomes) { return melhor (nomes, notaDeGuitarra); }
    static juce::String voz (const juce::StringArray& nomes)      { return melhor (nomes, notaDeVoz); }

private:
    static bool tem (const juce::String& texto, std::initializer_list<const char*> palavras)
    {
        for (auto* p : palavras) if (texto.contains (juce::String::fromUTF8 (p))) return true;
        return false;
    }

    static juce::String melhor (const juce::StringArray& nomes, int (*nota) (const juce::String&))
    {
        juce::String r;
        int maior = 0;
        for (auto& n : nomes)
            if (const int x = nota (n.toLowerCase()); x > maior) { maior = x; r = n; }
        return r;
    }

    // nunca são guitarra nem voz: câmeras, fones Bluetooth, cabos virtuais e a mixagem do próprio Windows
    static bool nunca (const juce::String& n)
    {
        return tem (n, { "cam", "headset", "hands-free", "bluetooth", "voicemeeter", "vb-audio", "cable", "virtual", "mixagem", "stereo mix", "loopback" });
    }
    static bool daPlaca (const juce::String& n)   { return tem (n, { "realtek", "high definition" }); }
    static bool interfaceUsb (const juce::String& n)
    {
        return tem (n, { "guitar", "instrument", "hi-z", "interface", "codec", "analog" })
            || (tem (n, { "usb" }) && tem (n, { "line", "linha", "input", "entrada", "in 1" }));
    }

    static int notaDeGuitarra (const juce::String& n)
    {
        if (nunca (n)) return 0;
        if (! daPlaca (n) && interfaceUsb (n)) return tem (n, { "guitar", "instrument" }) ? 4 : 3;   // quem liga uma interface toca por ela
        if (daPlaca (n) || tem (n, { "line in", "entrada de linha" })) return 2;
        return 0;
    }

    static int notaDeVoz (const juce::String& n)
    {
        if (nunca (n) || notaDeGuitarra (n) > 0) return 0;
        return tem (n, { "microfone", "microphone", "mic" }) ? 2 : tem (n, { "usb" }) ? 1 : 0;
    }
};
