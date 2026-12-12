// PowerLoop Launcher: confere as versões publicadas no GitHub, instala/atualiza e abre o PowerLoop.
// Cada versão fica na sua própria pasta (%LOCALAPPDATA%\PowerLoop\versoes\<versão>), então dá pra voltar
// pra uma anterior se a nova der problema antes de uma live.
#include <JuceHeader.h>
#include "LauncherData.h"

void barraEscura (void* nativeHandle);   // Source/Janela.cpp

namespace
{
    using Resource = juce::WebBrowserComponent::Resource;
    const juce::String repo = POWERLOOP_REPO;
    const juce::String cabecalhos = "User-Agent: PowerLoop-Launcher\r\nAccept: application/vnd.github+json";

    juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    juce::File pastaBase()     { return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("PowerLoop"); }
    juce::File pastaVersoes()  { auto f = pastaBase().getChildFile ("versoes"); f.createDirectory(); return f; }
    juce::File arquivoAtual()  { return pastaBase().getChildFile ("atual.txt"); }
    juce::File exeDa (const juce::String& tag) { return pastaVersoes().getChildFile (juce::File::createLegalFileName (tag)).getChildFile ("PowerLoop.exe"); }

    juce::File arquivoEscolha() { return pastaBase().getChildFile ("escolha.txt"); }

    // O launcher se instala numa pasta fixa e cria os atalhos "PowerLoop" (área de trabalho e menu Iniciar).
    // Assim ele sempre abre antes do app. Rodando da pasta do projeto (build), só faz isso com --instalar.
    juce::File launcherInstalado() { return pastaBase().getChildFile ("Launcher").getChildFile ("PowerLoop Launcher.exe"); }

    bool modoDev()
    {
        return juce::File::getSpecialLocation (juce::File::currentExecutableFile).isAChildOf (juce::File (POWERLOOP_FONTE));
    }

    void instalarLauncher (bool forcar)
    {
        if (modoDev() && ! forcar)
            return;

        auto eu = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        auto destino = launcherInstalado();
        auto versaoArq = destino.getSiblingFile ("versao.txt");

        if (eu != destino)
        {
            destino.getParentDirectory().createDirectory();
            const auto instalada = versaoArq.loadFileAsString().trim();
            // copia se não tem ou se este launcher é mais novo (ou igual, pra consertar um arquivo estragado)
            if (! destino.existsAsFile() || instalada.isEmpty()
                || juce::String (POWERLOOP_VERSAO).compareNatural (instalada) >= 0)
            {
                if (eu.copyFileTo (destino))
                    versaoArq.replaceWithText (POWERLOOP_VERSAO);
            }
        }

        if (! destino.existsAsFile())
            return;

        auto atalho = [&destino] (const juce::File& pasta)
        {
            if (pasta.isDirectory())
                destino.createShortcut ("PowerLoop", pasta.getChildFile ("PowerLoop.lnk"));
        };
        atalho (juce::File::getSpecialLocation (juce::File::userDesktopDirectory));
        auto menu = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Microsoft/Windows/Start Menu/Programs");
        atalho (menu);
    }

    juce::String versaoAtual()
    {
        auto tag = arquivoAtual().loadFileAsString().trim();
        return tag.isNotEmpty() && exeDa (tag).existsAsFile() ? tag : juce::String();
    }

    juce::StringArray versoesInstaladas()
    {
        juce::StringArray tags;
        for (auto& d : pastaVersoes().findChildFiles (juce::File::findDirectories, false))
            if (d.getChildFile ("PowerLoop.exe").existsAsFile())
                tags.add (d.getFileName());
        return tags;
    }

    std::optional<Resource> recurso (const juce::String& url)
    {
        auto path = url.upToFirstOccurrenceOf ("?", false, false).trimCharactersAtStart ("/");
        if (path.isEmpty())
            path = "index.html";

        auto doDisco = [] (const juce::File& f, const char* mime) -> std::optional<Resource>
        {
            juce::MemoryBlock mb;
            if (! f.loadFileAsData (mb))
                return std::nullopt;
            Resource r;
            r.data.resize (mb.getSize());
            std::memcpy (r.data.data(), mb.getData(), mb.getSize());
            r.mimeType = mime;
            return r;
        };

        if (path.startsWith ("fonts/"))   // mesma fonte do app (Adobe Fonts do Ric), se existir neste PC
        {
            auto livetype = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Adobe/CoreSync/plugins/livetype/r");
            auto id = path == "fonts/nh-bold" ? "39500" : path == "fonts/nh-reg" ? "39496" : "";
            return *id != 0 ? doDisco (livetype.getChildFile (id), "font/otf") : std::nullopt;
        }

        const char* nome = path == "index.html" ? "index_html" : path == "icone-256.png" ? "icone256_png" : nullptr;
        if (nome == nullptr)
            return std::nullopt;

        int size = 0;
        auto* data = LauncherData::getNamedResource (nome, size);
        if (data == nullptr)
            return std::nullopt;

        Resource r;
        r.data.resize ((size_t) size);
        std::memcpy (r.data.data(), data, (size_t) size);
        r.mimeType = path.endsWith (".png") ? "image/png" : "text/html";
        return r;
    }
}

