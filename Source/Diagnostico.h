#pragma once

#include "Dados.h"

// Diagnóstico: um texto com a versão, o computador, o som e o registro de erros, que a pessoa salva e envia ao suporte se quiser.
// Nada é enviado sozinho, e a pasta pessoal (com o nome de usuário do Windows) não aparece.
struct Diagnostico
{
    static juce::String texto (const Dados& d, const juce::String& versao, const juce::var& aparelhos, const juce::var& situacao)
    {
        auto u = [] (const char* s) { return juce::String::fromUTF8 (s); };
        juce::String t;
        t << "PowerLoop " << versao << "\n" << juce::Time::getCurrentTime().formatted ("%d/%m/%Y %H:%M") << "\n\n";
        t << "Sistema: " << juce::SystemStats::getOperatingSystemName() << (juce::SystemStats::isOperatingSystem64Bit() ? ", 64 bits" : ", 32 bits") << "\n";
        t << "Processador: " << juce::SystemStats::getCpuModel().trim() << ", " << juce::SystemStats::getNumCpus() << u (" núcleos lógicos") << "\n";
        t << u ("Memória: ") << juce::SystemStats::getMemorySizeInMegabytes() << " MB\n";
        t << u ("Espaço livre: ") << juce::File::descriptionOfSizeInBytes (d.app.getBytesFreeOnVolume()) << "\n\n";

        t << u ("Áudio") << "\n";
        for (auto& [nome, campo] : std::initializer_list<std::pair<const char*, const char*>> { { "Driver", "tipo" }, { "Entrada", "entrada" }, { "Saída", "saida" }, { "Taxa", "taxa" }, { "Buffer", "buffer" }, { "Latência (ms)", "atrasoMs" }, { "Uso da CPU", "cpu" }, { "Falhas", "falhas" } })
            t << "  " << u (nome) << ": " << situacao[campo].toString() << "\n";
        for (auto& [nome, campo] : std::initializer_list<std::pair<const char*, const char*>> { { "Microfone", "vozAberta" }, { "Transmissão", "chamadaAberta" } })
            t << "  " << u (nome) << ": " << aparelhos[campo].toString() << "\n";
        for (auto& [nome, campo] : std::initializer_list<std::pair<const char*, const char*>> { { "Entradas", "entradas" }, { "Saídas", "saidas" } })
            for (int i = 0; i < aparelhos[campo].size(); ++i) t << (i == 0 ? "  " + u (nome) + ": " : juce::String ("            ")) << aparelhos[campo][i].toString() << "\n";

        t << "\nDados\n";
        for (auto& f : d.pasta().findChildFiles (juce::File::findFiles, false, "*.json"))
            t << "  " << f.getFileName() << ": " << juce::File::descriptionOfSizeInBytes (f.getSize()) << (Dados::valido (f.loadFileAsString()) ? "" : ", danificado") << "\n";
        t << "  Loops: " << d.loopsSalvos().size() << "\n";

        for (auto* nome : { "registro-anterior.txt", "registro.txt" })
            if (const auto r = d.app.getChildFile (nome); r.existsAsFile()) t << "\n" << nome << "\n" << r.loadFileAsString().trim() << "\n";
        return t.replace (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName(), "%USERPROFILE%", true);
    }
};
