#pragma once

#include "../Backup.h"
#include "../Diagnostico.h"

// Teste interno do backup: exportar, conferir e restaurar em pastas de teste, com arquivos estragados e nomes maliciosos.
struct TesteBackup
{
    static juce::String rodar (const juce::File& pasta)
    {
        pasta.deleteRecursively();
        TesteBackup t;
        t.idaEVolta (pasta);
        t.recusas (pasta);
        t.diagnostico (pasta);
        return t.txt + (t.falhas == 0 ? "TUDO CERTO" : "FALHAS") + "\n";
    }

private:
    juce::String txt;
    int falhas = 0;
    void confere (const char* nome, bool ok, const juce::String& obs = {}) { txt << (ok ? "ok     " : "FALHOU ") << juce::String::fromUTF8 (nome) << (ok || obs.isEmpty() ? "" : "  [" + obs + "]") << "\n"; if (! ok) ++falhas; }

    static juce::String texto (const juce::File& f) { return f.loadFileAsString(); }
    static void umLoop (const Dados& d, const juce::String& nome, const juce::String& projeto, int bytes)
    {
        const auto p = d.loops.getChildFile (nome);
        p.createDirectory();
        p.getChildFile ("projeto.json").replaceWithText (projeto);
        juce::MemoryBlock som ((size_t) bytes);
        for (int i = 0; i < bytes; ++i) som[i] = (char) ((i * 31 + bytes) % 251);
        p.getChildFile ("faixa-1.wav").replaceWithData (som.getData(), som.getSize());
    }
    static juce::StringArray nomes (const Dados& d)
    {
        juce::StringArray r;
        for (auto& p : d.loops.findChildFiles (juce::File::findDirectories, false)) r.add (p.getFileName());
        r.sort (false);
        return r;
    }

    void idaEVolta (const juce::File& pasta)
    {
        const auto acento = juce::String::fromUTF8 ("Última sessão");
        const auto a = Dados::em (pasta.getChildFile ("a")), b = Dados::em (pasta.getChildFile ("b"));
        a.salvar ("atual", "{\"bpm\":133}");
        a.salvar ("predefinicoes", "[{\"nome\":\"Solo\"},{\"nome\":\"Base\"}]");
        umLoop (a, acento, "{\"id\":\"um\",\"salvo\":1}", 300000);
        umLoop (a, "Riff", "{\"id\":\"dois\",\"salvo\":2}", 5000);
        umLoop (a, "Riff.guardando", "{}", 10);                                   // sobra de uma gravação interrompida: não vai
        a.loops.getChildFile ("Riff").getChildFile ("anotacao.txt").replaceWithText ("x");
        const auto arq = pasta.getChildFile ("Tudo.powerbackup");

        confere ("exporta", Backup::exportar (a, arq, "9.9.9").isEmpty() && arq.getSize() > 1000);
        const auto f = Backup::conferir (arq);
        confere ("a ficha do arquivo", f.erro.isEmpty() && f.presets == 2 && f.loops == 2 && juce::Time::currentTimeMillis() - f.criado < 60000, juce::String (f.presets) + " " + juce::String (f.loops) + " " + f.erro);

        // em outro computador, com coisas próprias: um loop igual, um diferente com o mesmo nome e atalhos que o backup não tem
        b.salvar ("atual", "{\"bpm\":80}");
        b.salvar ("atalhos", "{\"tap\":\"KeyX\"}");
        umLoop (b, "Riff", "{\"id\":\"outro\",\"salvo\":5}", 700);
        umLoop (b, "Meu", "{\"id\":\"meu\"}", 70);
        const auto solta = pasta.getChildFile ("b/restaurando");
        double andou = 0;
        confere ("abre o arquivo sem mexer em nada", Backup::extrair (arq, solta, &andou).isEmpty() && andou == 1.0 && texto (b.pasta().getChildFile ("atual.json")) == "{\"bpm\":80}" && nomes (b).size() == 2, juce::String (andou));
        confere ("restaura", Backup::aplicar (b, solta).isEmpty() && ! solta.exists());
        confere ("som, presets e atalhos passam a ser os do backup", b.ler()["atual"].toString() == "{\"bpm\":133}" && b.ler()["predefinicoes"].toString().contains ("Solo") && ! b.ler()["atalhos"].isString());
        confere ("loops: os atuais ficam, os do backup entram", nomes (b).joinIntoString ("|") == "Meu|Riff|Riff 2|" + acento, nomes (b).joinIntoString ("|"));
        const auto riff = juce::JSON::parse (b.loops.getChildFile ("Riff 2/projeto.json"));
        confere ("o loop repetido entra com identificação própria", texto (b.loops.getChildFile ("Riff/projeto.json")).contains ("outro") && riff["id"].toString().length() == 36 && (int) riff["salvo"] == 2);
        confere ("o som chega igual", b.loops.getChildFile (acento).getChildFile ("faixa-1.wav").hasIdenticalContentTo (a.loops.getChildFile (acento).getChildFile ("faixa-1.wav")) && ! b.loops.getChildFile ("Riff 2/anotacao.txt").exists());
        const auto copias = b.copias().findChildFiles (juce::File::findDirectories, false);
        confere ("o que havia antes fica em uma cópia", copias.size() == 1 && texto (copias[0].getChildFile ("atual.json")) == "{\"bpm\":80}" && copias[0].getChildFile ("atalhos.json").existsAsFile());

        const auto antes = nomes (b).size();
        confere ("restaurar de novo não repete os loops", Backup::extrair (arq, solta).isEmpty() && Backup::aplicar (b, solta).isEmpty() && nomes (b).size() == antes, juce::String (nomes (b).size()));
    }

