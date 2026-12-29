#include <JuceHeader.h>
#include "BinaryData.h"
#include "motor/AudioEngine.h"
#include "Dados.h"
#include "Registro.h"
#include "Backup.h"
#include "Diagnostico.h"
#include "AtalhosGlobais.h"
#include "testes/TesteSom.h"

void barraEscura (void* nativeHandle);   // Janela.cpp

namespace
{
    using Resource = juce::WebBrowserComponent::Resource;

    juce::String mimeFor (const juce::String& path)
    {
        if (path.endsWith (".html")) return "text/html";
        if (path.endsWith (".js"))   return "text/javascript";
        if (path.endsWith (".css"))  return "text/css";
        if (path.endsWith (".png"))  return "image/png";
        if (path.endsWith (".svg"))  return "image/svg+xml";
        if (path.endsWith (".woff2")) return "font/woff2";
        if (path.endsWith (".json")) return "application/json";
        return "application/octet-stream";
    }

    std::optional<Resource> fileResource (const juce::File& f, const juce::String& mime)
    {
        juce::MemoryBlock mb;

        if (! f.loadFileAsData (mb))
            return std::nullopt;

        Resource r;
        r.data.resize (mb.getSize());
        std::memcpy (r.data.data(), mb.getData(), mb.getSize());
        r.mimeType = mime;
        return r;
    }

    // Entrega a tela, a fonte e as imagens para o WebView.
    std::optional<Resource> getResource (const juce::String& url)
    {
        auto path = url.upToFirstOccurrenceOf ("?", false, false).trimCharactersAtStart ("/");

        if (path.isEmpty())
            path = "index.html";

        // Rodando da pasta do projeto (build), a tela é lida da pasta ui (dá para mexer sem recompilar).
        // A versão instalada pelo launcher usa sempre a tela embutida.
        static const bool modoDev = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                                        .isAChildOf (juce::File (PEDALEIRA_UI_DIR).getParentDirectory());
        auto devFile = juce::File (PEDALEIRA_UI_DIR).getChildFile (path);

        if (modoDev && devFile.existsAsFile())
            return fileResource (devFile, mimeFor (path));

        // Senão, usa a tela embutida no programa. Ela é achada só pelo nome do arquivo: não pode haver dois iguais na pasta ui
        const auto nome = path.contains ("/") ? path.fromLastOccurrenceOf ("/", false, false) : path;

        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            if (nome != BinaryData::originalFilenames[i]) continue;
            int size = 0;
            auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
            Resource r;
            r.data.resize ((size_t) size);
            std::memcpy (r.data.data(), data, (size_t) size);
            r.mimeType = mimeFor (path);
            return r;
        }

        return std::nullopt;
    }
}

