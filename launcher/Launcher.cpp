// PowerLoop Launcher: confere as versões publicadas no GitHub, instala/atualiza e abre o PowerLoop.
//
// Regras (desde a 0.2.2):
// - o launcher tem versão própria (POWERLOOP_LAUNCHER_VERSAO) e Release própria no GitHub (tag launcher-vX.Y.Z);
//   ele se atualiza sozinho por ela, seja qual for o canal do app. "Geração" é a versão em número (1.2.3 = 10203);
// - na primeira abertura num PC, ele instala a versão mais nova, sem opção de pular;
// - duas escolhas: Estável (só as versões que fecham um número) e Acompanhar tudo (cada parte);
// - no PC fica só a versão em uso: as outras são apagadas;
// - atualizar o app é escolha da pessoa; só quando uma mudança técnica exige, a gente define uma versão mínima
//   (publicar.py --minima), com prazo avisado antes. Quem fica abaixo dela depois do prazo precisa atualizar.
//
// Teste sem mexer na instalação de verdade:
//   "PowerLoop Launcher.exe" --pasta "<pasta vazia>" --api http://127.0.0.1:<porta>/releases.json --fora-da-tela
// O que acontece fica anotado em <pasta>\launcher.log (o mesmo arquivo existe na instalação de verdade).
#include <JuceHeader.h>
#include "LauncherData.h"

void barraEscura (void* nativeHandle);                              // Source/Janela.cpp
bool trazerPowerLoopPraFrente (const wchar_t* pastaVersoes);        // Source/Janela.cpp
bool abrirNoIconeDoLauncher (const wchar_t* exe, const wchar_t* argumentos, const wchar_t* launcher);

namespace
{
    using Resource = juce::WebBrowserComponent::Resource;
    const juce::String repo = POWERLOOP_REPO;
    const juce::String cabecalhos = "User-Agent: PowerLoop-Launcher\r\nAccept: application/vnd.github+json";
    constexpr int geracao = POWERLOOP_LAUNCHER_GERACAO;
    const juce::String versaoLauncher = POWERLOOP_LAUNCHER_VERSAO;
    const juce::String prefixoTag = "launcher-v";

    juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    // ----- argumentos (modo de teste e reabertura depois de se atualizar) -----
    struct Argumentos
    {
        juce::File pasta;
        juce::String api;
        bool foraDaTela = false, atualizado = false, instalar = false;
    };

    Argumentos& args()
    {
        static Argumentos a;
        return a;
    }

    void lerArgumentos (const juce::String& linha)
    {
        auto t = juce::StringArray::fromTokens (linha, true);
        auto& a = args();
        for (int i = 0; i < t.size(); ++i)
        {
            const auto s = t[i].unquoted();
            if (s == "--pasta" && i + 1 < t.size())
            {
                auto caminho = t[++i].unquoted();
                if (juce::File::isAbsolutePath (caminho))
                    a.pasta = juce::File (caminho);
            }
            else if (s == "--api" && i + 1 < t.size())   a.api = t[++i].unquoted();
            else if (s == "--fora-da-tela")              a.foraDaTela = true;
            else if (s == "--atualizado")                a.atualizado = true;
            else if (s == "--instalar")                  a.instalar = true;
        }
    }

    bool modoTeste() { return args().pasta != juce::File(); }

    juce::File pastaBase()
    {
        return modoTeste() ? args().pasta
                           : juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("PowerLoop");
    }
    juce::File pastaVersoes()  { auto f = pastaBase().getChildFile ("versoes"); f.createDirectory(); return f; }
    // Release e Pre-release são dois perfis: cada um guarda a sua versão (atual.txt e atual-pre.txt) e as duas ficam no PC
    juce::File arquivoAtual (const juce::String& perfil) { return pastaBase().getChildFile (perfil == "teste" ? "atual-pre.txt" : "atual.txt"); }
    juce::File exeDa (const juce::String& tag) { return pastaVersoes().getChildFile (juce::File::createLegalFileName (tag)).getChildFile ("PowerLoop.exe"); }
    juce::File arquivoEscolha() { return pastaBase().getChildFile ("escolha.txt"); }

