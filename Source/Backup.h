#pragma once

#include "Dados.h"

// Backup: o que é da pessoa em um arquivo só (.powerbackup, um ZIP), para guardar ou levar a outro computador.
//   powerloop.json        { powerloop: "backup", versao, programa, criado, presets, loops }
//   dados/<chave>.json    som atual, presets, atalhos e ajustes
//   loops/<nome>/         projeto.json e as faixas em WAV
// Os aparelhos de som ficam de fora: são de cada computador. As funções devolvem "" ou o código do aviso.
struct Backup
{
    static constexpr int versao = 1;
    static constexpr juce::int64 maximo = 4000000000LL;           // o ZIP da JUCE vai até 4 GB

    struct Ficha { juce::String erro; juce::int64 criado = 0; int presets = 0, loops = 0; };

    // andou: de 0 a 1, para a tela mostrar o andamento
    static juce::String exportar (const Dados& d, const juce::File& destino, const juce::String& programa, double* andou = nullptr)
    {
        juce::ZipFile::Builder zip;
        juce::int64 total = 0;
        int loops = 0;
        auto por = [&] (const juce::File& f, const juce::String& pasta, int compressao) { total += f.getSize(); zip.addFile (f, compressao, pasta + f.getFileName()); };

        for (auto& f : d.pasta().findChildFiles (juce::File::findFiles, false, "*.json")) por (f, "dados/", 9);
        for (auto& p : d.loopsSalvos())
        {
            const auto nome = p.getFileName();
            ++loops;
            por (p.getChildFile ("projeto.json"), "loops/" + nome + "/", 9);
            for (auto& f : p.findChildFiles (juce::File::findFiles, false, "*.wav")) por (f, "loops/" + nome + "/", 1);
        }
        if (total > maximo) return "backup-muito-grande";

        auto* capa = new juce::DynamicObject();
        capa->setProperty ("powerloop", "backup");
        capa->setProperty ("versao", versao);
        capa->setProperty ("programa", programa);
        capa->setProperty ("criado", juce::Time::currentTimeMillis());
        capa->setProperty ("presets", juce::JSON::parse (d.ler()["predefinicoes"].toString()).size());
        capa->setProperty ("loops", loops);
        const auto texto = juce::JSON::toString (juce::var (capa));
        zip.addEntry (new juce::MemoryInputStream (texto.toRawUTF8(), texto.getNumBytesAsUTF8(), true), 9, "powerloop.json", juce::Time::getCurrentTime());

        // em um arquivo ao lado: o backup anterior com o mesmo nome só é trocado quando o novo estiver inteiro
        const juce::TemporaryFile tmp (destino);
        {
            juce::FileOutputStream s (tmp.getFile());
            if (! s.openedOk() || ! zip.writeToStream (s, andou)) return "backup-nao-exportou";
            s.flush();
            if (s.getStatus().failed()) return "backup-nao-exportou";
        }
        return tmp.overwriteTargetFileWithTemporary() ? "" : "backup-nao-exportou";
    }

    static Ficha conferir (const juce::File& arquivo)
    {
        juce::ZipFile zip (arquivo);
        juce::var capa;
        if (const auto* e = zip.getEntry ("powerloop.json"); e != nullptr && e->uncompressedSize < 100000)
            if (const std::unique_ptr<juce::InputStream> s { zip.createStreamForEntry (*e) }) capa = juce::JSON::parse (s->readEntireStreamAsString());

        Ficha f;
        if (capa["powerloop"].toString() != "backup") f.erro = "backup-invalido";
        else if ((int) capa["versao"] > versao)       f.erro = "backup-versao-nova";
        f.criado = (juce::int64) capa["criado"]; f.presets = (int) capa["presets"]; f.loops = (int) capa["loops"];
        return f;
    }