//==============================================================================
class MainComponent : public juce::Component,
                      private juce::Timer
{
public:
    // roteiro: só nos testes. A tela roda sem abrir os aparelhos de som (ou, se o roteiro pedir, com eles e volume zero),
    // e o resultado vai para um arquivo
    MainComponent (Dados d, const juce::String& roteiro) : dados (std::move (d)), teste (roteiro)
    {
        engine.onDevicesChanged = [this] { sendDevices(); sendStatus(); };
        if (teste.isEmpty()) migrarPastasAntigas();
        Registro::abrir (dados.app);
        Registro::escrever (juce::String ("PowerLoop ") + POWERLOOP_VERSAO + " aberto  |  " + juce::SystemStats::getOperatingSystemName());
        dados.copiar (POWERLOOP_VERSAO);
        engine.aoMudarSincronia = [this] { sendSincronia(); };
        engine.aoRegistrar = [] (const juce::String& texto) { Registro::escrever (texto); };
        engine.start (dados.app, comAparelhos);

        addAndMakeVisible (browser);
        browser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

        setSize (1600, 960);
        startTimerHz (30);
    }

    ~MainComponent() override
    {
        stopTimer();
        engine.stop();
        fila.removeAllJobs (false, -1);          // um backup em andamento termina antes: o arquivo não fica pela metade
        Registro::escrever ("PowerLoop fechado");
    }

    void resized() override
    {
        browser.setBounds (getLocalBounds());
    }

private:
    juce::WebBrowserComponent::Options makeOptions()
    {
        using Opt = juce::WebBrowserComponent::Options;

        return Opt{}
            .withBackend (Opt::Backend::webview2)
            .withWinWebView2Options (Opt::WinWebView2{}
                                         .withUserDataFolder (teste.isEmpty() ? juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("PowerLoop")
                                                                              : dados.app.getChildFile ("webview"))
                                         .withBackgroundColour (juce::Colour (0xff141413))
                                         .withStatusBarDisabled())
            .withNativeIntegrationEnabled()
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withResourceProvider ([] (const juce::String& url) { return getResource (url); })
            .withEventListener ("comando", [this] (juce::var v) { handleCommand (v); });
    }

    void handleCommand (const juce::var& v)
    {
        const auto action = v["acao"].toString();

        const auto value = v["valor"];

        if (action == "pedais.receitas")    { engine.definirReceitas (value); return; }
        if (action == "voz.ganho")          { engine.setGanhoDoMicrofone ((float) (double) value); return; }
        if (action == "plugins.ler")        { lerPlugin (value.toString()); return; }
        if (action == "feedback.enviar")    { enviarFeedback (value); return; }
        if (action == "entrada.ganho")      { engine.setGanhoDeEntrada ((float) (double) value); return; }
        if (action == "volume")             engine.setMasterVolume (teste.isEmpty() ? (float) (double) value / 100.0f : 0.0f);
        else if (action == "guitarra")      engine.chooseGuitarInput (value.toString());
        else if (action == "voz")           engine.chooseVoiceInput (value.toString());
        else if (action == "saida")         engine.chooseOutput (value.toString());
        else if (action == "chamada")       engine.chooseCallOutput (value.toString());
        else if (action == "modo")          engine.chooseDeviceType (value.toString());
        else if (action == "buffer")        engine.chooseBufferSize ((int) value);
        else if (handleGroove (action, value)) {}
        else if (action == "param")         engine.setParam (v["valor"]["id"].toString(), (float) (double) v["valor"]["v"]);
        else if (action == "transmissao")   engine.transmissao.ajustar (value["qual"].toString(), (float) (double) value["v"]);
        else if (action == "saida.teste")   engine.testeDeSaida.comecar();
        else if (action == "sincronia.pedir")    sendSincronia();
        else if (action == "sincronia.calibrar") { if ((bool) value) engine.calibrar(); else engine.cancelarCalibracao(); sendTransport(); }
        else if (action == "sincronia.ajuste")   engine.ajustarSincronia (value["qual"].toString() == "microfone", (double) value["ms"]);
        else if (action.startsWith ("backup.")) cuidarDoBackup (action, value);
        else if (action == "diagnostico.salvar") salvarDiagnostico (value);
        else if (action == "registro")      Registro::escrever ("Tela: " + value.toString().substring (0, 1000));
        else if (action == "pronto")        { sendDevices(); sendStatus(); sendStoredData(); sendLoopList(); sendWindowState(); }
        else if (action == "afinador")      engine.afinador.ligar ((bool) value);
        else if (action == "atalhos.globais")
        {
            globais.aoDisparar = [this] (const juce::String& acao) { browser.emitEventIfBrowserIsVisible ("atalho", acao); };
            globais.aoFalhar = [this] (const juce::StringArray& falhas)
            {
                juce::Array<juce::var> lista;
                for (auto& f : falhas) lista.add (f);
                browser.emitEventIfBrowserIsVisible ("atalhosFalha", juce::var (lista));
            };
            globais.definir (value);
        }
        else if (action == "programa.fechar") { if ((bool) value) juce::JUCEApplication::getInstance()->systemRequestedQuit(); else pediuParaFechar = false; }
        else if (action == "telaCheia")     setTelaCheia (value.isBool() ? (bool) value : ! telaCheiaAgora());
    }

    // bateria, loop station, loops salvos e dados guardados
    bool handleGroove (const juce::String& action, const juce::var& value)
    {
        auto& g = engine.groove;
        const int id = (int) value["id"];
        if (fazendo.isNotEmpty() && (action == "loop.salvar" || action == "loop.renomear" || action == "loop.excluir")) { aviso ("backup-em-andamento"); return true; }

        if (action == "bateria.bpm")            { g.setBpm ((float) (double) value); engine.setParam ("bpm", g.getBpm()); }
        else if (action == "bateria.modo")      g.setMode ((int) value);
        else if (action == "instrumento")       g.setInstrumentoAtual ((int) value);
        else if (action == "bateria.volume")    g.setDrumVolume ((float) (double) value);
        else if (action == "metronomo.volume")  g.setMetronomoVolume ((float) (double) value);
        else if (action == "bateria.padrao")    { for (int i = 0; i < 3; ++i) g.setPattern (i, (int) value[i]); }
        else if (action == "bateria.virada")    g.requestFill();
        else if (action == "bateria.tocar")     g.setDrums (! g.drumsRunning());
        else if (action == "loop.contagem")     g.setCountIn ((bool) value);
        else if (action == "loop.metronomo")    g.setMetronomo ((bool) value);
        else if (action == "loop.duracao")      g.setCompassos ((int) value);
        else if (action == "loop.andamento")    { g.setBpm (g.andamentoDoLoop()); engine.setParam ("bpm", g.getBpm()); }
        else if (action == "loop.pararTudo")    g.stopAll();
        else if (action == "loop.tocarTudo")    g.playAll();
        else if (action == "loop.desfazer")
        {
            if (! g.undo()) aviso ("nada-para-desfazer");
        }
        else if (action == "loop.reiniciar")    g.reset();
        else if (action == "faixa.nova")        g.addTrack (id);
        else if (action == "faixa.remover")     g.hideTrack (id, true);
        else if (action == "faixa.restaurar")   g.hideTrack (id, false);
        else if (action == "faixa.descartar")   g.discardTrack (id);
        else if (action == "loop.posicao")      g.setPosicao ((double) value);
        else if (action == "loop.corte")        { if (! g.setCorte ((double) value["ini"], (double) value["fim"], value["aparos"])) aviso ("corte-gravando"); }
        else if (action == "loop.corteAuto")    { if (! g.autoCorte()) aviso ("corte-gravando"); }
        else if (action == "faixa.rec")
            // "quando" é a hora em que o botão foi apertado: o fim do loop fica nesse ponto, e não no da chegada do comando
            g.pressRec (id, value["quando"].isVoid() ? 0.0 : juce::jlimit (0.0, 100.0, (double) juce::Time::currentTimeMillis() - (double) value["quando"]));
        else if (action == "faixa.mudo")        g.setMuted (id, (bool) value["v"]);
        else if (action == "faixa.vol")         g.setTrackVolume (id, (float) (double) value["v"]);
        else if (action == "faixa.apagar")      g.clearTrack (id);
        else if (action == "faixa.instrumento") g.setInstrument (id, (int) value["v"]);
        else if (action == "faixa.detalhe")     g.pedirDetalhe (id, (double) value["de"], (double) value["ate"]);
        else if (action == "loop.lista")        sendLoopList();
        else if (action == "loop.salvar")
        {
            const auto name = cleanName (value["nome"].toString());
            if (name.isEmpty()) { aviso ("loop-sem-nome"); return true; }
            auto folder = loopsFolder().getChildFile (name);
            if (folder.exists() && ! (bool) value["sobrescrever"]) { aviso ("loop-ja-existe"); return true; }

            if (g.saveProject (folder, value["faixas"], value["extra"], fichaDoLoop (folder)))
            {
                auto* o = new juce::DynamicObject();
                o->setProperty ("nome", name);
                browser.emitEventIfBrowserIsVisible ("loopSalvo", juce::var (o));
            }
            else aviso ("loop-nao-salvou");
            sendLoopList();
        }
        else if (action == "loop.guardar")       { guardarSessao (value); return true; }
        else if (action == "loop.descartar")
        {
            // as cópias de segurança: a gravação já ganhou um nome (some) ou a pessoa não quis salvar (Lixeira)
            if (fazendo.isNotEmpty()) return true;
            g.paraDeGuardar();
            for (int i = 0; i < value["nomes"].size(); ++i)
                if (auto pasta = loopsFolder().getChildFile (cleanName (value["nomes"][i].toString())); pasta.isDirectory() && pasta.isAChildOf (loopsFolder()))
                    (bool) value["lixeira"] && teste.isEmpty() ? pasta.moveToTrash() : pasta.deleteRecursively();
            sendLoopList();
        }
        else if (action == "loop.exportar")      { exportar (value); return true; }
        else if (action == "loop.abrir")
        {
            auto res = g.loadProject (loopsFolder().getChildFile (value["nome"].toString()), (int) value["primeiroId"]);
            if (res.isObject())
            {
                res.getDynamicObject()->setProperty ("nome", value["nome"]);
                browser.emitEventIfBrowserIsVisible ("loopAberto", res);
            }
            else aviso ("loop-nao-abriu");
        }
        else if (action == "faixa.gravada")
        {
            // uma faixa de um loop salvo, na faixa vazia indicada pela tela
            auto res = g.carregaFaixa (id, loopsFolder().getChildFile (value["loop"].toString()), (int) value["indice"]);
            if (auto* o = res.getDynamicObject())
            {
                o->setProperty ("id", id);
                browser.emitEventIfBrowserIsVisible ("faixaGravada", res);
            }
            else aviso (g.ocupado() ? "faixa-gravando" : "faixa-nao-abriu");
        }
        else if (action == "loop.renomear")
        {
            auto from = loopsFolder().getChildFile (value["de"].toString());
            const auto name = cleanName (value["para"].toString());
            auto to = loopsFolder().getChildFile (name);
            if (name.isEmpty())        aviso ("loop-sem-nome");
            else if (to.exists())      aviso ("loop-ja-existe");
            else if (! from.moveFileTo (to)) aviso ("loop-nao-renomeou");
            sendLoopList();
        }
        else if (action == "loop.excluir")
        {
            auto folder = loopsFolder().getChildFile (value["nome"].toString());
            if (folder.isDirectory() && folder.isAChildOf (loopsFolder()))
                if (! folder.moveToTrash()) aviso ("loop-nao-excluiu");
            sendLoopList();
        }
        else if (action == "arquivo.salvar")     { salvarArquivo (value); return true; }
        else if (action == "arquivo.abrir")      { abrirArquivos (value); return true; }
        else if (action == "dados.salvar")
        {
            if (const auto chave = cleanName (value["chave"].toString()); chave.isNotEmpty())
                dados.salvar (chave, value["valor"].toString());
            return true;
        }
        else return false;

        sendTransport();
        return true;
    }

    // o programa manda só o código; o texto fica em ui/aparencia/textos.js
    void aviso (const juce::String& codigo)
    {
        if (codigo.contains ("-nao-")) Registro::escrever ("Aviso: " + codigo);
        browser.emitEventIfBrowserIsVisible ("aviso", codigo);
    }

    static juce::String cleanName (const juce::String& s)
    {
        return juce::File::createLegalFileName (s.trim()).trim().substring (0, 80);
    }

public:
    juce::File loopsFolder() const { dados.loops.createDirectory(); return dados.loops; }

    // O app se chamava "Pedaleira do Ric": copia o que já estava salvo (as pastas antigas ficam como estão)
    void migrarPastasAntigas()
    {
        const auto appFolder = [this] { return dados.app; };
        auto velhaApp = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PedaleiraDoRic");
        if (! appFolder().exists() && velhaApp.isDirectory())
            velhaApp.copyDirectoryTo (appFolder());

        auto novaLoops = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("PowerLoop").getChildFile ("Loops");
        auto velhaLoops = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pedaleira do Ric").getChildFile ("Loops");
        if (! novaLoops.exists() && velhaLoops.isDirectory())
            velhaLoops.copyDirectoryTo (novaLoops);
    }

    // ----- tela cheia -----
    juce::File windowFile() const   { return dados.app.getChildFile ("tela-cheia.txt"); }
    // O X da janela: com um loop gravado, a tela decide; por salvar, ela pede o nome. O segundo X fecha direto (a cópia de segurança volta na próxima vez)
    bool perguntarAntesDeFechar()
    {
        if (pediuParaFechar || ! engine.groove.hasAudio()) return false;
        pediuParaFechar = true;
        browser.emitEventIfBrowserIsVisible ("fechar", {});
        return true;
    }

    bool telaCheiaSalva() const     { return windowFile().loadFileAsString().trim() == "1"; }

    bool telaCheiaAgora()
    {
        auto* w = findParentComponentOfClass<juce::DocumentWindow>();
        return w != nullptr && juce::Desktop::getInstance().getKioskModeComponent() == w;
    }

    void setTelaCheia (bool on)
    {
        auto* w = findParentComponentOfClass<juce::DocumentWindow>();
        if (w == nullptr)
            return;

        auto& desk = juce::Desktop::getInstance();
        if (on && desk.getKioskModeComponent() != w)        desk.setKioskModeComponent (w, false);
        else if (! on && desk.getKioskModeComponent() == w) desk.setKioskModeComponent (nullptr);

        barraEscura (w->getWindowHandle());
        windowFile().replaceWithText (on ? "1" : "0");
        sendWindowState();
    }

    void sendWindowState()
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("telaCheia", telaCheiaAgora());
        o->setProperty ("versao", POWERLOOP_VERSAO);
        browser.emitEventIfBrowserIsVisible ("janela", juce::var (o));
    }

