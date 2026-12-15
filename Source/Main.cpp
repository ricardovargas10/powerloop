#include <JuceHeader.h>
#include "BinaryData.h"
#include "AudioEngine.h"
#include "AtalhosGlobais.h"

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

    // Entrega a tela e a fonte para o WebView.
    std::optional<Resource> getResource (const juce::String& url)
    {
        auto path = url.upToFirstOccurrenceOf ("?", false, false).trimCharactersAtStart ("/");

        if (path.isEmpty())
            path = "index.html";

        // Neue Haas Grotesk do Adobe Fonts do Ric (mesma usada na tela de início das lives)
        if (path.startsWith ("fonts/"))
        {
            auto livetype = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                .getChildFile ("Adobe/CoreSync/plugins/livetype/r");
            auto id = path == "fonts/nh-bold" ? "39500" : path == "fonts/nh-reg" ? "39496" : "";

            if (*id != 0)
                return fileResource (livetype.getChildFile (id), "font/otf");

            return std::nullopt;
        }

        // Rodando da pasta do projeto (build), a tela é lida da pasta ui (dá para mexer sem recompilar).
        // A versão instalada pelo launcher usa sempre a tela embutida.
        static const bool modoDev = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                                        .isAChildOf (juce::File (PEDALEIRA_UI_DIR).getParentDirectory());
        auto devFile = juce::File (PEDALEIRA_UI_DIR).getChildFile (path);

        if (modoDev && devFile.existsAsFile())
            return fileResource (devFile, mimeFor (path));

        // Senão, usa a tela embutida no programa
        auto resName = path.removeCharacters ("-").replaceCharacter ('.', '_').replaceCharacter ('/', '_');
        int size = 0;

        if (auto* data = BinaryData::getNamedResource (resName.toRawUTF8(), size))
        {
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
    MainComponent()
    {
        engine.onDevicesChanged = [this] { sendDevices(); sendStatus(); };
        migrarPastasAntigas();
        engine.start (appFolder());

        addAndMakeVisible (browser);
        browser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

        setSize (1600, 960);
        startTimerHz (30);
    }

    ~MainComponent() override
    {
        stopTimer();
        engine.stop();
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
                                         .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                                                  .getChildFile ("PowerLoop"))
                                         .withBackgroundColour (juce::Colour (0xff0d0e10))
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

        if (action == "volume")             engine.setMasterVolume ((float) (double) value / 100.0f);
        else if (action == "guitarra")      engine.chooseGuitarInput (value.toString());
        else if (action == "voz")           engine.chooseVoiceInput (value.toString());
        else if (action == "saida")         engine.chooseOutput (value.toString());
        else if (action == "chamada")       engine.chooseCallOutput (value.toString());
        else if (action == "modo")          engine.chooseDeviceType (value.toString());
        else if (action == "buffer")        engine.chooseBufferSize ((int) value);
        else if (handleGroove (action, value)) {}
        else if (action == "param")         engine.setParam (v["valor"]["id"].toString(), (float) (double) v["valor"]["v"]);
        else if (action == "configAudio")   openAudioSettings();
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
        else if (action == "telaCheia")     setTelaCheia (value.isBool() ? (bool) value : ! telaCheiaAgora());
    }

    // bateria, loop station, loops salvos e dados guardados
    bool handleGroove (const juce::String& action, const juce::var& value)
    {
        auto& g = engine.groove;
        const int id = (int) value["id"];

        if (action == "bateria.bpm")            { g.setBpm ((float) (double) value); engine.setParam ("bpm", g.getBpm()); }
        else if (action == "bateria.modo")      g.setMode ((int) value);
        else if (action == "instrumento")       g.setInstrumentoAtual ((int) value);
        else if (action == "bateria.volume")    g.setDrumVolume ((float) (double) value);
        else if (action == "bateria.padrao")    { for (int i = 0; i < 3; ++i) g.setPattern (i, (int) value[i]); }
        else if (action == "bateria.virada")    g.requestFill();
        else if (action == "bateria.tocar")     g.setDrums (! g.drumsRunning());
        else if (action == "loop.contagem")     g.setCountIn ((bool) value);
        else if (action == "loop.sincronizar")  g.setSincronizar ((bool) value);
        else if (action == "loop.pararTudo")    g.stopAll();
        else if (action == "loop.tocarTudo")    g.playAll();
        else if (action == "loop.desfazer")
        {
            if (! g.undo()) aviso ("Não há nada para desfazer");
        }
        else if (action == "loop.reiniciar")    g.reset();
        else if (action == "faixa.nova")        g.addTrack (id);
        else if (action == "faixa.remover")     g.hideTrack (id, true);
        else if (action == "faixa.restaurar")   g.hideTrack (id, false);
        else if (action == "faixa.descartar")   g.discardTrack (id);
        else if (action == "faixa.rec")         g.pressRec (id);
        else if (action == "faixa.play")        g.pressPlay (id);
        else if (action == "faixa.mudo")        g.setMuted (id, (bool) value["v"]);
        else if (action == "faixa.vol")         g.setTrackVolume (id, (float) (double) value["v"]);
        else if (action == "faixa.apagar")      g.clearTrack (id);
        else if (action == "faixa.corte")       g.setTrim (id, (double) value["ini"], (double) value["fim"]);
        else if (action == "faixa.corteAuto")   g.autoTrim (id);
        else if (action == "faixa.aparar")      g.setAparos (id, value["regioes"]);
        else if (action == "faixa.prepararCorte") g.prepararCorte (id);
        else if (action == "faixa.posicao")     g.setPosicao (id, (double) value["pos"]);
        else if (action == "faixa.instrumento") g.setInstrument (id, (int) value["v"]);
        else if (action == "faixa.detalhe")     g.pedirDetalhe (id, (double) value["de"], (double) value["ate"]);
        else if (action == "loop.lista")        sendLoopList();
        else if (action == "loop.salvar")
        {
            const auto name = cleanName (value["nome"].toString());
            if (name.isEmpty()) { aviso ("Dê um nome ao loop"); return true; }
            auto folder = loopsFolder().getChildFile (name);
            if (folder.exists() && ! (bool) value["sobrescrever"]) { aviso ("Já existe um loop com este nome"); return true; }

            if (g.saveProject (folder, value["faixas"], value["extra"]))
            {
                auto* o = new juce::DynamicObject();
                o->setProperty ("nome", name);
                browser.emitEventIfBrowserIsVisible ("loopSalvo", juce::var (o));
            }
            else aviso ("Não foi possível salvar o loop");
            sendLoopList();
        }
        else if (action == "loop.abrir")
        {
            auto res = g.loadProject (loopsFolder().getChildFile (value["nome"].toString()), (int) value["primeiroId"]);
            if (res.isObject())
            {
                res.getDynamicObject()->setProperty ("nome", value["nome"]);
                browser.emitEventIfBrowserIsVisible ("loopAberto", res);
            }
            else aviso ("Não foi possível abrir este loop");
        }
        else if (action == "loop.renomear")
        {
            auto from = loopsFolder().getChildFile (value["de"].toString());
            const auto name = cleanName (value["para"].toString());
            auto to = loopsFolder().getChildFile (name);
            if (name.isEmpty())        aviso ("Dê um nome ao loop");
            else if (to.exists())      aviso ("Já existe um loop com este nome");
            else if (! from.moveFileTo (to)) aviso ("Não foi possível renomear o loop");
            sendLoopList();
        }
        else if (action == "loop.excluir")
        {
            auto folder = loopsFolder().getChildFile (value["nome"].toString());
            if (folder.isDirectory() && folder.isAChildOf (loopsFolder()))
                if (! folder.moveToTrash()) aviso ("Não foi possível excluir o loop");
            sendLoopList();
        }
        else if (action == "dados.salvar")
        {
            auto key = cleanName (value["chave"].toString());
            if (key.isNotEmpty())
                dataFolder().getChildFile (key + ".json").replaceWithText (value["valor"].toString());
            return true;
        }
        else return false;

        sendTransport();
        return true;
    }

    void aviso (const char* utf8)
    {
        browser.emitEventIfBrowserIsVisible ("aviso", juce::String::fromUTF8 (utf8));
    }

    static juce::String cleanName (const juce::String& s)
    {
        return juce::File::createLegalFileName (s.trim()).trim().substring (0, 80);
    }

public:
    static juce::File appFolder()   { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PowerLoop"); }
    static juce::File dataFolder()  { auto f = appFolder().getChildFile ("dados"); f.createDirectory(); return f; }
    static juce::File loopsFolder()
    {
        auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("PowerLoop").getChildFile ("Loops");
        f.createDirectory();
        return f;
    }

    // O app se chamava "Pedaleira do Ric": copia o que já estava salvo (as pastas antigas ficam como estão)
    static void migrarPastasAntigas()
    {
        auto velhaApp = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PedaleiraDoRic");
        if (! appFolder().exists() && velhaApp.isDirectory())
            velhaApp.copyDirectoryTo (appFolder());

        auto novaLoops = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("PowerLoop").getChildFile ("Loops");
        auto velhaLoops = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Pedaleira do Ric").getChildFile ("Loops");
        if (! novaLoops.exists() && velhaLoops.isDirectory())
            velhaLoops.copyDirectoryTo (novaLoops);
    }

    // ----- tela cheia -----
    static juce::File windowFile()  { return appFolder().getChildFile ("tela-cheia.txt"); }
    static bool telaCheiaSalva()     { return windowFile().loadFileAsString().trim() == "1"; }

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
        for (auto& dir : loopsFolder().findChildFiles (juce::File::findDirectories, false))
        {
            auto json = dir.getChildFile ("projeto.json");
            if (! json.existsAsFile()) continue;
            auto p = juce::JSON::parse (json);
            int withAudio = 0;
            for (int i = 0; i < p["faixas"].size(); ++i)
                if (p["faixas"][i]["arquivo"].toString().isNotEmpty()) ++withAudio;

            auto* o = new juce::DynamicObject();
            o->setProperty ("nome", dir.getFileName());
            o->setProperty ("data", json.getLastModificationTime().toMilliseconds());
            o->setProperty ("faixas", withAudio);
            list.add (juce::var (o));
        }

        auto* o = new juce::DynamicObject();
        o->setProperty ("lista", list);
        o->setProperty ("pasta", loopsFolder().getFullPathName());
        browser.emitEventIfBrowserIsVisible ("loops", juce::var (o));
    }

    void sendStoredData()
    {
        auto* o = new juce::DynamicObject();
        for (auto& f : dataFolder().findChildFiles (juce::File::findFiles, false, "*.json"))
            o->setProperty (f.getFileNameWithoutExtension(), f.loadFileAsString());
        browser.emitEventIfBrowserIsVisible ("dados", juce::var (o));
    }

    void sendTransport()
    {
        browser.emitEventIfBrowserIsVisible ("transporte", engine.groove.describe());
    }

    void openAudioSettings()
    {
        auto* selector = new juce::AudioDeviceSelectorComponent (engine.deviceManager,
                                                                 1, 2,    // entradas
                                                                 2, 2,    // saídas
                                                                 false, false, false, false);
        selector->setSize (560, 440);

        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (selector);
        o.dialogTitle = juce::String::fromUTF8 ("Configurar áudio");
        o.dialogBackgroundColour = juce::Colour (0xff1b1d21);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = false;
        o.componentToCentreAround = this;
        o.launchAsync();
    }

    void sendDevices()
    {
        browser.emitEventIfBrowserIsVisible ("dispositivos", engine.describeDevices());
    }

    void sendStatus()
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

        browser.emitEventIfBrowserIsVisible ("status", juce::var (obj));
    }

    void timerCallback() override
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("guitarra", engine.takeGuitarPeak());
        obj->setProperty ("voz", engine.takeMicPeak());
        obj->setProperty ("saida", engine.takeOutputPeak());
        browser.emitEventIfBrowserIsVisible ("nivel", juce::var (obj));
        engine.groove.service();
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
    }

    AudioEngine engine;
    juce::WebBrowserComponent browser { makeOptions() };
    AtalhosGlobais globais;   // depois do browser: para antes dele ao fechar
    int ticks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};