//==============================================================================
class LauncherComponent : public juce::Component,
                          private juce::URL::DownloadTaskListener
{
public:
    LauncherComponent()
    {
        addAndMakeVisible (browser);
        browser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
        setSize (1040, 640);
    }

    ~LauncherComponent() override
    {
        download.reset();
        if (busca.joinable())
            busca.join();
    }

    void resized() override { browser.setBounds (getLocalBounds()); }

private:
    juce::WebBrowserComponent::Options opcoes()
    {
        using Opt = juce::WebBrowserComponent::Options;
        return Opt{}
            .withBackend (Opt::Backend::webview2)
            .withWinWebView2Options (Opt::WinWebView2{}
                                         .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PowerLoopLauncher"))
                                         .withBackgroundColour (juce::Colour (0xff0d0e10))
                                         .withStatusBarDisabled())
            .withNativeIntegrationEnabled()
            .withResourceProvider ([] (const juce::String& url) { return recurso (url); })
            .withEventListener ("comando", [this] (juce::var v) { comando (v); });
    }

    void emitir (const juce::String& evento, const juce::var& valor) { browser.emitEventIfBrowserIsVisible (evento, valor); }

    void enviarEstado()
    {
        auto* o = new juce::DynamicObject();
        juce::Array<juce::var> inst;
        for (auto& t : versoesInstaladas())
            inst.add (t);
        o->setProperty ("instaladas", inst);
        o->setProperty ("atual", versaoAtual());
        o->setProperty ("launcher", POWERLOOP_VERSAO);
        auto escolha = arquivoEscolha().loadFileAsString().trim();
        o->setProperty ("escolha", escolha.isNotEmpty() ? escolha : juce::String ("estavel"));
        o->setProperty ("repo", repo);
        o->setProperty ("pasta", pastaBase().getFullPathName());
        emitir ("estado", juce::var (o));
    }

    void comando (const juce::var& v)
    {
        const auto acao = v["acao"].toString();
        const auto valor = v["valor"];

        if (acao == "pronto")          { enviarEstado(); verificar(); }
        else if (acao == "verificar")  verificar();
        else if (acao == "instalar")   instalar (valor["tag"].toString(), valor["url"].toString());
        else if (acao == "cancelar")   { download.reset(); baixando = {}; emitir ("progresso", juce::var()); }
        else if (acao == "usar")
        {
            auto tag = valor.toString();
            if (exeDa (tag).existsAsFile())
                arquivoAtual().replaceWithText (tag);
            enviarEstado();
        }
        else if (acao == "escolha")    arquivoEscolha().replaceWithText (valor.toString());
        else if (acao == "abrir")
        {
            auto tag = valor.toString().isNotEmpty() ? valor.toString() : versaoAtual();
            auto exe = exeDa (tag);
            if (exe.existsAsFile() && exe.startAsProcess ("--launcher"))
            {
                arquivoAtual().replaceWithText (tag);
                // o launcher fecha quando o PowerLoop abre
                juce::Timer::callAfterDelay (900, [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); });
            }
            else
                emitir ("erro", T ("Não deu pra abrir o PowerLoop ") + tag + ".");
        }
        else if (acao == "github")     juce::URL ("https://github.com/" + repo + "/releases").launchInDefaultBrowser();
        else if (acao == "pasta")      pastaBase().revealToUser();
    }

    // ----- lista de versões (GitHub) -----
    void verificar()
    {
        if (buscando.exchange (true))
            return;
        if (busca.joinable())
            busca.join();

        juce::Component::SafePointer<LauncherComponent> eu (this);
        busca = std::thread ([eu]
        {
            int status = 0;
            juce::String texto;
            auto opcoesRede = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                  .withExtraHeaders (cabecalhos)
                                  .withConnectionTimeoutMs (12000)
                                  .withNumRedirectsToFollow (5)
                                  .withStatusCode (&status);

            if (auto in = juce::URL ("https://api.github.com/repos/" + repo + "/releases?per_page=30").createInputStream (opcoesRede))
                texto = in->readEntireStreamAsString();

            juce::MessageManager::callAsync ([eu, status, texto]
            {
                if (eu == nullptr)
                    return;
                eu->buscando = false;
                eu->receberLista (status, texto);
            });
        });
    }

    void receberLista (int status, const juce::String& texto)
    {
        auto* o = new juce::DynamicObject();
        juce::Array<juce::var> lista;
        auto json = juce::JSON::parse (texto);

        if (status == 200 && json.isArray())
        {
            for (auto& r : *json.getArray())
            {
                if ((bool) r["draft"])
                    continue;

                juce::String url;
                juce::int64 tamanho = 0;
                if (auto* assets = r["assets"].getArray())
                    for (auto& a : *assets)
                    {
                        auto nome = a["name"].toString();
                        if (nome.endsWithIgnoreCase (".zip") && nome.containsIgnoreCase ("PowerLoop") && ! nome.containsIgnoreCase ("Launcher"))
                        {
                            url = a["browser_download_url"].toString();
                            tamanho = (juce::int64) a["size"];
                            break;
                        }
                    }

                auto* item = new juce::DynamicObject();
                item->setProperty ("tag", r["tag_name"]);
                item->setProperty ("nome", r["name"]);
                item->setProperty ("notas", r["body"]);
                item->setProperty ("data", r["published_at"]);
                item->setProperty ("teste", r["prerelease"]);
                item->setProperty ("url", url);
                item->setProperty ("tamanho", tamanho);
                lista.add (juce::var (item));
            }
        }
        else
        {
            o->setProperty ("erro", status == 0 ? T ("Sem internet ou o GitHub não respondeu.")
                                  : status == 404 ? T ("Não achei o projeto no GitHub.")
                                  : status == 403 ? "O GitHub pediu pra esperar um pouco (muitas consultas). Tente daqui a alguns minutos."
                                  : "O GitHub respondeu com erro " + juce::String (status) + ".");
        }

        o->setProperty ("lista", lista);
        emitir ("versoes", juce::var (o));
        enviarEstado();
    }

    // ----- baixar e instalar -----
    void instalar (const juce::String& tag, const juce::String& url)
    {
        if (download != nullptr || tag.isEmpty() || ! url.startsWith ("https://"))
            return;

        baixando = tag;
        zip = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PowerLoop-" + juce::File::createLegalFileName (tag) + ".zip");
        zip.deleteFile();
        download = juce::URL (url).downloadToFile (zip, juce::URL::DownloadTaskOptions{}
                                                            .withExtraHeaders ("User-Agent: PowerLoop-Launcher")
                                                            .withListener (this));
        if (download == nullptr)
        {
            baixando = {};
            emitir ("erro", T ("Não deu pra começar o download."));
        }
    }

    void progress (juce::URL::DownloadTask*, juce::int64 feito, juce::int64 total) override
    {
        juce::Component::SafePointer<LauncherComponent> eu (this);
        auto tag = baixando;
        juce::MessageManager::callAsync ([eu, tag, feito, total]
        {
            if (eu == nullptr)
                return;
            auto* o = new juce::DynamicObject();
            o->setProperty ("tag", tag);
            o->setProperty ("feito", feito);
            o->setProperty ("total", total);
            eu->emitir ("progresso", juce::var (o));
        });
    }

    void finished (juce::URL::DownloadTask* task, bool ok) override
    {
        ok = ok && ! task->hadError() && task->statusCode() < 400;
        juce::Component::SafePointer<LauncherComponent> eu (this);
        juce::MessageManager::callAsync ([eu, ok] { if (eu != nullptr) eu->terminarInstalacao (ok); });
    }

    void terminarInstalacao (bool ok)
    {
        auto tag = baixando;
        baixando = {};
        download.reset();
        emitir ("progresso", juce::var());

        if (! ok || ! zip.existsAsFile())
        {
            emitir ("erro", T ("O download não terminou. Confira a internet e tente de novo."));
            return;
        }

        auto destino = pastaVersoes().getChildFile (juce::File::createLegalFileName (tag));
        auto temp = pastaVersoes().getChildFile (destino.getFileName() + ".instalando");
        temp.deleteRecursively();
        temp.createDirectory();

        juce::ZipFile arquivo (zip);
        auto resultado = arquivo.uncompressTo (temp, true);
        zip.deleteFile();

        // o .exe pode estar numa subpasta do .zip
        auto achados = temp.findChildFiles (juce::File::findFiles, true, "PowerLoop.exe");
        if (resultado.failed() || achados.isEmpty())
        {
            temp.deleteRecursively();
            emitir ("erro", T ("O arquivo baixado não tem o PowerLoop dentro."));
            return;
        }

        auto pastaExe = achados[0].getParentDirectory();
        destino.deleteRecursively();
        if (! pastaExe.moveFileTo (destino))
            pastaExe.copyDirectoryTo (destino);
        temp.deleteRecursively();

        arquivoAtual().replaceWithText (tag);
        emitir ("instalado", tag);
        enviarEstado();
    }

    juce::WebBrowserComponent browser { opcoes() };
    std::unique_ptr<juce::URL::DownloadTask> download;
    juce::String baixando;
    juce::File zip;
    std::thread busca;
    std::atomic<bool> buscando { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LauncherComponent)
};

//==============================================================================
class LauncherApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return POWERLOOP_VERSAO; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String& args) override
    {
        instalarLauncher (args.contains ("--instalar"));
        janela.reset (new Janela (getApplicationName()));
    }

    void anotherInstanceStarted (const juce::String&) override
    {
        if (janela != nullptr)
            janela->toFront (true);
    }
    void shutdown() override                       { janela = nullptr; }
    void systemRequestedQuit() override            { quit(); }

private:
    class Janela : public juce::DocumentWindow
    {
    public:
        explicit Janela (const juce::String& nome)
            : DocumentWindow (nome, juce::Colour (0xff0d0e10), DocumentWindow::closeButton | DocumentWindow::minimiseButton)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new LauncherComponent(), true);
            setResizable (false, false);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
            barraEscura (getWindowHandle());
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<Janela> janela;
};

START_JUCE_APPLICATION (LauncherApplication)