private:

    void sendLoopList()
    {
        juce::Array<juce::var> list;
        for (auto& dir : dados.loopsSalvos())
        {
            auto json = dir.getChildFile ("projeto.json");
            auto p = juce::JSON::parse (json);
            const auto& lp = p["loop"];
            double seg = (double) lp["taxa"] > 0 ? (double) lp["len"] : 0.0;
            if (auto* ap = lp["aparos"].getArray()) for (auto& x : *ap) seg -= (double) x[1] - (double) x[0];
            if (seg > 0) seg /= (double) lp["taxa"];

            juce::Array<juce::var> gravadas;
            for (int i = 0; i < p["faixas"].size(); ++i)
            {
                const auto& f = p["faixas"][i];
                if (f["arquivo"].toString().isEmpty()) continue;
                auto* g = new juce::DynamicObject();
                g->setProperty ("indice", i);
                g->setProperty ("nome", f["nome"]);
                g->setProperty ("instrumento", (int) f["instrumento"]);
                gravadas.add (juce::var (g));
            }

            auto* o = new juce::DynamicObject();
            o->setProperty ("nome", dir.getFileName());
            o->setProperty ("data", (double) p["salvo"] > 0 ? p["salvo"] : juce::var (json.getLastModificationTime().toMilliseconds()));
            o->setProperty ("faixas", gravadas.size());
            o->setProperty ("gravadas", gravadas);
            o->setProperty ("seg", seg);
            list.add (juce::var (o));
        }

        auto* o = new juce::DynamicObject();
        o->setProperty ("lista", list);
        o->setProperty ("pasta", loopsFolder().getFullPathName());
        browser.emitEventIfBrowserIsVisible ("loops", juce::var (o));
    }

    void sendStoredData()
    {
        browser.emitEventIfBrowserIsVisible ("dados", dados.ler());
    }

    void sendTransport()
    {
        browser.emitEventIfBrowserIsVisible ("transporte", engine.groove.describe());
    }

    // A gravação em andamento fica guardada sozinha, como um loop salvo. A da sessão anterior passa para o segundo nome.
    void guardarSessao (const juce::var& v)
    {
        if (fazendo.isNotEmpty()) { sessaoDepois = v; return; }              // os loops estão sendo lidos: fica para quando o backup terminar
        auto& g = engine.groove;
        const auto pasta = loopsFolder().getChildFile (cleanName (v["nome"].toString())), antes = loopsFolder().getChildFile (cleanName (v["anterior"].toString()));
        if (pasta == loopsFolder() || g.ocupado() || ! g.hasAudio()) return;
        if (! sessaoComecou && ! (bool) v["continua"] && pasta.exists() && (! antes.exists() || antes.moveToTrash()))
            pasta.moveFileTo (antes);
        sessaoComecou = true;
        g.comecaGuardar (pasta, v["faixas"], v["extra"], fichaDoLoop (pasta));
    }

    // Exportar em WAV: o loop em um arquivo ou uma pasta com um arquivo por faixa. A pessoa escolhe o lugar na janela do Windows.
    void exportar (const juce::var& v)
    {
        if (engine.groove.ocupado()) return aviso ("exportar-gravando");
        const auto nome = cleanName (v["nome"].toString());
        const bool separadas = (bool) v["separadas"];

        auto gravar = [this, v, nome, separadas] (const juce::File& escolhido)
        {
            auto& g = engine.groove;
            if (g.ocupado()) return aviso ("exportar-gravando");       // começou a gravar com a janela aberta
            const auto destino = separadas ? escolhido.getChildFile (nome).getNonexistentSibling()
                                           : comExtensao (escolhido, "wav");
            if (! (separadas ? g.exportaFaixas (destino, v["faixas"]) > 0 : g.exporta (destino))) return aviso ("loop-nao-exportou");
            browser.emitEventIfBrowserIsVisible ("loopExportado", destino.getFileName());
        };

        escolher (v["titulo"], separadas ? pastaInicial() : pastaInicial().getChildFile (nome + ".wav"), "*.wav", separadas ? B::openMode | B::canSelectDirectories : salvarUm,
                  [gravar] (const juce::Array<juce::File>& r) { gravar (r[0]); });
    }

    // ----- arquivos que a pessoa escolhe, nas janelas de abrir e salvar do Windows -----
    using B = juce::FileBrowserComponent;
    static constexpr int salvarUm = B::saveMode | B::canSelectFiles | B::warnAboutOverwriting;

    void escolher (const juce::var& titulo, const juce::File& sugestao, const juce::String& tipos, int modo, std::function<void (const juce::Array<juce::File>&)> feito)
    {
        seletor = std::make_unique<juce::FileChooser> (titulo.toString(), sugestao, tipos, true, false, this);
        seletor->launchAsync (modo, [this, feito] (const juce::FileChooser& f)
        {
            if (f.getResult() == juce::File()) return;
            pastaEscolhida = f.getResult().isDirectory() ? f.getResult() : f.getResult().getParentDirectory();
            feito (f.getResults());
        });
    }
    juce::File pastaInicial() const { return pastaEscolhida == juce::File() ? loopsFolder().getParentDirectory() : pastaEscolhida; }
    static juce::File comExtensao (const juce::File& f, const juce::String& ext) { return f.hasFileExtension (ext) ? f : f.getSiblingFile (f.getFileName() + "." + ext); }

    // ----- backup: a leitura e a gravação ficam em outra thread, sem parar o som nem a tela -----
    void cuidarDoBackup (const juce::String& acao, const juce::var& v)
    {
        if (fazendo.isNotEmpty()) return aviso ("backup-em-andamento");
        const juce::String tipo ("*.powerbackup");

        if (acao == "backup.exportar")
            escolher (v["titulo"], pastaInicial().getChildFile (cleanName (v["nome"].toString()) + ".powerbackup"), tipo, salvarUm, [this] (const juce::Array<juce::File>& r)
            {
                const auto destino = comExtensao (r[0], "powerbackup");
                emSegundoPlano ("exportar", [this, destino] { return Backup::exportar (dados, destino, POWERLOOP_VERSAO, &andou); },
                                [this, destino] { browser.emitEventIfBrowserIsVisible ("backupExportado", destino.getFileName()); });
            });
        else if (acao == "backup.abrir")
            escolher (v["titulo"], pastaInicial(), tipo, B::openMode | B::canSelectFiles, [this] (const juce::Array<juce::File>& r)
            {
                const auto f = Backup::conferir (r[0]);
                if (f.erro.isNotEmpty()) return aviso (f.erro);
                backupAberto = r[0];
                auto* o = new juce::DynamicObject();
                o->setProperty ("nome", r[0].getFileName()); o->setProperty ("criado", f.criado); o->setProperty ("presets", f.presets); o->setProperty ("loops", f.loops);
                browser.emitEventIfBrowserIsVisible ("backupAberto", juce::var (o));
            });
        else if (acao == "backup.restaurar" && backupAberto != juce::File())
        {
            const auto solto = loopsFolder().getSiblingFile ("restaurando");
            emSegundoPlano ("restaurar", [this, solto] { return Backup::extrair (backupAberto, solto, &andou); }, [this, solto]
            {
                if (const auto erro = Backup::aplicar (dados, solto); erro.isNotEmpty()) aviso (erro);
                else browser.emitEventIfBrowserIsVisible ("dadosRestaurados", dados.ler());
                sendLoopList();
            });
        }
    }

    // catálogo ou plugin, pelo GitHub: só texto, só deste endereço e só quando a pessoa abre a página ou clica em Baixar
    void lerPlugin (const juce::String& nome)
    {
        if (nome.isEmpty() || nome.length() > 40 || ! nome.containsOnly ("abcdefghijklmnopqrstuvwxyz0123456789-")) return;
        fila.addJob ([eu = juce::Component::SafePointer<MainComponent> (this), nome]
        {
            juce::MemoryOutputStream texto;
            if (auto in = juce::URL ("https://raw.githubusercontent.com/ricardovargas10/powerloop/main/plugins/" + nome + ".json")
                              .createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (10000)))
                texto.writeFromInputStream (*in, 1 << 20);
            juce::MessageManager::callAsync ([eu, nome, t = texto.toUTF8()]
            {
                if (eu == nullptr) return;
                auto* o = new juce::DynamicObject();
                o->setProperty ("arquivo", nome); o->setProperty ("texto", t);
                eu->browser.emitEventIfBrowserIsVisible ("plugin", juce::var (o));
            });
        });
    }

    // problema ou sugestão, só quando a pessoa clica em Enviar: vai para o formulário do PowerLoop (três campos de texto)
    void enviarFeedback (const juce::var& v)
    {
        auto campo = [] (const char* id, const juce::var& texto) { return juce::String ("entry.") + id + "=" + juce::URL::addEscapeChars (texto.toString().substring (0, 4000), true); };
        const auto corpo = campo ("1931158467", v["tipo"]) + "&" + campo ("447909829", v["mensagem"]) + "&" + campo ("1767030817", v["dados"]);
        fila.addJob ([eu = juce::Component::SafePointer<MainComponent> (this), corpo]
        {
            int codigo = 0;
            if (auto in = juce::URL ("https://docs.google.com/forms/d/e/1FAIpQLSfQY6jTOwDwo_EAjGG5wnv7r-LQ4BIaYUtOK60Ii2jef7Z5rQ/formResponse").withPOSTData (corpo)
                              .createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData).withConnectionTimeoutMs (15000)
                                                      .withExtraHeaders ("Content-Type: application/x-www-form-urlencoded; charset=utf-8").withStatusCode (&codigo)))
                in->readEntireStreamAsString();
            juce::MessageManager::callAsync ([eu, ok = codigo == 200] { if (eu != nullptr) eu->browser.emitEventIfBrowserIsVisible ("feedbackEnviado", ok); });
        });
    }

    // trabalho devolve "" ou o código do aviso; feito roda na thread da tela, se deu certo
    void emSegundoPlano (const juce::String& qual, std::function<juce::String()> trabalho, std::function<void()> feito)
    {
        andou = 0; fazendo = qual;
        sendAndamento();
        fila.addJob ([eu = juce::Component::SafePointer<MainComponent> (this), trabalho = std::move (trabalho), feito = std::move (feito)]
        {
            const auto erro = trabalho();
            juce::MessageManager::callAsync ([eu, feito, erro]
            {
                if (eu == nullptr) return;
                eu->fazendo.clear();
                eu->sendAndamento();
                if (erro.isEmpty()) feito(); else eu->aviso (erro);
                if (! eu->sessaoDepois.isVoid()) eu->guardarSessao (std::exchange (eu->sessaoDepois, juce::var()));
            });
        });
    }
    void sendAndamento()
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("fazendo", fazendo); o->setProperty ("andou", andou);
        browser.emitEventIfBrowserIsVisible ("backupAndamento", juce::var (o));
    }

    void salvarDiagnostico (const juce::var& v)
    {
        auto comTexto = std::make_unique<juce::DynamicObject>();
        for (auto& p : v.getDynamicObject()->getProperties()) comTexto->setProperty (p.name, p.value);
        comTexto->setProperty ("extensao", "txt");
        comTexto->setProperty ("texto", Diagnostico::texto (dados, POWERLOOP_VERSAO, engine.describeDevices(), situacao()));
        salvarArquivo (juce::var (comTexto.release()));
    }

    // um texto em um arquivo: { titulo, nome, extensao, texto }
    void salvarArquivo (const juce::var& v)
    {
        const auto ext = cleanName (v["extensao"].toString());
        escolher (v["titulo"], pastaInicial().getChildFile (cleanName (v["nome"].toString()) + "." + ext), "*." + ext, salvarUm, [this, v, ext] (const juce::Array<juce::File>& r)
        {
            const auto destino = comExtensao (r[0], ext);
            if (destino.replaceWithText (v["texto"].toString())) browser.emitEventIfBrowserIsVisible ("arquivoSalvo", destino.getFileName());
            else aviso ("arquivo-nao-salvou");
        });
    }

    // o texto dos arquivos escolhidos vai para a tela, que confere o conteúdo: { titulo, extensao, para }
    void abrirArquivos (const juce::var& v)
    {
        escolher (v["titulo"], pastaInicial(), "*." + cleanName (v["extensao"].toString()), B::openMode | B::canSelectFiles | B::canSelectMultipleItems, [this, v] (const juce::Array<juce::File>& r)
        {
            juce::Array<juce::var> lista;
            for (auto& f : r)
            {
                auto* a = new juce::DynamicObject();
                a->setProperty ("nome", f.getFileName());
                a->setProperty ("texto", f.getSize() < 4 * 1024 * 1024 ? f.loadFileAsString() : juce::String());
                lista.add (juce::var (a));
            }
            auto* o = new juce::DynamicObject();
            o->setProperty ("para", v["para"]);
            o->setProperty ("arquivos", lista);
            browser.emitEventIfBrowserIsVisible ("arquivosAbertos", juce::var (o));
        });
    }

    // a ficha do loop: o número, que é o mesmo ao salvar por cima e ao renomear, e a hora em que foi salvo
    static juce::var fichaDoLoop (const juce::File& pasta)
    {
        const auto id = juce::JSON::parse (pasta.getChildFile ("projeto.json"))["id"].toString();
        auto* o = new juce::DynamicObject();
        o->setProperty ("id", id.isNotEmpty() ? id : juce::Uuid().toDashedString());
        o->setProperty ("salvo", juce::Time::currentTimeMillis());
        return juce::var (o);
    }

    void sendSincronia() { browser.emitEventIfBrowserIsVisible ("sincronia", engine.descreverSincronia()); }

    void sendDevices()
    {
        browser.emitEventIfBrowserIsVisible ("dispositivos", engine.describeDevices());
    }

    void sendStatus() { browser.emitEventIfBrowserIsVisible ("status", situacao()); }

    juce::var situacao()
    {
        auto s = engine.getStatus();

        auto* obj = new juce::DynamicObject();
        obj->setProperty ("ligado", s.running);
        obj->setProperty ("atrasoMs", s.latencyMs);
        obj->setProperty ("taxa", s.sampleRate);
        obj->setProperty ("buffer", s.bufferSize);
        obj->setProperty ("tipo", s.deviceType);
        obj->setProperty ("entrada", s.inputName);
        obj->setProperty ("saida", s.outputName);
        obj->setProperty ("placa", s.guitarDetected);
        obj->setProperty ("cpu", s.cpu);
        obj->setProperty ("falhas", s.falhas);
        return juce::var (obj);
    }

    void timerCallback() override
    {
        if (! comAparelhos) engine.semAparelho (1600);   // 1/30 s de som, no lugar da placa
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("guitarra", engine.takeGuitarPeak());
        obj->setProperty ("voz", engine.takeMicPeak());
        obj->setProperty ("saida", engine.takeOutputPeak());
        obj->setProperty ("transmissao", engine.transmissao.takePico());
        browser.emitEventIfBrowserIsVisible ("nivel", juce::var (obj));
        engine.groove.service();
        engine.cuidar();
        if (fazendo.isNotEmpty()) { if (ticks % 4 == 0) sendAndamento(); }
        else if (const int g = engine.groove.guardaUmPouco (4.0); g == 1) sendLoopList();
        sendTransport();

        if (engine.afinador.ligado.load() && ticks % 2 == 0)
        {
            const auto a = engine.afinador.analisar();
            auto* af = new juce::DynamicObject();
            af->setProperty ("ok", a.ok);
            af->setProperty ("nota", a.nota);
            af->setProperty ("oitava", a.oitava);
            af->setProperty ("cents", a.cents);
            af->setProperty ("freq", a.freq);
            browser.emitEventIfBrowserIsVisible ("afinador", juce::var (af));
        }

        if (ticks % 4 == 0)
        {
            auto peaks = engine.groove.takePeaks();
            if (peaks.size() > 0)
                browser.emitEventIfBrowserIsVisible ("ondas", peaks);
        }

        if (++ticks % 15 == 0)
            sendStatus();

        if (teste.isNotEmpty())
            andarTeste();
    }

    // Teste do programa de verdade: roda o roteiro na tela e grava o que ele deixar em window.RESULTADO
    void andarTeste()
    {
        if (ticks == 30) browser.evaluateJavascript (teste);
        if (ticks > 30 && ticks % 5 == 0)
            browser.evaluateJavascript ("window.RESULTADO || ''", [this] (juce::WebBrowserComponent::EvaluationResult r)
            {
                const auto* v = r.getResult();
                if ((v == nullptr || v->toString().isEmpty()) && ticks < 30 * 20) return;
                dados.app.getChildFile ("resultado.txt").replaceWithText (v != nullptr && v->toString().isNotEmpty() ? v->toString() : juce::String ("sem resultado"));
                juce::JUCEApplication::getInstance()->systemRequestedQuit();
            });
    }

    const Dados dados;
    const juce::String teste;
    const bool comAparelhos { teste.isEmpty() || teste.startsWith ("// com aparelhos") };
    AudioEngine engine;
    juce::WebBrowserComponent browser { makeOptions() };
    AtalhosGlobais globais;   // depois do browser: para antes dele ao fechar
    int ticks = 0;
    bool sessaoComecou = false, pediuParaFechar = false;
    juce::File pastaEscolhida;                         // a última, nas janelas de abrir e salvar, enquanto o programa está aberto
    std::unique_ptr<juce::FileChooser> seletor;

    juce::String fazendo;                              // "exportar" ou "restaurar", enquanto o backup anda
    double andou = 0;                                  // de 0 a 1. Escrito pela outra thread e só mostrado aqui
    juce::File backupAberto;
    juce::var sessaoDepois;
    juce::ThreadPool fila { juce::ThreadPoolOptions{}.withNumberOfThreads (1) };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};