//==============================================================================
class PowerLoopApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override       { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override    { return POWERLOOP_VERSAO; }
    // só um PowerLoop aberto por vez (o teste interno pode rodar junto)
    bool moreThanOneInstanceAllowed() override             { return getCommandLineParameters().contains ("--teste-som"); }

    void initialise (const juce::String& args) override
    {
        if (args.contains ("--teste-som"))   // teste interno: grava em WAV o som dos pedais com uma guitarra simulada
        {
            runSoundTest (juce::File (args.fromFirstOccurrenceOf ("--teste-som", false, false).trim().unquoted()));
            quit();
            return;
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

        mainWindow.reset (new MainWindow (getApplicationName()));
    }

    void anotherInstanceStarted (const juce::String&) override
    {
        if (mainWindow != nullptr)
            mainWindow->toFront (true);
    }

    static void runSoundTest (const juce::File& folder)
    {
        folder.createDirectory();
        const double fs = 48000;
        const int n = (int) (fs * 4), block = 480;

        // corda pluck (Karplus-Strong) tocando um acorde Mi e uma nota grave, nível de guitarra sem interface
        std::vector<float> dry ((size_t) n, 0.0f);
        juce::Random rnd (7);
        auto pluck = [&] (double freq, int at, float amp)
        {
            const int len = (int) (fs / freq);
            std::vector<float> line ((size_t) len);
            for (auto& x : line) x = rnd.nextFloat() * 2 - 1;
            int k = 0;
            for (int i = at; i < n; ++i)
            {
                const float y = 0.5f * (line[(size_t) k] + line[(size_t) ((k + 1) % len)]) * 0.996f;
                line[(size_t) k] = y; k = (k + 1) % len;
                dry[(size_t) i] += y * amp;
            }
        };
        for (double f : { 82.4, 123.5, 164.8, 207.7, 246.9, 329.6 }) pluck (f, 0, 0.04f);
        pluck (110.0, (int) (fs * 2), 0.12f);
        for (int i = 0; i < n; ++i) dry[(size_t) i] += (rnd.nextFloat() * 2 - 1) * 0.0004f;   // chiado da entrada

        struct Case { const char* name; std::vector<std::pair<const char*, float>> set; };
        std::vector<Case> cases = {
            { "1-padrao", {} },
            { "2-limpo-sem-pedais", { { "amp.canal", 0 }, { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 } } },
            { "3-distorcido-max", { { "amp.canal", 2 }, { "amp.ganho", 100 }, { "dist.drive", 100 }, { "delay.rep", 100 }, { "rev.tamanho", 100 }, { "rev.mix", 100 } } },
            { "4-baixo", { { "modo.baixo", 1 }, { "dist.on", 0 } } },
            { "6-crunch-sem-pedais", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 } } },
            { "7-distorcido-sem-pedais", { { "amp.canal", 2 }, { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 } } },
            { "5-tudo-desligado", { { "amp.on", 0 }, { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "gate.on", 0 } } },
            // pedais novos (0.2.1), sozinhos com o amp limpo
            { "p1-wah-automatico", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "wah.on", 1 } } },
            { "p2-wah-parado", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "wah.on", 1 }, { "wah.modo", 1 }, { "wah.posicao", 70 } } },
            { "p3-compressor", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "comp.on", 1 } } },
            { "p4-fuzz", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "fuzz.on", 1 } } },
            { "p5-distorcao-solo", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "solo.on", 1 } } },
            { "p6-distorcao-solo-chave-solo", { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 }, { "solo.on", 1 }, { "solo.modo", 1 } } },
            { "p7-tudo-junto-no-max", { { "wah.on", 1 }, { "wah.intens", 100 }, { "comp.on", 1 }, { "comp.sust", 100 }, { "fuzz.on", 1 }, { "fuzz.sust", 100 }, { "solo.on", 1 }, { "solo.drive", 100 }, { "solo.modo", 1 } } },
        };
        juce::String logPedais;

        for (auto& c : cases)
        {
            auto chain = std::make_unique<GuitarChain>();
            for (auto& [id, v] : c.set) chain->setParam (GuitarChain::paramIndex (id), v);
            chain->prepare (fs, 1024);

            juce::AudioBuffer<float> out (2, n);
            for (int s = 0; s < n; s += block)
                chain->process (dry.data() + s, out.getWritePointer (0, s), out.getWritePointer (1, s), juce::jmin (block, n - s));

            bool finito = true;
            for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) if (! std::isfinite (out.getSample (ch, i))) finito = false;
            logPedais << c.name << ": pico=" << out.getMagnitude (0, 0, n) << " rms=" << out.getRMSLevel (0, 0, n) << (finito ? "" : " NAN!") << "\n";

            auto file = folder.getChildFile (juce::String (c.name) + ".wav");
            file.deleteFile();
            juce::WavAudioFormat wav;
            if (auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), fs, 2, 32, {}, 0)))
                {
                    stream.release();
                    w->writeFromAudioSampleBuffer (out, 0, n);
                }
        }

        folder.getChildFile ("13-pedais.txt").replaceWithText (logPedais);

        // loop station: grava 2 s (Rec → Rec) e confere se volta igual, recomeçando sozinho
        {
            auto g = std::make_unique<Groove>();
            g->prepare (fs, 960);
            g->addTrack (1);
            g->pressRec (1);

            const int total = (int) (fs * 6), recLen = (int) (fs * 2);
            juce::AudioBuffer<float> out (2, total);
            out.clear();
            for (int i = 0; i < recLen + 960 && i < n; ++i)
                out.setSample (0, i, dry[(size_t) i]), out.setSample (1, i, dry[(size_t) i]);

            for (int s = 0; s < total; s += block)
            {
                if (s == recLen) g->pressRec (1);    // termina a gravação: vira loop de 2 s
                g->service();
                g->process (out.getWritePointer (0, s), out.getWritePointer (1, s), nullptr, nullptr, juce::jmin (block, total - s));
            }

            auto file = folder.getChildFile ("8-loop-livre.wav");
            file.deleteFile();
            juce::WavAudioFormat wav;
            if (auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), fs, 2, 32, {}, 0)))
                {
                    stream.release();
                    w->writeFromAudioSampleBuffer (out, 0, total);
                }

            // salva e abre de novo
            auto proj = folder.getChildFile ("loop-teste");
            juce::Array<juce::var> fx;
            auto* f1 = new juce::DynamicObject(); f1->setProperty ("id", 1); f1->setProperty ("nome", "Base"); f1->setProperty ("vol", 80); f1->setProperty ("mudo", false);
            fx.add (juce::var (f1));
            const bool saved = g->saveProject (proj, fx, {});
            auto g2 = std::make_unique<Groove>();
            g2->prepare (fs, 960);
            auto res = g2->loadProject (proj, 10);
            folder.getChildFile ("8-loop-salvo.txt").replaceWithText (juce::String (saved ? "salvou " : "nao salvou ") + juce::JSON::toString (res, true));
        }

        // corte do silêncio: 1 s de chiado, 1 s de som, 1 s de chiado → a faixa tem que ficar com ~1 s
        {
            auto g = std::make_unique<Groove>();
            g->prepare (fs, 960);
            g->addTrack (1);
            g->pressRec (1);
            const int total = (int) (fs * 3);
            juce::AudioBuffer<float> io (2, block);
            juce::String log;
            for (int s = 0; s < total + (int) fs; s += block)
            {
                if (s == total) g->pressRec (1);
                for (int i = 0; i < block; ++i)
                {
                    const int k = s + i;
                    float x = (rnd.nextFloat() * 2 - 1) * 0.0004f;
                    if (k >= (int) fs && k < 2 * (int) fs) x += dry[(size_t) (k - (int) fs)] * 2.0f;
                    io.setSample (0, i, x); io.setSample (1, i, x);
                }
                g->service();
                g->process (io.getWritePointer (0), io.getWritePointer (1), nullptr, nullptr, block);
            }
            auto dur = [&g] { return (double) g->describe()["faixas"][0]["dur"]; };
            auto ondas = g->takePeaks();
            log << "auto: dur=" << dur() << " ini=" << (double) ondas[0]["ini"] << " fim=" << (double) ondas[0]["fim"] << " total=" << (double) ondas[0]["total"] << "\n";
            g->setTrim (1, 0.0, 1.0);   log << "inteiro: dur=" << dur() << "\n";
            // trecho tirado do meio (0.2.8)
            auto regioes = [] (std::initializer_list<std::pair<double, double>> l)
            { juce::Array<juce::var> r; for (auto& [a, b] : l) r.add (juce::Array<juce::var> { a, b }); return juce::var (r); };
            g->setAparos (1, regioes ({ { 0.4, 0.6 } }));   log << "aparar 0.4-0.6: dur=" << dur() << " (esperado " << 3.02 * 0.8 << ")\n";
            g->setAparos (1, regioes ({ { 0.7, 0.8 }, { 0.2, 0.3 }, { 0.4, 0.6 } }));   log << "aparar 3 regioes: dur=" << dur() << " (esperado " << 3.02 * 0.6 << ")\n";
            g->setAparos (1, regioes ({ { 0.2, 0.45 }, { 0.4, 0.6 } }));   log << "regioes que se encostam viram uma: dur=" << dur() << " (esperado " << 3.02 * 0.6 << ")\n";
            {
                juce::AudioBuffer<float> io2 (2, block);
                float pico = 0;
                for (int s = 0; s < (int) (3 * fs); s += block)
                {
                    io2.clear(); g->service();
                    g->process (io2.getWritePointer (0), io2.getWritePointer (1), nullptr, nullptr, block);
                    pico = juce::jmax (pico, io2.getMagnitude (0, block));
                }
                log << "tocou com as regioes aparadas: pico=" << pico << (std::isfinite (pico) ? "" : " NAN!") << "\n";
            }
            g->setTrim (1, 0.0, 0.5);   log << "fim do corte dentro da regiao: dur=" << dur() << " (esperado " << 3.02 * 0.2 << ")\n";
            g->setTrim (1, 0.0, 1.0);
            g->setAparos (1, regioes ({}));   log << "restaurar tudo: dur=" << dur() << "\n";
            g->setAparos (1, regioes ({ { 0.01, 0.99 } }));   log << "regiao grande demais (nao aplica): dur=" << dur() << "\n";
            g->setTrim (1, 0.5, 0.52);  log << "minimo: dur=" << dur() << "\n";
            g->autoTrim (1);            log << "volta auto: dur=" << dur() << "\n";
            // marcador de tempo (0.2.9-1): tocando pula para lá; parada, o próximo Play começa dali
            {
                g->setTrim (1, 0.0, 1.0);
                juce::AudioBuffer<float> io3 (2, block);
                auto rodar = [&] (int blocos) { float maior = 0, ant = 0;
                    for (int b = 0; b < blocos; ++b) { io3.clear(); g->service(); g->process (io3.getWritePointer (0), io3.getWritePointer (1), nullptr, nullptr, block);
                        for (int i = 0; i < block; ++i) { const float v = io3.getSample (0, i); maior = juce::jmax (maior, std::abs (v - ant)); ant = v; } }
                    return maior; };
                auto pos = [&g] { return (double) g->describe()["faixas"][0]["pos"]; };
                auto estado = [&g] { return g->describe()["faixas"][0]["estado"].toString(); };
                rodar (10);
                log << "marcador: estado=" << estado() << " pos antes=" << pos();
                g->setPosicao (1, 0.5); rodar (2);
                log << " | tocando, pulou para 0.5: pos=" << pos() << " (esperado ~" << 0.5 + 2.0 * block / fs / 3.02 << ")";
                g->pressPlay (1); rodar (20);
                g->setPosicao (1, 0.25);
                log << " | parada em 0.25: pos=" << pos() << " estado=" << estado();
                g->pressPlay (1); rodar (1);
                log << " | Play saiu de: pos=" << pos() << " (esperado ~" << 0.25 + (double) block / fs / 3.02 << ")";
                g->pressPlay (1); rodar (20); g->pressPlay (1); rodar (1);
                log << " | Play sem mover o marcador: pos=" << pos() << " (comeco)\n";
            }
            folder.getChildFile ("9-corte.txt").replaceWithText (log);
        }

        auto salvarWav = [&folder, fs] (const juce::String& nome, const juce::AudioBuffer<float>& buf)
        {
            auto f = folder.getChildFile (nome);
            f.deleteFile();
            juce::WavAudioFormat wav;
            if (auto stream = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), fs, (unsigned int) buf.getNumChannels(), 32, {}, 0)))
                {
                    stream.release();
                    w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
                }
        };

        // voz: uma "fala" sintética (vogais com sílabas) passando pelo canal de voz em vários jeitos
        {
            const int nv = (int) (fs * 3);
            std::vector<float> fala ((size_t) nv, 0.0f);
            double ph = 0;
            efx::Biquad f1, f2;
            f1.peak (fs, 700, 4, 12); f2.peak (fs, 1200, 4, 9);
            for (int i = 0; i < nv; ++i)
            {
                const double tsec = i / fs;
                const double f0 = 140 + 15 * std::sin (2 * juce::MathConstants<double>::pi * 0.7 * tsec);
                ph += f0 / fs; if (ph >= 1) ph -= 1;
                const float silaba = (float) juce::jmax (0.0, std::sin (juce::MathConstants<double>::pi * 3.0 * tsec));   // 3 sílabas por segundo
                const float x = (float) (ph * 2 - 1) * 0.08f * silaba;
                fala[(size_t) i] = f2.process (f1.process (x)) * 0.5f + (rnd.nextFloat() * 2 - 1) * 0.001f;
            }

            struct CasoVoz { const char* nome; std::vector<std::pair<const char*, float>> set; };
            std::vector<CasoVoz> casos = {
                { "v1-padrao", {} },
                { "v2-radio", { { "voz.zoeira", 1 } } },
                { "v3-megafone", { { "voz.zoeira", 2 } } },
                { "v4-robo", { { "voz.zoeira", 3 } } },
                { "v5-grossa", { { "voz.zoeira", 4 } } },
                { "v6-fina", { { "voz.zoeira", 5 } } },
                { "v7-harmonia-5a", { { "voz.harmonia", 2 } } },
                { "v8-tudo-no-max", { { "voz.harmonia", 3 }, { "voz.reverb", 100 }, { "voz.eco", 100 }, { "voz.dobra", 100 }, { "voz.compressor", 100 }, { "voz.limpeza", 100 } } },
                { "v9-efeitos-desligados", { { "voz.on", 0 } } },
                { "v10-mudo", { { "voz.mudo", 1 } } },
            };
            juce::String log;
            for (auto& c : casos)
            {
                auto vz = std::make_unique<VozChain>();
                for (auto& [id, v] : c.set) vz->setParam (VozChain::paramIndex (id), v);
                vz->prepare (fs, 1024);
                juce::AudioBuffer<float> out (2, nv);
                for (int s0 = 0; s0 < nv; s0 += block)
                    vz->process (fala.data() + s0, out.getWritePointer (0, s0), out.getWritePointer (1, s0), juce::jmin (block, nv - s0));
                bool ok = true;
                for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < nv; ++i) if (! std::isfinite (out.getSample (ch, i))) ok = false;
                log << c.nome << ": pico=" << out.getMagnitude (0, nv) << " rms=" << out.getRMSLevel (0, 0, nv) << (ok ? "" : " NAN!") << "\n";
                salvarWav (juce::String (c.nome) + ".wav", out);
            }
            juce::AudioBuffer<float> seca (1, nv);
            seca.copyFrom (0, 0, fala.data(), nv);
            log << "fala seca: pico=" << seca.getMagnitude (0, nv) << " rms=" << seca.getRMSLevel (0, 0, nv) << "\n";
            salvarWav ("v0-fala-seca.wav", seca);

            auto vio = std::make_unique<ViolaoChain>();
            vio->prepare (fs);
            juce::AudioBuffer<float> outV (2, n);
            for (int s0 = 0; s0 < n; s0 += block)
                vio->process (dry.data() + s0, outV.getWritePointer (0, s0), outV.getWritePointer (1, s0), juce::jmin (block, n - s0));
            log << "violao: pico=" << outV.getMagnitude (0, n) << "\n";
            salvarWav ("v11-violao.wav", outV);
            folder.getChildFile ("10-voz.txt").replaceWithText (log);
        }

        // ponte entre aparelhos: quem escreve está 0,3% mais rápido (e depois mais lento); não pode estourar nem picotar
        {
            juce::String log;
            // relógio simulado: quem escreve manda blocos (de 480 ou 512) no ritmo dele; quem lê pede 480 a cada 10 ms
            struct Caso { double drift; int bloco; };
            for (auto [drift, bloco] : { Caso { 1.003, 480 }, Caso { 0.997, 480 }, Caso { 1.0005, 512 }, Caso { 0.9995, 441 }, Caso { 1.0, 480 } })
            {
                Ponte pt;
                pt.reiniciar (bloco + 480, fs);
                double faseW = 0, tW = 0;
                std::vector<float> wbuf (2048), rl (480), rr (480), saida;
                saida.reserve ((size_t) (fs * 60));
                for (int tick = 1; tick <= (int) (fs * 60 / 480); ++tick)
                {
                    const double agora = tick * 480 / fs * 1000.0;   // ms
                    while (tW + bloco / drift / fs * 1000.0 <= agora)
                    {
                        tW += bloco / drift / fs * 1000.0;
                        for (int i = 0; i < bloco; ++i) { wbuf[(size_t) i] = (float) std::sin (faseW); faseW += 2 * juce::MathConstants<double>::pi * 440.0 / (fs * drift); }
                        pt.escrever (wbuf.data(), wbuf.data(), bloco, tW);
                    }
                    pt.ler (rl.data(), rr.data(), 480, agora);
                    saida.insert (saida.end(), rl.begin(), rl.end());
                }
                // pulos: segunda diferença grande (um seno de 440 Hz tem no máximo ~0,0033)
                int pulos = 0, zerados = 0;
                const size_t ini = (size_t) (fs * 5);   // depois de assentar
                for (size_t i = ini; i < saida.size(); ++i)
                {
                    if (std::abs (saida[i] - 2 * saida[i - 1] + saida[i - 2]) > 0.02f) ++pulos;
                    if (saida[i] == 0.0f && saida[i - 1] == 0.0f) ++zerados;
                }
                log << "ritmo " << drift << " bloco " << bloco << ": pulos=" << pulos << " silencios=" << zerados << "\n";
            }
            folder.getChildFile ("11-ponte.txt").replaceWithText (log);
        }

        // faixa de voz: grava o microfone, não a guitarra
        {
            auto g = std::make_unique<Groove>();
            g->prepare (fs, 960);
            g->addTrack (1);
            g->setInstrument (1, 3);
            g->pressRec (1);
            const int total = (int) (fs * 2);
            juce::AudioBuffer<float> io (2, block), mic (2, block);
            double fase = 0;
            float picoPlay = 0, picoGuit = 0;
            for (int s0 = 0; s0 < total + (int) fs; s0 += block)
            {
                if (s0 == total) g->pressRec (1);
                for (int i = 0; i < block; ++i)
                {
                    const float m = (float) std::sin (fase) * 0.3f; fase += 2 * juce::MathConstants<double>::pi * 300.0 / fs;
                    const bool gravando = s0 < total;
                    mic.setSample (0, i, gravando ? m : 0.0f); mic.setSample (1, i, gravando ? m : 0.0f);
                    const float gt = gravando ? dry[(size_t) ((s0 + i) % n)] : 0.0f;
                    io.setSample (0, i, gt); io.setSample (1, i, gt);
                }
                g->service();
                g->process (io.getWritePointer (0), io.getWritePointer (1), mic.getReadPointer (0), mic.getReadPointer (1), block);
                if (s0 >= total + 4800) picoPlay = juce::jmax (picoPlay, io.getMagnitude (0, block));
                if (s0 < total) picoGuit = juce::jmax (picoGuit, std::abs (dry[(size_t) (s0 % n)]));
            }
            juce::String txt = "instrumento=" + juce::String ((int) g->describe()["faixas"][0]["instrumento"])
                + " pico tocando=" + juce::String (picoPlay) + " (microfone 0.3)\n";

            // escolha lá de cima (tocar sem gravar): baixo vale na hora e a faixa nova já vem como baixo
            g->setInstrumentoAtual (1);
            txt << "cima=baixo -> atual=" << g->instrumentoAtual();
            g->addTrack (2);
            txt << " faixa nova=" << (int) g->describe()["faixas"][1]["instrumento"];
            g->setInstrument (1, 3);
            txt << " | faixa de voz escolhida -> atual=" << g->instrumentoAtual();
            g->setInstrumentoAtual (2);
            g->pressRec (1);
            txt << " | violao + gravar voz -> atual=" << g->instrumentoAtual() << "\n";
            folder.getChildFile ("12-faixa-voz.txt").replaceWithText (txt);
        }

        // sincronia (0.2.10): base de 200 blocos; faixa 2 entra 0,8 s depois do Rec e toca 1 volta; tem que repetir no mesmo ponto
        {
            auto g = std::make_unique<Groove>();
            g->prepare (fs, 960);
            for (int id = 1; id <= 3; ++id) g->addTrack (id);
            juce::AudioBuffer<float> io (2, block);
            juce::String log;
            int64_t agora = 0;
            const int W1 = 200 * block, lat = 960;
            auto rodar = [&] (int amostras, std::function<float (int64_t)> entrada, std::vector<float>* saida)
            {
                for (int s = 0; s < amostras; s += block)
                {
                    for (int i = 0; i < block; ++i) { const float x = entrada ? entrada (agora + i) : 0.0f; io.setSample (0, i, x); io.setSample (1, i, x); }
                    g->service();
                    g->process (io.getWritePointer (0), io.getWritePointer (1), nullptr, nullptr, block);
                    if (saida != nullptr) for (int i = 0; i < block; ++i) saida->push_back (io.getSample (0, i));
                    agora += block;
                }
            };
            auto seno = [&fs] (int64_t t, double hz) { return (float) (0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * hz * (double) t / fs)); };
            auto faixa = [&g] (int i, const char* p) { return g->describe()["faixas"][i][p]; };
            // base: 220 Hz o tempo todo (o que chega tem o atraso "lat")
            const int64_t P1 = agora;
            g->pressRec (1);
            rodar (W1, [&] (int64_t t) { return t >= P1 ? seno (t, 220) : 0.0f; }, nullptr);
            g->pressRec (1);
            const int64_t B = agora;   // relógio = 0 aqui
            rodar (lat, [&] (int64_t t) { return seno (t, 220); }, nullptr);
            const double L = (double) faixa (0, "dur");
            log << "base: dur=" << L << " s (esperado " << W1 / fs << ") sinc=" << faixa (0, "sinc").toString() << "\n";
            // faixa 2: Rec, 0,8 s de silêncio, 1 volta de 880 Hz, para 0,1 s depois
            rodar (14 * block, nullptr, nullptr);
            const int64_t P2 = agora, D0 = (int64_t) (0.8 * fs);
            g->pressRec (2);
            auto entrada2 = [&] (int64_t t) { const int64_t tp = t - lat; return tp >= P2 + D0 && tp < P2 + D0 + (int64_t) (0.6 * W1) ? seno (t, 880) : 0.0f; };   // 60% da volta: sobra silêncio pra medir
            rodar ((int) (D0 + W1 + (int64_t) (0.1 * fs)), entrada2, nullptr);
            g->pressRec (2);
            rodar (2 * lat, entrada2, nullptr);
            const int64_t fase = (P2 + D0 - B) % W1;
            log << "faixa 2: dur=" << (double) faixa (1, "dur") << " s sinc=" << faixa (1, "sinc").toString() << " base agora sinc=" << faixa (0, "sinc").toString()
                << " | entrada esperada na volta: " << fase / fs << " s\n";
            // só a faixa 2 tocando (base muda): mede onde o som começa em cada volta
            auto inicios = [&] (int64_t zero, int voltas)
            {
                std::vector<float> out;
                const int64_t t0 = agora;
                rodar (voltas * W1, nullptr, &out);
                juce::String r;
                int quieto = 99999;
                for (size_t i = 0; i < out.size(); ++i)
                {
                    if (std::abs (out[i]) > 0.1f) { if (quieto > (int) (0.2 * fs)) r << juce::String ((double) (((t0 + (int64_t) i - zero) % W1 + W1) % W1) / fs, 3) << " "; quieto = 0; }
                    else ++quieto;
                }
                return r;
            };
            g->setMuted (1, true);
            log << "entradas da faixa 2 (s na volta): " << inicios (B, 3) << "\n";
            g->setTrim (1, 0.1, 0.9);
            log << "corte na base sem preparar (nao aplica): dur=" << (double) faixa (0, "dur") << "\n";
            g->prepararCorte (1); g->setTrim (1, 0.1, 0.9);
            log << "corte na base com faixa presa (silencia): dur=" << (double) faixa (0, "dur") << " sinc=" << faixa (0, "sinc").toString() << "\n";
            g->autoTrim (1);
            g->stopAll(); rodar (20 * block, nullptr, nullptr);
            g->playAll(); const int64_t P3 = agora;
            log << "parar tudo e tocar faixas: " << inicios (P3, 2) << "\n";
            g->pressPlay (2); rodar (30 * block, nullptr, nullptr); g->pressPlay (2);
            log << "play na faixa 2 no meio da volta: " << inicios (P3, 2) << "\n";
            const int antes = ((int) ((double) faixa (0, "pos") * W1) - (int) ((double) faixa (1, "pos") * W1) + W1) % W1;
            g->setPosicao (2, 0.5); rodar (4 * block, nullptr, nullptr);
            const int depois = ((int) ((double) faixa (0, "pos") * W1) - (int) ((double) faixa (1, "pos") * W1) + W1) % W1;
            log << "marcador movido: distancia base-faixa 2 antes=" << antes << " depois=" << depois << " | entradas: " << inicios (P3, 1) << "(muda o zero)\n";
            // faixa 3: som de 2 voltas → 2 voltas
            const int64_t P4 = agora;
            g->pressRec (3);
            auto entrada3 = [&] (int64_t t) { const int64_t tp = t - lat; return tp >= P4 + 4800 && tp < P4 + 4800 + 2 * W1 ? seno (t, 440) : 0.0f; };
            rodar (2 * W1 + 9600, entrada3, nullptr);
            g->pressRec (3);
            log << "faixa 3 (2 voltas de som): dur=" << (double) faixa (2, "dur") << " s (esperado " << 2.0 * W1 / fs << ")\n";
            g->setSincronizar (false);
            g->addTrack (4); g->pressRec (4); rodar (50 * block, [&] (int64_t t) { return seno (t, 330); }, nullptr); g->pressRec (4);
            log << "independentes: faixa 4 dur=" << (double) faixa (3, "dur") << " sinc=" << faixa (3, "sinc").toString() << "\n";
            // base com pausa no fim: a volta vai até o Rec final (não corta o silêncio do fim)
            {
                auto g2 = std::make_unique<Groove>();
                g2->prepare (fs, 960); g2->addTrack (1);
                juce::AudioBuffer<float> io2 (2, block);
                auto rodar2 = [&] (int blocos, int comSom) { for (int b = 0; b < blocos; ++b) {
                    for (int i = 0; i < block; ++i) { const float x = b < comSom ? seno ((int64_t) (b * block + i), 220) : 0.0f; io2.setSample (0, i, x); io2.setSample (1, i, x); }
                    g2->service(); g2->process (io2.getWritePointer (0), io2.getWritePointer (1), nullptr, nullptr, block); } };
                g2->pressRec (1); rodar2 (100, 60); g2->pressRec (1); rodar2 (4, 0);
                log << "base com 0,4 s de pausa no fim: dur=" << (double) g2->describe()["faixas"][0]["dur"] << " s (esperado 1)\n";
            }
            // base com contagem (120 bpm = compasso de 2 s): fecha no compasso mais perto
            {
                auto g3 = std::make_unique<Groove>();
                g3->prepare (fs, 960); g3->addTrack (1); g3->addTrack (2);
                g3->setCountIn (true); g3->setBpm (120.0f);
                juce::AudioBuffer<float> io3 (2, block);
                int64_t t3 = 0;
                auto rodar3 = [&] (int amostras) { for (int s = 0; s < amostras; s += block) {
                    for (int i = 0; i < block; ++i) { const float x = seno (t3 + i, 220); io3.setSample (0, i, x); io3.setSample (1, i, x); }
                    g3->service(); g3->process (io3.getWritePointer (0), io3.getWritePointer (1), nullptr, nullptr, block); t3 += block; } };
                auto info = [&g3] (int i) { auto f = g3->describe()["faixas"][i]; return f["estado"].toString() + " dur=" + f["dur"].toString(); };
                g3->pressRec (1); rodar3 ((int) (2.0 * fs));               // contagem de 4 tempos
                const juce::String depoisContagem = info (0);
                rodar3 ((int) (3.8 * fs)); g3->pressRec (1);               // Rec em 1,9 compasso: grava até o 2º
                const juce::String esperando = info (0);
                rodar3 ((int) (0.4 * fs));
                log << "contagem: " << depoisContagem << " | Rec em 1,9 compasso: " << esperando << " | depois: " << info (0) << " (esperado 4 s)\n";
                g3->pressRec (2); rodar3 (block);
                log << "faixa presa com contagem ligada: " << info (1) << " (grava na hora)\n";
                g3->pressRec (2); rodar3 (4 * block);
                g3->clearTrack (2); g3->clearTrack (1); rodar3 (block);
                g3->pressRec (1); rodar3 ((int) (2.0 * fs)); rodar3 ((int) (4.2 * fs)); g3->pressRec (1);   // Rec em 2,1 compassos
                rodar3 (block);
                log << "Rec em 2,1 compassos: " << info (0) << " pos=" << (double) g3->describe()["faixas"][0]["pos"] << " (esperado 4 s, pos ~0,05)\n";
            }
            folder.getChildFile ("17-sincronia.txt").replaceWithText (log);
        }

        // atalhos globais (0.2.9): conversão das teclas e um atalho de verdade disparado pelo Windows
       #if JUCE_WINDOWS
        {
            juce::String txt;
            for (auto c : { "Ctrl+Alt+KeyZ", "Ctrl+Alt+Digit1", "Ctrl+Alt+Shift+Digit4", "Ctrl+Alt+Space", "Ctrl+Alt+F1", "Alt+Numpad5", "Ctrl+Alt+Semicolon", "Ctrl+Alt+Nada" })
            {
                unsigned int mods = 0, vk = 0;
                const bool ok = AtalhosGlobais::converte (c, mods, vk);
                txt << c << " -> " << (ok ? "vk=" + juce::String::toHexString ((int) vk) + " mods=" + juce::String ((int) mods) : juce::String ("invalido")) << "\n";
            }
            AtalhosGlobais g;
            juce::String disparou, falhou = "nenhuma";
            bool respondeu = false;
            g.aoDisparar = [&disparou] (const juce::String& a) { disparou = a; };
            g.aoFalhar = [&falhou, &respondeu] (const juce::StringArray& f) { respondeu = true; if (! f.isEmpty()) falhou = f.joinIntoString (","); };
            juce::Array<juce::var> lista;
            auto* o = new juce::DynamicObject(); o->setProperty ("acao", "teste"); o->setProperty ("combo", "Ctrl+Alt+Shift+F9");
            lista.add (juce::var (o));
            g.definir (juce::var (lista));
            auto bombear = [] (int ms)
            {
                const auto fim = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
                MSG m;
                while (juce::Time::getMillisecondCounter() < fim)
                {
                    while (PeekMessage (&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage (&m); DispatchMessage (&m); }
                    juce::Thread::sleep (5);
                }
            };
            bombear (300);
            INPUT in[8] {};
            const WORD teclas[4] = { VK_CONTROL, VK_MENU, VK_SHIFT, VK_F9 };
            for (int i = 0; i < 4; ++i) { in[i].type = INPUT_KEYBOARD; in[i].ki.wVk = teclas[i]; }
            for (int i = 0; i < 4; ++i) { in[4 + i].type = INPUT_KEYBOARD; in[4 + i].ki.wVk = teclas[3 - i]; in[4 + i].ki.dwFlags = KEYEVENTF_KEYUP; }
            SendInput (8, in, sizeof (INPUT));
            bombear (600);
            txt << "registro respondeu: " << (respondeu ? "sim" : "nao") << " | recusadas: " << falhou << " | disparou: " << (disparou.isEmpty() ? "nada" : disparou) << "\n";
            folder.getChildFile ("16-atalhos.txt").replaceWithText (txt);
        }
       #endif

        // tom (0.2.7): distorção harmônica (THD) com uma nota forte, dinâmica (forte x fraca) e o wah nas notas agudas
        {
            auto medir = [fs] (const std::vector<std::pair<const char*, float>>& set, double f, float amp, float& thd, float& rms)
            {
                auto ch = std::make_unique<GuitarChain>();
                for (auto& [id, v] : set) ch->setParam (GuitarChain::paramIndex (id), v);
                ch->prepare (fs, 1024);
                const int len = (int) (fs * 0.6), a0 = len - (int) (fs * 0.3), m = len - a0;
                std::vector<float> x ((size_t) len), l ((size_t) len), r ((size_t) len);
                for (int i = 0; i < len; ++i) x[(size_t) i] = amp * (float) std::sin (2 * juce::MathConstants<double>::pi * f * i / fs);
                for (int s0 = 0; s0 < len; s0 += 480) ch->process (x.data() + s0, l.data() + s0, r.data() + s0, juce::jmin (480, len - s0));
                auto pot = [&] (double fr)
                {
                    double re = 0, im = 0;
                    for (int i = a0; i < len; ++i) { const double ph = 2 * juce::MathConstants<double>::pi * fr * i / fs; re += l[(size_t) i] * std::cos (ph); im += l[(size_t) i] * std::sin (ph); }
                    return (re * re + im * im) / ((double) m * m) * 2;
                };
                const double fund = pot (f);
                double harm = 0;
                for (int h = 2; h <= 10; ++h) harm += pot (f * h);
                thd = (float) (100.0 * std::sqrt (harm / juce::jmax (1e-20, fund)));
                double s2 = 0;
                for (int i = a0; i < len; ++i) s2 += (double) l[(size_t) i] * l[(size_t) i];
                rms = (float) std::sqrt (s2 / m);
            };
            using Set = std::vector<std::pair<const char*, float>>;
            const Set base { { "dist.on", 0 }, { "delay.on", 0 }, { "rev.on", 0 } };
            auto com = [&base] (Set extra) { Set s = base; for (auto& e : extra) s.push_back (e); return s; };
            struct CasoTom { const char* nome; Set set; };
            std::vector<CasoTom> casos = {
                { "padrao-de-fabrica", {} }, { "amp-limpo", base }, { "reverb", com ({ { "rev.on", 1 } }) },
                { "compressor", com ({ { "comp.on", 1 } }) }, { "compressor-max", com ({ { "comp.on", 1 }, { "comp.sust", 100 } }) },
                { "distortion", com ({ { "dist.on", 1 } }) }, { "fuzz", com ({ { "fuzz.on", 1 } }) }, { "distorcao-solo", com ({ { "solo.on", 1 } }) } };
            juce::String txt;
            for (auto& c : casos)
            {
                float thd, forte, thd2, fraco;
                medir (c.set, 196.0, 0.25f, thd, forte);
                medir (c.set, 196.0, 0.03f, thd2, fraco);
                txt << c.nome << ": THD forte=" << juce::String (thd, 1) << "% rms forte=" << juce::String (forte, 3)
                    << " fraco=" << juce::String (fraco, 3) << " dinamica=" << juce::String (20 * std::log10 (forte / juce::jmax (1e-9f, fraco)), 1) << " dB (entrada 18.4)\n";
            }
            for (double f : { 110.0, 329.63, 659.25, 880.0 })
            {
                float t, semWah, comWah, parado, aberto;
                medir (base, f, 0.06f, t, semWah);
                medir (com ({ { "wah.on", 1 } }), f, 0.06f, t, comWah);
                medir (com ({ { "wah.on", 1 }, { "wah.modo", 1 } }), f, 0.06f, t, parado);
                medir (com ({ { "wah.on", 1 }, { "wah.modo", 1 }, { "wah.posicao", 100 } }), f, 0.06f, t, aberto);
                auto db = [semWah] (float x) { return juce::String (20 * std::log10 (x / semWah), 1); };
                txt << "wah " << juce::String (f, 0) << " Hz: automatico=" << db (comWah) << " dB, parado=" << db (parado) << " dB, todo aberto=" << db (aberto) << " dB (em relacao a sem wah)\n";
            }
            folder.getChildFile ("15-tom.txt").replaceWithText (txt);
        }

        // afinador: notas com harmônicos (como uma corda), do baixo à guitarra, e uma fora do tom
        {
            static const char* nomes[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
            juce::String txt;
            for (double f : { 41.20, 55.00, 82.41, 110.00, 112.00, 146.83, 196.00, 246.94, 329.63, 659.25 })
            {
                Afinador af;
                af.preparar (fs);
                std::vector<float> x (480);
                double fase = 0;
                Afinador::Leitura r;
                for (int s0 = 0; s0 < (int) (fs * 0.4); s0 += 480)
                {
                    for (auto& v : x)
                    {
                        v = (float) (0.06 * (std::sin (fase) + 0.6 * std::sin (2 * fase) + 0.3 * std::sin (3 * fase)));
                        fase += 2 * juce::MathConstants<double>::pi * f / fs;
                    }
                    af.escrever (x.data(), 480);
                    if (s0 > (int) (fs * 0.1)) r = af.analisar();
                }
                txt << juce::String (f, 2) << " Hz -> " << (r.ok ? juce::String (nomes[r.nota]) + juce::String (r.oitava) : juce::String ("nada"))
                    << " " << juce::String (r.cents, 1) << " cents (lido " << juce::String (r.freq, 2) << " Hz)\n";
            }
            Afinador mudo; mudo.preparar (fs);
            std::vector<float> zero (480, 0.0f);
            for (int i = 0; i < 40; ++i) mudo.escrever (zero.data(), 480);
            txt << "silencio -> " << (mudo.analisar().ok ? "leu nota (erro)" : "nada") << "\n";
            folder.getChildFile ("14-afinador.txt").replaceWithText (txt);
        }

        juce::AudioBuffer<float> in (1, n);
        in.copyFrom (0, 0, dry.data(), n);
        auto file = folder.getChildFile ("0-guitarra-seca.wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        if (auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), fs, 1, 32, {}, 0)))
            {
                stream.release();
                w->writeFromAudioSampleBuffer (in, 0, n);
            }
    }
    void shutdown() override                                { mainWindow = nullptr; }
    void systemRequestedQuit() override                     { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow (const juce::String& name)
            : DocumentWindow (name, juce::Colour (0xff0d0e10), DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            auto* content = new MainComponent();
            setContentOwned (content, true);
            setResizable (true, true);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
            barraEscura (getWindowHandle());

            if (MainComponent::telaCheiaSalva())
                juce::Desktop::getInstance().setKioskModeComponent (this, false);
        }

        void closeButtonPressed() override
        {
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (PowerLoopApplication)
