#pragma once

#include <JuceHeader.h>

// Onde o PowerLoop guarda o que é da pessoa, e as cópias de segurança.
//   <app>\dados\*.json                 som atual, pré-definições, atalhos e ajustes
//   <app>\dados\copias\<versão>\       como estavam na primeira vez que cada versão abriu (as 5 últimas)
//   <loops>\<nome>\                    os loops salvos
struct Dados
{
    juce::File app, loops;

    static Dados daPessoa()
    {
        using F = juce::File;
        return { F::getSpecialLocation (F::userApplicationDataDirectory).getChildFile ("PowerLoop"),
                 F::getSpecialLocation (F::userDocumentsDirectory).getChildFile ("PowerLoop").getChildFile ("Loops") };
    }

    // tudo em uma pasta só, para os testes (--dados <pasta>)
    static Dados em (const juce::File& pasta) { return { pasta, pasta.getChildFile ("Loops") }; }

    juce::File pasta() const { return app.getChildFile ("dados"); }
    juce::File copias() const { return pasta().getChildFile ("copias"); }

    // as pastas dos loops salvos, sem as sobras de uma gravação interrompida
    juce::Array<juce::File> loopsSalvos() const
    {
        auto r = loops.findChildFiles (juce::File::findDirectories, false);
        r.removeIf ([] (const juce::File& p)
        {
            const auto n = p.getFileName();
            return ! p.getChildFile ("projeto.json").existsAsFile() || n.endsWith (".guardando") || n.endsWith (".salvando") || n.contains (".antigo");
        });
        return r;
    }

    void salvar (const juce::String& chave, const juce::String& texto) const
    {
        pasta().createDirectory();
        pasta().getChildFile (chave + ".json").replaceWithText (texto);
    }

    // o que a tela recebe ao abrir: { chave: texto do arquivo }. Arquivo estragado: usa a cópia mais nova que abre
    juce::var ler() const
    {
        auto* o = new juce::DynamicObject();
        for (auto& f : pasta().findChildFiles (juce::File::findFiles, false, "*.json"))
        {
            auto texto = f.loadFileAsString();
            if (! valido (texto))
                for (auto& c : copiasDaMaisNova())
                    if (const auto t = c.getChildFile (f.getFileName()).loadFileAsString(); valido (t)) { texto = t; break; }
            o->setProperty (f.getFileNameWithoutExtension(), texto);
        }
        return juce::var (o);
    }

    // uma cópia por versão, feita antes de a versão nova mexer em qualquer arquivo
    void copiar (const juce::String& versao) const
    {
        const auto destino = copias().getChildFile (versao);
        const auto arquivos = pasta().findChildFiles (juce::File::findFiles, false, "*.json");
        if (destino.exists() || arquivos.isEmpty() || ! destino.createDirectory()) return;
        for (auto& f : arquivos) f.copyFileTo (destino.getChildFile (f.getFileName()));
        const auto todas = copiasDaMaisNova();
        for (int i = 5; i < todas.size(); ++i) todas[i].deleteRecursively();
    }

    static bool valido (const juce::String& texto)
    {
        juce::var v;
        return juce::JSON::parse (texto, v).wasOk() && (v.isObject() || v.isArray());
    }

private:
    juce::Array<juce::File> copiasDaMaisNova() const
    {
        auto r = copias().findChildFiles (juce::File::findDirectories, false);
        std::sort (r.begin(), r.end(), [] (const juce::File& a, const juce::File& b) { return a.getCreationTime() > b.getCreationTime(); });
        return r;
    }
};