//==============================================================================
class PowerLoopApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override       { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override    { return POWERLOOP_VERSAO; }
    // só um PowerLoop aberto por vez (o teste interno pode rodar junto)
    bool moreThanOneInstanceAllowed() override             { return getCommandLineParameters().contains ("--teste-"); }

    void initialise (const juce::String& args) override
    {
        if (args.contains ("--teste-som"))   // teste interno: grava em WAV o som dos pedais com uma guitarra simulada
        {
            TesteSom::rodar (juce::File (args.fromFirstOccurrenceOf ("--teste-som", false, false).trim().unquoted()));
            quit();
            return;
        }

        if (args.contains ("--teste-presets"))   // teste interno: só os presets de fábrica, para ajustar os sons
        {
            TestePresets::rodar (juce::File (args.fromFirstOccurrenceOf ("--teste-presets", false, false).trim().unquoted()));
            quit();
            return;
        }

        if (args.contains ("--teste-tela"))   // teste interno: a tela no programa de verdade, com tudo salvo em uma pasta separada (que traz o roteiro.js)
        {
            const juce::File pasta (args.fromFirstOccurrenceOf ("--teste-tela", false, false).trim().unquoted());
            mainWindow.reset (new MainWindow (getApplicationName(), Dados::em (pasta), pasta.getChildFile ("roteiro.js").loadFileAsString()));
            return;
        }

        juce::SystemStats::setApplicationCrashHandler ([] (void* erro) { Registro::caiu (erro); });
        if (args.contains ("--teste-cair"))   // teste interno: cai de propósito, para conferir o registro
        {
            Registro::abrir (juce::File (args.fromFirstOccurrenceOf ("--teste-cair", false, false).trim().unquoted()));
            volatile int* nada = nullptr;
            *nada = 1;
        }

        // O PowerLoop sempre abre pelo launcher (que confere as versões antes).
        // Rodando da pasta do projeto (build) abre direto, pra testar.
        auto eu = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        auto launcher = juce::File::getSpecialLocation (juce::File::windowsLocalAppData)
                            .getChildFile ("PowerLoop").getChildFile ("Launcher").getChildFile ("PowerLoop Launcher.exe");

        if (! args.contains ("--launcher") && ! eu.isAChildOf (juce::File (PEDALEIRA_UI_DIR).getParentDirectory())
            && launcher.existsAsFile() && launcher.startAsProcess())
        {
            quit();
            return;
        }

        mainWindow.reset (new MainWindow (getApplicationName(), Dados::daPessoa(), {}));
    }