    // abre o arquivo em uma pasta à parte. Se algo estiver errado, a pasta é apagada e nada do que a pessoa tem é tocado
    static juce::String extrair (const juce::File& arquivo, const juce::File& para, double* andou = nullptr)
    {
        if (const auto f = conferir (arquivo); f.erro.isNotEmpty()) return f.erro;
        para.deleteRecursively();
        juce::ZipFile zip (arquivo);
        std::vector<std::pair<int, juce::File>> itens;
        juce::int64 total = 0, feito = 0;
        for (int i = 0; i < zip.getNumEntries(); ++i)
            if (const auto f = lugar (zip.getEntry (i)->filename, para); f != juce::File())
            {
                itens.push_back ({ i, f });
                total += zip.getEntry (i)->uncompressedSize;
            }
        if (total + 50000000 > para.getParentDirectory().getBytesFreeOnVolume()) return "backup-sem-espaco";

        auto desistir = [&para] (const char* codigo) { para.deleteRecursively(); return juce::String (codigo); };
        for (auto& [i, f] : itens)
        {
            const auto tamanho = zip.getEntry (i)->uncompressedSize;
            const std::unique_ptr<juce::InputStream> de { zip.createStreamForEntry (i) };
            if (! f.getParentDirectory().createDirectory()) return desistir ("backup-nao-restaurou");
            {
                juce::FileOutputStream s (f);
                if (de == nullptr || ! s.openedOk()) return desistir ("backup-nao-restaurou");
                if (s.writeFromInputStream (*de, tamanho) != tamanho) return desistir ("backup-invalido");
                s.flush();
                if (s.getStatus().failed()) return desistir ("backup-nao-restaurou");
            }
            if (f.hasFileExtension ("json") && ! Dados::valido (f.loadFileAsString())) return desistir ("backup-invalido");
            feito += tamanho;
            if (andou != nullptr) *andou = total > 0 ? (double) feito / (double) total : 1.0;
        }
        return {};
    }

    // o que foi aberto entra no lugar: os dados são trocados (os de antes ficam em uma cópia) e os loops são somados aos que existem
    static juce::String aplicar (const Dados& d, const juce::File& de)
    {
        juce::StringArray tem;
        for (auto& p : d.loopsSalvos()) tem.add (semId (p.getChildFile ("projeto.json").loadFileAsString()));

        d.loops.createDirectory();
        for (auto& p : de.getChildFile ("loops").findChildFiles (juce::File::findDirectories, false))
        {
            const auto projeto = p.getChildFile ("projeto.json");
            const auto texto = projeto.loadFileAsString();
            if (texto.isEmpty() || tem.contains (semId (texto))) continue;       // o mesmo loop já está aqui
            const auto nome = p.getFileName();
            auto livre = nome;
            for (int n = 2; d.loops.getChildFile (livre).exists(); ++n) livre = nome + " " + juce::String (n);
            if (livre != nome)                                            // outro loop com o mesmo nome: entra com número e identificação próprios
                if (auto v = juce::JSON::parse (texto); auto* o = v.getDynamicObject())
                {
                    o->setProperty ("id", juce::Uuid().toDashedString());
                    projeto.replaceWithText (juce::JSON::toString (v));
                }
            if (! p.moveFileTo (d.loops.getChildFile (livre))) { de.deleteRecursively(); return "backup-nao-restaurou"; }
        }

        const auto novos = de.getChildFile ("dados").findChildFiles (juce::File::findFiles, false, "*.json");
        if (! novos.isEmpty())
        {
            d.copiar ("antes-do-backup-" + juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S"));
            for (auto& f : d.pasta().findChildFiles (juce::File::findFiles, false, "*.json"))
                if (! de.getChildFile ("dados").getChildFile (f.getFileName()).exists()) f.deleteFile();
            for (auto& f : novos) d.salvar (f.getFileNameWithoutExtension(), f.loadFileAsString());
        }
        de.deleteRecursively();
        return {};
    }

private:
    static juce::String semId (const juce::String& projeto)
    {
        auto v = juce::JSON::parse (projeto);
        if (auto* o = v.getDynamicObject()) o->removeProperty ("id");
        return juce::JSON::toString (v);
    }

    // onde fica cada item do arquivo; nenhum lugar para o que não é do PowerLoop ou tenta sair da pasta
    static juce::File lugar (const juce::String& caminho, const juce::File& pasta)
    {
        const auto partes = juce::StringArray::fromTokens (caminho, "/", "");
        auto bom = [] (const juce::String& n) { return n.isNotEmpty() && n == juce::File::createLegalFileName (n) && n.trimCharactersAtStart (". ").isNotEmpty() && ! n.endsWithChar ('.') && ! n.endsWithChar (' '); };
        for (auto& p : partes) if (! bom (p)) return {};
        const bool dado = partes.size() == 2 && partes[0] == "dados" && partes[1].endsWith (".json"),
                   loop = partes.size() == 3 && partes[0] == "loops" && (partes[2] == "projeto.json" || partes[2].endsWith (".wav"));
        return dado || loop ? pasta.getChildFile (partes.joinIntoString ("/")) : juce::File();
    }
};