    static void zip (const juce::File& f, std::initializer_list<std::pair<const char*, const char*>> itens)
    {
        juce::ZipFile::Builder z;
        for (auto& [nome, conteudo] : itens) z.addEntry (new juce::MemoryInputStream (conteudo, std::strlen (conteudo), true), 9, nome, juce::Time::getCurrentTime());
        f.deleteFile();
        juce::FileOutputStream s (f);
        z.writeToStream (s, nullptr);
    }

    void recusas (const juce::File& pasta)
    {
        const auto d = Dados::em (pasta.getChildFile ("c"));
        const auto arq = pasta.getChildFile ("ruim.powerbackup"), solta = pasta.getChildFile ("c/restaurando");
        d.salvar ("atual", "{\"bpm\":80}");
        auto intacto = [&] { return ! solta.exists() && texto (d.pasta().getChildFile ("atual.json")) == "{\"bpm\":80}" && nomes (d).isEmpty(); };
        const char* capa = "{\"powerloop\":\"backup\",\"versao\":1}";

        arq.replaceWithText ("isto nao e um backup");
        confere ("arquivo qualquer", Backup::conferir (arq).erro == "backup-invalido" && Backup::extrair (arq, solta) == "backup-invalido" && intacto());
        zip (arq, { { "dados/atual.json", "{}" } });
        confere ("zip sem a ficha", Backup::conferir (arq).erro == "backup-invalido");
        zip (arq, { { "powerloop.json", "{\"powerloop\":\"backup\",\"versao\":2}" } });
        confere ("de uma versão mais nova", Backup::conferir (arq).erro == "backup-versao-nova");
        zip (arq, { { "powerloop.json", capa }, { "dados/atual.json", "{\"bpm\":" } });
        confere ("dados estragados: nada muda", Backup::extrair (arq, solta) == "backup-invalido" && intacto());

        // cortado no meio, como em uma cópia interrompida
        juce::MemoryBlock inteiro;
        pasta.getChildFile ("Tudo.powerbackup").loadFileAsData (inteiro);
        arq.replaceWithData (inteiro.getData(), inteiro.getSize() / 2);
        confere ("arquivo cortado: nada muda", Backup::extrair (arq, solta) == "backup-invalido" && intacto());

        // nomes que tentam sair da pasta ou trazer outro tipo de arquivo
        zip (arq, { { "powerloop.json", capa }, { "../fora.json", "{}" }, { "dados/../../fora.json", "{}" }, { "dados/sub/x.json", "{}" }, { "dados/..\\..\\fora.json", "{}" }, { "dados/programa.exe", "x" },
                    { "loops/../projeto.json", "{}" }, { "loops/../../fora/projeto.json", "{}" }, { "loops/a/b/projeto.json", "{}" }, { "loops/C:/projeto.json", "{}" }, { "loops/Bom/abrir.bat", "x" }, { "loops/Bom/projeto.json", "{\"id\":\"b\"}" } });
        confere ("só entra o que é do PowerLoop", Backup::extrair (arq, solta).isEmpty() && solta.findChildFiles (juce::File::findFiles, true).size() == 1 && solta.getChildFile ("loops/Bom/projeto.json").existsAsFile()
                     && pasta.findChildFiles (juce::File::findFiles, true, "fora*").isEmpty() && pasta.getParentDirectory().findChildFiles (juce::File::findFiles, false, "fora*").isEmpty(), juce::String (solta.findChildFiles (juce::File::findFiles, true).size()));
        solta.deleteRecursively();
    }

    void diagnostico (const juce::File& pasta)
    {
        const auto d = Dados::em (pasta.getChildFile ("a"));
        const auto casa = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
        d.app.getChildFile ("registro.txt").replaceWithText ("01/01/2027 10:00:00  Som ligado: teste\n01/01/2027 10:00:01  erro em " + casa + "\\Music\\x.wav\n");
        auto* s = new juce::DynamicObject(); s->setProperty ("tipo", "Windows Audio"); s->setProperty ("buffer", 480); s->setProperty ("falhas", 3);
        const auto t = Diagnostico::texto (d, "9.9.9", juce::JSON::parse ("{\"entradas\":[\"Entrada (Placa)\"],\"saidas\":[\"Fones (Placa)\"]}"), juce::var (s));
        confere ("diagnóstico: versão, sistema, som e registro", t.startsWith ("PowerLoop 9.9.9") && t.contains ("Windows") && t.contains ("480") && t.contains ("Entrada (Placa)") && t.contains ("Som ligado: teste") && t.contains ("Loops: 2"));
        confere ("diagnóstico sem o nome da pasta da pessoa", ! t.containsIgnoreCase (casa) && t.contains ("%USERPROFILE%\\Music\\x.wav"));
    }
};