    void anotherInstanceStarted (const juce::String&) override
    {
        if (mainWindow != nullptr)
            mainWindow->toFront (true);
    }

    void shutdown() override                                { mainWindow = nullptr; }
    void systemRequestedQuit() override                     { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow (const juce::String& name, Dados dados, const juce::String& roteiro)
            : DocumentWindow (name, juce::Colour (0xff141413), DocumentWindow::allButtons, false),
              teste (roteiro.isNotEmpty()), foraDaTela (teste && ! roteiro.startsWith ("// na tela")), lugar (dados.app.getChildFile ("janela.txt"))
        {
            addToDesktop (getDesktopWindowStyleFlags());
            setUsingNativeTitleBar (true);
            auto* content = new MainComponent (std::move (dados), roteiro);
            setContentOwned (content, true);
            setResizable (true, true);
            setResizeLimits (500, 520, 32768, 32768);
            const auto salvo = lugar.loadFileAsString().trim();
            const bool maximizada = salvo.startsWith ("fs ");
            if (foraDaTela) setTopLeftPosition (-8000, -8000);
            else abrirOndeFechou (maximizada ? salvo.substring (3) : salvo);
            setVisible (true);
            if (maximizada) setFullScreen (true);               // depois de aparecer: assim maximiza na tela em que estava
            barraEscura (getWindowHandle());

            if (content->telaCheiaSalva())
                juce::Desktop::getInstance().setKioskModeComponent (this, false);
        }

        ~MainWindow() override
        {
            if (! foraDaTela) lugar.replaceWithText (getWindowStateAsString());
        }

        // mesmo tamanho, posição e tela da última vez; na primeira, no centro da tela principal
        void abrirOndeFechou (const juce::String& salvo)
        {
            if (restoreWindowStateFromString (salvo)) return;
            const auto* tela = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
            const auto area = tela != nullptr ? tela->userBounds.getSmallestIntegerContainer() : juce::Rectangle<int> (1600, 960);
            centreWithSize (juce::jmin (getWidth(), area.getWidth() - 40), juce::jmin (getHeight(), area.getHeight() - 60));
        }

        // no teste, a janela não pega o teclado de quem está usando o computador
        int getDesktopWindowStyleFlags() const override
        {
            return DocumentWindow::getDesktopWindowStyleFlags() | (teste ? juce::ComponentPeer::windowIgnoresKeyPresses : 0);
        }

        void closeButtonPressed() override
        {
            if (isMinimised()) setMinimised (false);
            if (auto* c = dynamic_cast<MainComponent*> (getContentComponent()); c != nullptr && c->perguntarAntesDeFechar()) return;
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        const bool teste, foraDaTela;
        const juce::File lugar;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (PowerLoopApplication)
