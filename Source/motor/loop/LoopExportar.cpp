#include "Loop.h"

// Exportar: uma volta do loop em WAV de 24 bits, com o corte, as emendas e os volumes que se ouvem.

bool Groove::exporta (const juce::File& arquivo) const
{
    Parte p { arquivo, {} };
    for (auto& t : tracks)
        if (! t->hidden && ! t->muted && ! t->camadas.empty()) p.faixas.push_back (t.get());
    return exportaPartes ({ p });
}

int Groove::exportaFaixas (const juce::File& pasta, const juce::var& faixas) const
{
    std::vector<Parte> partes;
    for (int i = 0; i < faixas.size(); ++i)
        for (auto& t : tracks)
            if (t->id == (int) faixas[i]["id"] && ! t->hidden && ! t->camadas.empty())
                partes.push_back ({ pasta.getChildFile (juce::File::createLegalFileName (juce::String (i + 1) + " - " + faixas[i]["nome"].toString().trim()).substring (0, 80) + ".wav"), { t.get() } });

    const bool existia = pasta.exists();
    if (partes.empty() || ! pasta.createDirectory()) return 0;
    if (exportaPartes (partes)) return (int) partes.size();
    if (! existia) pasta.deleteRecursively();
    return 0;
}

// Chamado pela thread da tela, que é a única que troca as camadas quando nada está gravando: lê sem segurar a trava.
bool Groove::exportaPartes (const std::vector<Parte>& partes) const
{
    if (ocupado() || laco.len <= 0) return false;

    constexpr int pedaco = 8192;
    juce::AudioBuffer<float> buf (2, pedaco);
    auto soma = [this, &buf] (const Parte& p, int de)
    {
        const int n = juce::jmin (pedaco, laco.len - de);
        buf.clear();
        for (int i = 0; i < n; ++i)
        {
            const Onde o = onde (laco, de + i);
            float l = 0, r = 0;
            for (auto* t : p.faixas)
            {
                float sl = 0, sr = 0;
                for (auto& c : t->camadas)
                {
                    float cl, cr;
                    ler (*c, laco, o, de + i, cl, cr);
                    sl += cl; sr += cr;
                }
                const float g = t->volume.load();
                l += sl * g; r += sr * g;
            }
            buf.setSample (0, i, l);
            buf.setSample (1, i, r);
        }
        return n;
    };

    // Acima do nível máximo do arquivo, abaixa tudo por igual (as faixas separadas também: juntas, dão a mesma mistura)
    constexpr float maximo = 0.99f;
    float pico = 0;
    for (auto& p : partes)
        for (int de = 0; de < laco.len; de += pedaco) { const int n = soma (p, de); pico = juce::jmax (pico, buf.getMagnitude (0, n)); }
    const float ganho = pico > maximo ? maximo / pico : 1.0f;

    // cada arquivo é escrito à parte e só entra no lugar quando todos estão prontos
    std::vector<std::unique_ptr<juce::TemporaryFile>> prontos;
    for (auto& p : partes)
    {
        prontos.push_back (std::make_unique<juce::TemporaryFile> (p.arquivo));
        std::unique_ptr<juce::OutputStream> saida = prontos.back()->getFile().createOutputStream();
        if (saida == nullptr) return false;
        juce::WavAudioFormat wav;
        auto w = wav.createWriterFor (saida, juce::AudioFormatWriterOptions{}.withSampleRate (fs).withNumChannels (2).withBitsPerSample (24));
        if (w == nullptr) return false;
        for (int de = 0; de < laco.len; de += pedaco)
        {
            const int n = soma (p, de);
            buf.applyGain (0, n, ganho);
            if (! w->writeFromAudioSampleBuffer (buf, 0, n)) return false;
        }
    }
    for (auto& t : prontos) if (! t->overwriteTargetFileWithTemporary()) return false;
    return true;
}