    // O launcher se instala numa pasta fixa. Os atalhos "PowerLoop" (área de trabalho e menu Iniciar) são criados uma vez só,
    // na primeira instalação do PC: depois disso são da pessoa, que pode mover, renomear ou apagar.
    // Assim ele sempre abre antes do app. Rodando da pasta do projeto (build), só faz isso com --instalar ou no teste.
    juce::File launcherInstalado() { return pastaBase().getChildFile ("Launcher").getChildFile ("PowerLoop Launcher.exe"); }
    juce::File arquivoGeracao()    { return launcherInstalado().getSiblingFile ("geracao.txt"); }

    // o que está instalado: geracao.txt (launchers desde a 0.2.2) e versao.txt (até a 0.2.1, não se copiam por cima de um maior)
    void marcarInstalado()
    {
        arquivoGeracao().replaceWithText (juce::String (geracao));
        launcherInstalado().getSiblingFile ("versao.txt").replaceWithText (versaoLauncher);
    }

    bool modoDev()
    {
        return juce::File::getSpecialLocation (juce::File::currentExecutableFile).isAChildOf (juce::File (POWERLOOP_FONTE));
    }

    // anotações pra entender o que aconteceu no PC de alguém (suporte)
    void anotar (const juce::String& texto)
    {
        pastaBase().createDirectory();
        auto log = pastaBase().getChildFile ("launcher.log");
        if (log.getSize() > 256 * 1024)
            log.replaceWithText (log.loadFileAsString().getLastCharacters (64 * 1024));
        log.appendText (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H:%M:%S") + "  [" + versaoLauncher + "] " + texto + "\n");
    }

    // repete os argumentos de teste quando o launcher se reabre
    juce::String argumentosDeTeste()
    {
        if (! modoTeste())
            return {};
        juce::String s = " --pasta \"" + args().pasta.getFullPathName() + "\"";
        if (args().api.isNotEmpty())
            s << " --api \"" << args().api << "\"";
        if (args().foraDaTela)
            s << " --fora-da-tela";
        return s;
    }

    bool urlPermitida (const juce::String& url)
    {
        return url.startsWith ("https://") || (modoTeste() && url.startsWith ("http://127.0.0.1"));
    }

    void instalarLauncher()
    {
        if (modoDev() && ! args().instalar && ! modoTeste())
            return;

        auto eu = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        auto destino = launcherInstalado();
        const bool primeiraInstalacao = ! destino.existsAsFile();
        destino.getSiblingFile ("PowerLoop Launcher.exe.old").deleteFile();   // sobra da última atualização

        if (eu != destino)
        {
            destino.getParentDirectory().createDirectory();
            const int instalada = arquivoGeracao().loadFileAsString().getIntValue();   // 0 = launcher de antes da 0.2.2
            // copia se não tem ou se este launcher é de geração igual ou mais nova (igual conserta um arquivo estragado)
            if (! destino.existsAsFile() || geracao >= instalada)
            {
                if (eu.copyFileTo (destino))
                {
                    marcarInstalado();
                    anotar ("launcher " + versaoLauncher + " instalado em " + destino.getFullPathName());
                }
            }
        }
        else if (arquivoGeracao().loadFileAsString().getIntValue() != geracao
                 || destino.getSiblingFile ("versao.txt").loadFileAsString().trim() != versaoLauncher)
            marcarInstalado();

        if (! primeiraInstalacao || ! destino.existsAsFile())
            return;

        auto atalho = [&destino] (const juce::File& pasta)
        {
            if (pasta.isDirectory())
                destino.createShortcut ("PowerLoop", pasta.getChildFile ("PowerLoop.lnk"));
        };
        if (modoTeste())   // o teste nunca mexe na área de trabalho de verdade: usa estas pastas, se existirem
        {
            atalho (pastaBase().getChildFile ("teste-area-de-trabalho"));
            atalho (pastaBase().getChildFile ("teste-menu-iniciar"));
            return;
        }
        atalho (juce::File::getSpecialLocation (juce::File::userDesktopDirectory));
        atalho (juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Microsoft/Windows/Start Menu/Programs"));
    }

    juce::String perfilEscolhido() { return arquivoEscolha().loadFileAsString().trim() == "teste" ? "teste" : "estavel"; }

    juce::String versaoAtual (const juce::String& perfil)
    {
        auto tag = arquivoAtual (perfil).loadFileAsString().trim();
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

    // no PC fica a versão de cada perfil (Release e Pre-release); só a versão antiga do mesmo perfil sai.
    // Uma pasta que não deu pra apagar (app aberto) sai na próxima vez.
    void limparVersoes()
    {
        juce::StringArray manter;
        for (auto perfil : { "estavel", "teste" })
            if (auto tag = versaoAtual (perfil); tag.isNotEmpty())
                manter.addIfNotAlreadyThere (juce::File::createLegalFileName (tag));
        if (manter.isEmpty())
            return;
        for (auto& d : pastaVersoes().findChildFiles (juce::File::findDirectories, false))
            if (! manter.contains (d.getFileName()))
                anotar ((d.deleteRecursively() ? T ("apagou a versão antiga ") : T ("não deu pra apagar agora (está aberta?) ")) + d.getFileName());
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
                          private juce::Timer,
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
        auto dados = modoTeste() ? pastaBase().getChildFile ("webview")
                                 : juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PowerLoopLauncher");
        return Opt{}
            .withBackend (Opt::Backend::webview2)
            .withWinWebView2Options (Opt::WinWebView2{}
                                         .withUserDataFolder (dados)
                                         .withBackgroundColour (juce::Colour (0xff0d0e10))
                                         .withStatusBarDisabled())
            .withNativeIntegrationEnabled()
            .withResourceProvider ([] (const juce::String& url) { return recurso (url); })
            .withEventListener ("comando", [this] (juce::var v) { comando (v); });
    }

    void timerCallback() override
    {
        const auto espera = juce::Time::getMillisecondCounter() - abriuEm;
        const bool naFrente = trazerPowerLoopPraFrente (pastaVersoes().getFullPathName().toWideCharPointer());
        if (! naFrente && espera < 30000)
            return;

        stopTimer();
        anotar (naFrente ? T ("PowerLoop na frente em ") + juce::String (espera) + " ms" : T ("a janela do PowerLoop não apareceu em 30 s"));
        juce::Timer::callAfterDelay (250, [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); });
    }

    void emitir (const juce::String& evento, const juce::var& valor) { browser.emitEventIfBrowserIsVisible (evento, valor); }

    // erros vão pra tela como código (ex.: "sem-conexao"); a frase que o usuário lê fica no TEXTOS da tela
    void emitirErro (const char* codigo, const juce::String& tag = {})
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("codigo", codigo);
        o->setProperty ("tag", tag);
        emitir ("erro", juce::var (o));
    }

    void enviarEstado()
    {
        auto* o = new juce::DynamicObject();
        juce::Array<juce::var> inst;
        for (auto& t : versoesInstaladas())
            inst.add (t);
        o->setProperty ("instaladas", inst);
        auto* atuais = new juce::DynamicObject();
        atuais->setProperty ("estavel", versaoAtual ("estavel"));
        atuais->setProperty ("teste", versaoAtual ("teste"));
        o->setProperty ("atuais", juce::var (atuais));
        o->setProperty ("launcher", versaoLauncher);
        o->setProperty ("geracao", geracao);
        o->setProperty ("dev", modoDev() && ! modoTeste());   // rodando da pasta do projeto: não se atualiza
        o->setProperty ("atualizado", args().atualizado);
        auto escolha = arquivoEscolha().loadFileAsString().trim();
        o->setProperty ("escolha", escolha == "teste" ? juce::String ("teste") : juce::String ("estavel"));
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
        else if (acao == "instalar")   instalar (valor["tag"].toString(), valor["url"].toString(), valor["perfil"].toString() == "teste" ? "teste" : "estavel");
        else if (acao == "perfil")
        {
            const juce::String perfil = valor["perfil"].toString() == "teste" ? "teste" : "estavel";
            const auto tag = valor["tag"].toString();
            if (tag.isEmpty())                  arquivoAtual (perfil).deleteFile();
            else if (exeDa (tag).existsAsFile()) arquivoAtual (perfil).replaceWithText (tag);
            anotar ("perfil " + perfil + ": " + (tag.isEmpty() ? juce::String ("vazio") : tag));
            limparVersoes();
            enviarEstado();
        }
        else if (acao == "atualizarLauncher") atualizarLauncher (valor["url"].toString(), (int) valor["geracao"], valor["tag"].toString());
        else if (acao == "cancelar")
        {
            if (download != nullptr)
                anotar ("download cancelado: " + baixando);
            download.reset(); baixando = {}; baixandoLauncher = false;
            emitir ("progresso", juce::var());
        }
        else if (acao == "escolha")
        {
            const auto e = valor.toString() == "teste" ? "teste" : "estavel";
            arquivoEscolha().replaceWithText (e);
            anotar (juce::String ("escolheu: ") + e);
        }
        else if (acao == "anotar")     anotar ("tela: " + valor.toString());
        else if (acao == "abrir")
        {
            auto tag = valor.toString().isNotEmpty() ? valor.toString() : versaoAtual (perfilEscolhido());
            auto exe = exeDa (tag);
            const bool abriu = exe.existsAsFile()
                && (abrirNoIconeDoLauncher (exe.getFullPathName().toWideCharPointer(), L"--launcher",
                                            launcherInstalado().getFullPathName().toWideCharPointer())
                    || exe.startAsProcess ("--launcher"));
            if (abriu)
            {
                // abrir não muda a versão de nenhum canal: isso é só do instalar/atualizar
                anotar ("abriu o PowerLoop " + tag);
                // o launcher espera a janela do PowerLoop aparecer, põe ela na frente e só então fecha.
                // Se fechasse antes, o Windows passaria a vez pra outro programa e o PowerLoop abriria atrás.
                abriuEm = juce::Time::getMillisecondCounter();
                startTimer (60);
            }
            else
            {
                anotar (T ("não abriu o PowerLoop ") + tag);
                emitirErro ("abrir-falhou", tag);
            }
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

        const auto endereco = args().api.isNotEmpty() ? args().api
                                                      : "https://api.github.com/repos/" + repo + "/releases?per_page=100";
        juce::Component::SafePointer<LauncherComponent> eu (this);
        busca = std::thread ([eu, endereco]
        {
            int status = 0;
            juce::String texto;
            auto opcoesRede = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                  .withExtraHeaders (cabecalhos)
                                  .withConnectionTimeoutMs (12000)
                                  .withNumRedirectsToFollow (5)
                                  .withStatusCode (&status);

            if (auto in = juce::URL (endereco).createInputStream (opcoesRede))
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

    // geração do launcher que veio junto com a Release (marcada pelo publicar.py nas notas: <!-- launcher: N -->)
    static int geracaoNasNotas (const juce::String& notas)
    {
        const int i = notas.indexOf ("<!-- launcher:");
        return i < 0 ? 0 : notas.substring (i + 14).trimStart().getIntValue();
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

                juce::String url, urlLauncher;
                juce::int64 tamanho = 0, tamanhoLauncher = 0;
                if (auto* assets = r["assets"].getArray())
                    for (auto& a : *assets)
                    {
                        auto nome = a["name"].toString();
                        if (! nome.endsWithIgnoreCase (".zip") || ! nome.containsIgnoreCase ("PowerLoop"))
                            continue;
                        if (nome.containsIgnoreCase ("Launcher"))
                        {
                            urlLauncher = a["browser_download_url"].toString();
                            tamanhoLauncher = (juce::int64) a["size"];
                        }
                        else if (url.isEmpty())
                        {
                            url = a["browser_download_url"].toString();
                            tamanho = (juce::int64) a["size"];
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
                item->setProperty ("launcherUrl", urlLauncher);
                item->setProperty ("launcherTamanho", tamanhoLauncher);
                item->setProperty ("geracao", geracaoNasNotas (r["body"].toString()));
                item->setProperty ("soLauncher", r["tag_name"].toString().startsWith (prefixoTag));   // Release do launcher
                lista.add (juce::var (item));
            }
        }
        else
        {
            anotar (T ("lista de versões falhou (status ") + juce::String (status) + ")");
            o->setProperty ("erro", status == 0 ? "sem-conexao" : status == 404 ? "nao-encontrado" : status == 403 ? "limite" : "servidor");
            o->setProperty ("status", status);
        }

        o->setProperty ("lista", lista);
        emitir ("versoes", juce::var (o));
        enviarEstado();
    }

    // ----- baixar -----
    bool comecarDownload (const juce::String& url, const juce::String& nomeZip)
    {
        zip = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (nomeZip);
        zip.deleteFile();
        download = juce::URL (url).downloadToFile (zip, juce::URL::DownloadTaskOptions{}
                                                            .withExtraHeaders ("User-Agent: PowerLoop-Launcher")
                                                            .withListener (this));
        return download != nullptr;
    }

    void instalar (const juce::String& tag, const juce::String& url, const juce::String& perfil)
    {
        if (download != nullptr || tag.isEmpty() || ! urlPermitida (url))
            return;

        baixando = tag;
        perfilBaixando = perfil;
        baixandoLauncher = false;
        anotar ("baixando o PowerLoop " + tag);
        if (! comecarDownload (url, "PowerLoop-" + juce::File::createLegalFileName (tag) + ".zip"))
        {
            baixando = {};
            emitirErro ("download-nao-iniciou", tag);
        }
    }

    // ----- o launcher se atualiza sozinho -----
    void atualizarLauncher (const juce::String& url, int gen, const juce::String& tag)
    {
        auto recusar = [this] (const juce::String& motivo) { anotar (T ("não se atualizou: ") + motivo); emitir ("launcherErro", motivo); };

        if (download != nullptr)                 return recusar (T ("já tem um download andando"));
        if (gen <= geracao || ! urlPermitida (url)) return recusar (T ("pedido inválido"));
        if (modoDev() && ! modoTeste())          return recusar ("rodando da pasta do projeto");

        // trava contra repetição: a mesma geração não é tentada de novo em menos de 10 minutos
        auto trava = pastaBase().getChildFile ("auto-atualizacao.txt");
        auto ultima = juce::StringArray::fromTokens (trava.loadFileAsString(), " ", "");
        if (ultima.size() == 2 && ultima[0].getIntValue() == gen
            && juce::Time::currentTimeMillis() - ultima[1].getLargeIntValue() < 10 * 60 * 1000)
            return recusar (T ("a geração ") + juce::String (gen) + T (" já foi tentada agora há pouco"));
        pastaBase().createDirectory();
        trava.replaceWithText (juce::String (gen) + " " + juce::String (juce::Time::currentTimeMillis()));

        baixando = tag;
        baixandoLauncher = true;
        geracaoBaixando = gen;
        anotar ("baixando o launcher " + tag.fromLastOccurrenceOf (prefixoTag, false, false));
        if (! comecarDownload (url, "PowerLoop-Launcher-g" + juce::String (gen) + ".zip"))
        {
            baixando = {};
            baixandoLauncher = false;
            recusar (T ("não deu pra começar o download"));
        }
    }

    void instalarLauncherNovo (bool ok)
    {
        const int gen = geracaoBaixando;
        const auto tag = baixando;
        baixando = {};
        baixandoLauncher = false;
        download.reset();
        emitir ("progresso", juce::var());

        auto falhou = [this] (const juce::String& motivo) { anotar ("atualizar o launcher falhou: " + motivo); emitir ("launcherErro", motivo); };

        if (! ok || ! zip.existsAsFile())
            return falhou (T ("o download não terminou"));

        auto temp = pastaBase().getChildFile ("launcher-novo");
        temp.deleteRecursively();
        temp.createDirectory();
        juce::ZipFile arquivo (zip);
        auto resultado = arquivo.uncompressTo (temp, true);
        zip.deleteFile();
        auto achados = temp.findChildFiles (juce::File::findFiles, true, "PowerLoop Launcher.exe");
        if (resultado.failed() || achados.isEmpty())
        {
            temp.deleteRecursively();
            return falhou (T ("o arquivo baixado não tem o launcher dentro"));
        }

        // um .exe aberto não pode ser apagado, mas pode mudar de nome: o velho vira .old e sai na próxima abertura
        auto destino = launcherInstalado();
        destino.getParentDirectory().createDirectory();
        auto velho = destino.getSiblingFile ("PowerLoop Launcher.exe.old");
        velho.deleteFile();
        if (destino.existsAsFile() && ! destino.moveFileTo (velho))
        {
            temp.deleteRecursively();
            return falhou (T ("não deu pra trocar o arquivo do launcher"));
        }
        if (! achados[0].copyFileTo (destino))
        {
            velho.moveFileTo (destino);
            temp.deleteRecursively();
            return falhou (T ("não deu pra copiar o launcher novo"));
        }
        temp.deleteRecursively();
        arquivoGeracao().replaceWithText (juce::String (gen));
        const auto nova = tag.fromLastOccurrenceOf (prefixoTag, false, false);
        destino.getSiblingFile ("versao.txt").replaceWithText (nova);

        anotar ("launcher atualizado da " + versaoLauncher + " pra " + nova + ": reabrindo");
        emitir ("launcherAtualizado", gen);
        if (! destino.startAsProcess ("--atualizado" + argumentosDeTeste()))
            return falhou (T ("não deu pra abrir o launcher novo"));
        juce::Timer::callAfterDelay (300, [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); });
    }

    // ----- progresso e fim do download -----
    void progress (juce::URL::DownloadTask*, juce::int64 feito, juce::int64 total) override
    {
        juce::Component::SafePointer<LauncherComponent> eu (this);
        auto tag = baixando;
        const bool doLauncher = baixandoLauncher;
        juce::MessageManager::callAsync ([eu, tag, feito, total, doLauncher]
        {
            if (eu == nullptr)
                return;
            auto* o = new juce::DynamicObject();
            o->setProperty ("tag", tag);
            o->setProperty ("feito", feito);
            o->setProperty ("total", total);
            o->setProperty ("launcher", doLauncher);
            eu->emitir ("progresso", juce::var (o));
        });
    }

    void finished (juce::URL::DownloadTask* task, bool ok) override
    {
        ok = ok && ! task->hadError() && task->statusCode() < 400;
        juce::Component::SafePointer<LauncherComponent> eu (this);
        juce::MessageManager::callAsync ([eu, ok]
        {
            if (eu == nullptr)
                return;
            if (eu->baixandoLauncher)
                eu->instalarLauncherNovo (ok);
            else
                eu->terminarInstalacao (ok);
        });
    }

    void terminarInstalacao (bool ok)
    {
        auto tag = baixando;
        baixando = {};
        download.reset();
        emitir ("progresso", juce::var());

        if (tag.isEmpty())   // cancelado
            return;

        if (! ok || ! zip.existsAsFile())
        {
            anotar ("download do PowerLoop " + tag + T (" não terminou"));
            emitirErro ("download-interrompido", tag);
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
            anotar ("o arquivo do PowerLoop " + tag + " veio sem o programa");
            emitirErro ("arquivo-invalido", tag);
            return;
        }

        auto pastaExe = achados[0].getParentDirectory();
        destino.deleteRecursively();
        if (! pastaExe.moveFileTo (destino))
            pastaExe.copyDirectoryTo (destino);
        temp.deleteRecursively();

        arquivoAtual (perfilBaixando).replaceWithText (tag);
        anotar ("instalou o PowerLoop " + tag + " (perfil " + perfilBaixando + ")");
        limparVersoes();
        emitir ("instalado", tag);
        enviarEstado();
    }

    juce::WebBrowserComponent browser { opcoes() };
    std::unique_ptr<juce::URL::DownloadTask> download;
    juce::String baixando, perfilBaixando { "estavel" };
    bool baixandoLauncher = false;
    int geracaoBaixando = 0;
    juce::uint32 abriuEm = 0;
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
    const juce::String getApplicationVersion() override { return versaoLauncher; }

    // só um launcher aberto; no teste, e logo depois de se atualizar (o velho ainda está fechando), pode ter dois
    bool moreThanOneInstanceAllowed() override
    {
        const auto linha = getCommandLineParameters();
        return linha.contains ("--pasta") || linha.contains ("--atualizado");
    }

    void initialise (const juce::String& linha) override
    {
        lerArgumentos (linha);
        anotar ("abriu" + juce::String (args().atualizado ? " (depois de se atualizar)" : "") + juce::String (modoTeste() ? " [teste]" : ""));
        instalarLauncher();
        limparVersoes();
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
            if (args().foraDaTela)
                setTopLeftPosition (-6000, -6000);   // teste: roda sem aparecer na tela
            setVisible (true);
            barraEscura (getWindowHandle());
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<Janela> janela;
};

START_JUCE_APPLICATION (LauncherApplication)
