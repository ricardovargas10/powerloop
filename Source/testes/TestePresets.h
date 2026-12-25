#pragma once

#include <JuceHeader.h>
#include "../motor/Corrente.h"

// Teste interno dos presets de fábrica: toca cada um com uma guitarra simulada, grava em WAV e confere o volume percebido entre eles.
// A lista vem de <pasta>/presets.json, que o testes/testar.py tira de ui/estado/presets-de-fabrica.js.
// Sozinho, para ajustar os sons: PowerLoop.exe --teste-presets <pasta>
struct TestePresets
{
    // 8 segundos: um acorde aberto, um acorde de duas notas e uma frase de notas soltas, no nível de uma guitarra ligada direto na placa
    static std::vector<float> frase (double fs)
    {
        std::vector<float> x ((size_t) (fs * 8), 0.0f);
        juce::Random rnd (11);
        auto corda = [&] (double freq, double em, double dura, float amp)
        {
            std::vector<float> linha ((size_t) (fs / freq));
            for (auto& v : linha) v = rnd.nextFloat() * 2 - 1;
            const size_t n = linha.size(), a = (size_t) (em * fs), b = juce::jmin (x.size(), a + (size_t) (dura * fs));
            for (size_t i = a, k = 0; i < b; ++i, k = (k + 1) % n)
            {
                linha[k] = 0.5f * (linha[k] + linha[(k + 1) % n]) * 0.997f;
                x[i] += linha[k] * amp * (float) juce::jmin (1.0, (double) (b - i) / (0.03 * fs));
            }
        };
        double em = 0;
        for (double f : { 82.4, 123.5, 164.8, 207.7, 246.9, 329.6 }) corda (f, em += 0.012, 1.95, 0.05f);
        corda (110.0, 2.0, 1.95, 0.09f); corda (164.8, 2.012, 1.95, 0.09f);
        em = 4;
        for (double f : { 246.9, 293.7, 329.6, 392.0, 329.6, 293.7, 246.9, 220.0 }) { corda (f, em, 0.48, 0.12f); em += 0.5; }
        for (auto& v : x) v += (rnd.nextFloat() * 2 - 1) * 0.0004f;       // chiado da entrada
        return x;
    }

    // volume percebido: corta o grave que o ouvido quase não percebe, realça o agudo e soma os dois lados
    static double volume (const juce::AudioBuffer<float>& b, double fs)
    {
        double s = 0;
        for (int ch = 0; ch < 2; ++ch)
        {
            efx::Biquad hp, ag;
            hp.highPass (fs, 38, 0.5); ag.shelf (fs, 1500, 4, true);
            for (int i = 0; i < b.getNumSamples(); ++i) { const double v = ag.process (hp.process (b.getSample (ch, i))); s += v * v; }
        }
        return 10 * std::log10 (s / b.getNumSamples() + 1e-12);
    }

    static juce::String rodar (const juce::File& pasta)
    {
        juce::ScopedNoDenormals sem;
        const double fs = 48000;
        const auto x = frase (fs);
        const auto lista = juce::JSON::parse (pasta.getChildFile ("presets.json").loadFileAsString()), receitas = juce::JSON::parse (pasta.getChildFile ("receitas.json").loadFileAsString());
        juce::String t; int falhas = 0, feitos = 0; double base = 0;
        if (auto* presets = lista.getArray())
            for (auto& p : *presets)
            {
                auto ch = std::make_unique<GuitarChain>();
                juce::String faltou;
                juce::StringArray daReceita;
                if (auto* l = receitas.getArray()) for (auto& r : *l) daReceita.add (r["id"].toString());
                ch->prepare (fs, 480); ch->definirReceitas (receitas);
                auto por = [&] (const juce::String& id, float v)
                {
                    if (const int i = GuitarChain::paramIndex (id); i >= 0) ch->setParam (i, v);
                    else if (daReceita.contains (id.upToFirstOccurrenceOf (".", false, false))) ch->setReceita (id, v);
                    else faltou << id << " ";
                };
                if (auto* l = receitas.getArray()) for (auto& r : *l) if (auto* cs = r["controles"].getArray()) for (auto& c : *cs) por (r["id"].toString() + "." + c[0].toString(), (float) (double) c[2]);
                for (auto id : { "gate.on", "delay.on", "rev.on" }) por (id, 0);        // os ligados de fábrica; os outros já começam desligados
                if (auto* l = p["pedais"].getArray()) for (auto& id : *l) por (id.toString() + ".on", 1);
                if (auto* o = p["valores"].getDynamicObject()) for (auto& v : o->getProperties()) por (v.name.toString(), (float) v.value);
                por ("modo.baixo", (int) p["instrumento"] == 1 ? 1.0f : 0.0f);
                ch->prepare (fs, 480);

                juce::AudioBuffer<float> s (2, (int) x.size());
                for (int i = 0; i < s.getNumSamples(); i += 480) ch->process (x.data() + i, s.getWritePointer (0, i), s.getWritePointer (1, i), juce::jmin (480, s.getNumSamples() - i));

                const auto id = p["id"].toString();
                const double v = volume (s, fs), pico = s.getMagnitude (0, s.getNumSamples()), lados = 20 * std::log10 (s.getRMSLevel (0, 0, s.getNumSamples()) / juce::jmax (1.0e-9f, s.getRMSLevel (1, 0, s.getNumSamples())));
                if (feitos++ == 0) base = v;
                const bool ok = faltou.isEmpty() && std::isfinite (v) && std::abs (v - base) <= 1.0 && pico < 0.9 && std::abs (lados) < 2;
                if (! ok) ++falhas;
                t << (ok ? "ok     " : "FALHOU ") << id << "  [" << juce::String (v - base, 1) << " dB do primeiro, pico " << juce::String (pico, 2) << ", lados " << juce::String (lados, 1) << " dB" << (faltou.isEmpty() ? juce::String() : ", nao existe: " + faltou) << "]\n";

                auto f = pasta.getChildFile ("preset-" + id.fromFirstOccurrenceOf ("fabrica-", false, false) + ".wav");
                f.deleteFile();
                juce::WavAudioFormat wav;
                if (auto stream = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
                    if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), fs, 2, 32, {}, 0))) { stream.release(); w->writeFromAudioSampleBuffer (s, 0, s.getNumSamples()); }
            }
        t << (falhas == 0 && feitos >= 8 ? "TUDO CERTO" : "FALHAS: " + juce::String (falhas) + ", presets: " + juce::String (feitos));
        pasta.getChildFile ("23-presets.txt").replaceWithText (t);
        return t;
    }
};
