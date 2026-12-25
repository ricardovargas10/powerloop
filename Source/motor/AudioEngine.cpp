#include "AudioEngine.h"
#include "Entradas.h"

namespace
{
    juce::var toVar (const juce::StringArray& list)
    {
        juce::Array<juce::var> a;
        for (auto& s : list) a.add (s);
        return a;
    }
}

AudioEngine::~AudioEngine()
{
    stop();
}

void AudioEngine::start (const juce::File& settingsFolder, bool abrirAparelhos)
{
    settingsFolder.createDirectory();
    audioFile = settingsFolder.getChildFile ("audio.xml");

    juce::PropertiesFile::Options o;
    o.applicationName = "PowerLoop";
    o.filenameSuffix = ".settings";
    props = std::make_unique<juce::PropertiesFile> (settingsFolder.getChildFile ("escolhas.settings"), o);

    if (! abrirAparelhos) { preparar (48000.0, 480, 480, 480); return; }

    auto saved = juce::XmlDocument::parse (audioFile);
    if (const auto erro = deviceManager.initialise (2, 2, saved.get(), true); erro.isNotEmpty())
        registrar ("Aparelho de som: " + erro);

    if (saved == nullptr)
        chooseDefaults();

    // a saída segue o Windows (fone ou caixa), a não ser que você escolha outra
    if (! props->containsKey ("saida"))
        props->setValue ("saida", "windows");

    applyGuitarChoice();
    applyOutputChoice();
    deviceManager.addChangeListener (this);
    deviceManager.addAudioCallback (this);
    abrirExtras();
}

void AudioEngine::configurar (const juce::AudioDeviceManager::AudioDeviceSetup& setup)
{
    if (const auto erro = deviceManager.setAudioDeviceSetup (setup, true); erro.isNotEmpty())
        registrar ("Aparelho de som (" + setup.outputDeviceName + " / " + setup.inputDeviceName + "): " + erro);
}

void AudioEngine::stop()
{
    fecharExtras();
    deviceManager.removeAudioCallback (this);
    deviceManager.removeChangeListener (this);
    deviceManager.closeAudioDevice();

    if (props != nullptr)
        props->saveIfNeeded();
}

// Primeira vez: modo de baixa latência do Windows e o menor buffer disponível.
void AudioEngine::chooseDefaults()
{
    for (auto* type : deviceManager.getAvailableDeviceTypes())
        if (type->getTypeName() == "Windows Audio (Low Latency Mode)")
            deviceManager.setCurrentAudioDeviceType (type->getTypeName(), true);

    auto setup = deviceManager.getAudioDeviceSetup();
    setup.inputDeviceName = {};
    setup.useDefaultInputChannels = true;
    setup.useDefaultOutputChannels = true;
    configurar (setup);
    pickSmallBuffer();
}

void AudioEngine::pickSmallBuffer()
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
    {
        auto sizes = device->getAvailableBufferSizes();

        if (sizes.isEmpty())
            return;

        int best = sizes[0];

        for (auto s : sizes)
            if (s >= 64) { best = s; break; }

        auto setup = deviceManager.getAudioDeviceSetup();

        if (setup.bufferSize != best)
        {
            setup.bufferSize = best;
            configurar (setup);
        }
    }
}

juce::String AudioEngine::findGuitarInput()
{
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
        return Entradas::guitarra (type->getDeviceNames (true));

    return {};
}

juce::String AudioEngine::findVoiceInput()
{
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
        return Entradas::voz (type->getDeviceNames (true));

    return {};
}

// Aplica a escolha da guitarra:
//  - automático: usa a placa do PC quando a guitarra estiver plugada, senão fica sem entrada
//  - escolha manual: usa o aparelho escolhido quando ele existir
//  - nenhuma: guitarra desligada
void AudioEngine::applyGuitarChoice()
{
    const auto choice = props->getValue ("guitarra", "auto");
    juce::String wanted;

    if (choice == "auto")
        wanted = findGuitarInput();
    else if (choice.isNotEmpty())
        if (auto* type = deviceManager.getCurrentDeviceTypeObject())
            if (type->getDeviceNames (true).contains (choice))
                wanted = choice;

    auto setup = deviceManager.getAudioDeviceSetup();

    if (setup.inputDeviceName != wanted)
    {
        setup.inputDeviceName = wanted;
        setup.useDefaultInputChannels = true;
        configurar (setup);
    }
}

void AudioEngine::chooseGuitarInput (const juce::String& choice)
{
    props->setValue ("guitarra", choice);
    props->saveIfNeeded();
    applyGuitarChoice();

    if (onDevicesChanged) onDevicesChanged();
}

void AudioEngine::chooseVoiceInput (const juce::String& choice)
{
    props->setValue ("voz", choice);
    props->saveIfNeeded();
    abrirExtras();

    if (onDevicesChanged) onDevicesChanged();
}

// "windows" = a saída que está ativa no Windows (troca sozinha quando você troca lá)
void AudioEngine::applyOutputChoice()
{
    auto* type = deviceManager.getCurrentDeviceTypeObject();
    if (type == nullptr) return;

    const auto names = type->getDeviceNames (false);   // a primeira é a padrão do Windows
    if (names.isEmpty()) return;

    const auto choice = props->getValue ("saida", "windows");
    const auto wanted = choice != "windows" && names.contains (choice) ? choice : names[0];

    auto setup = deviceManager.getAudioDeviceSetup();
    if (setup.outputDeviceName != wanted)
    {
        setup.outputDeviceName = wanted;
        setup.useDefaultOutputChannels = true;
        configurar (setup);
        pickSmallBuffer();
    }
}

void AudioEngine::chooseOutput (const juce::String& name)
{
    props->setValue ("saida", name.isEmpty() ? juce::String ("windows") : name);
    props->saveIfNeeded();
    applyOutputChoice();
    saveSettings();

    if (onDevicesChanged) onDevicesChanged();
}

void AudioEngine::chooseCallOutput (const juce::String& name)
{
    props->setValue ("chamada", name);
    props->saveIfNeeded();
    abrirExtras();

    if (onDevicesChanged) onDevicesChanged();
}

juce::AudioIODeviceType* AudioEngine::tipoCompartilhado()
{
    for (auto* t : deviceManager.getAvailableDeviceTypes())
        if (t->getTypeName() == "Windows Audio")
        {
            static bool scanned = false;
            if (! scanned) { t->scanForDevices(); scanned = true; }
            return t;
        }
    return nullptr;
}

void AudioEngine::fecharExtras()
{
    chamadaLigada = false;
    if (micDevice != nullptr)     { micDevice->stop(); micDevice->close(); micDevice.reset(); }
    if (chamadaDevice != nullptr) { chamadaDevice->stop(); chamadaDevice->close(); chamadaDevice.reset(); }
    micAberto.clear(); chamadaAberta.clear();
}

// Abre (ou troca) o microfone e a saída da chamada, no mesmo ritmo da placa principal.
void AudioEngine::abrirExtras()
{
    auto* tipo = tipoCompartilhado();
    auto* main = deviceManager.getCurrentAudioDevice();
    if (tipo == nullptr || main == nullptr) { fecharExtras(); return; }

    const double rate = main->getCurrentSampleRate();
    const int mainBuf = main->getCurrentBufferSizeSamples();
    const bool mudouRitmo = std::abs (rate - extrasRate) > 1.0;
    extrasRate = rate;

    // microfone
    juce::String micQuer;
    const auto vc = props->getValue ("voz", "auto");
    if (vc == "auto") micQuer = findVoiceInput();
    else if (vc.isNotEmpty() && tipo->getDeviceNames (true).contains (vc)) micQuer = vc;

    if (micQuer != micAberto || mudouRitmo || (micDevice != nullptr && ! micDevice->isPlaying()))
    {
        if (micDevice != nullptr) { micDevice->stop(); micDevice->close(); micDevice.reset(); }
        micAberto.clear();

        if (micQuer.isNotEmpty())
            if (std::unique_ptr<juce::AudioIODevice> d { tipo->createDevice ({}, micQuer) })
            {
                juce::BigInteger ins;
                ins.setRange (0, juce::jlimit (1, 2, d->getInputChannelNames().size()), true);
                if (const auto erro = d->open (ins, {}, rate, 0); erro.isNotEmpty()) registrar ("Microfone (" + micQuer + "): " + erro);
                else
                {
                    ponteMic.reiniciar (d->getCurrentBufferSizeSamples() + mainBuf, rate);
                    // a voz gravada no loop chega mais tarde que a guitarra: compensa
                    atrasoMic = d->getInputLatencyInSamples() + ponteMic.atraso() + main->getOutputLatencyInSamples();
                    d->start (&micCb);
                    micDevice = std::move (d);
                    micAberto = micQuer;
                    aplicarSincronia();
                }
            }
    }

    // saída da chamada (Discord, OBS...)
    juce::String chamadaQuer = props->getValue ("chamada", "");
    if (chamadaQuer.isNotEmpty() && ! tipo->getDeviceNames (false).contains (chamadaQuer))
        chamadaQuer.clear();

    if (chamadaQuer != chamadaAberta || mudouRitmo || (chamadaDevice != nullptr && ! chamadaDevice->isPlaying()))
    {
        chamadaLigada = false;
        if (chamadaDevice != nullptr) { chamadaDevice->stop(); chamadaDevice->close(); chamadaDevice.reset(); }
        chamadaAberta.clear();

        if (chamadaQuer.isNotEmpty())
            if (std::unique_ptr<juce::AudioIODevice> d { tipo->createDevice (chamadaQuer, {}) })
            {
                juce::BigInteger outs;
                outs.setRange (0, juce::jlimit (1, 2, d->getOutputChannelNames().size()), true);
                if (const auto erro = d->open ({}, outs, rate, 0); erro.isNotEmpty()) registrar ("Chamada (" + chamadaQuer + "): " + erro);
                else
                {
                    ponteChamada.reiniciar (d->getCurrentBufferSizeSamples() + mainBuf, rate);
                    d->start (&chamadaCb);
                    chamadaDevice = std::move (d);
                    chamadaAberta = chamadaQuer;
                    chamadaLigada = true;
                }
            }
    }
}

void AudioEngine::chooseDeviceType (const juce::String& typeName)
{
    const auto old = deviceManager.getAudioDeviceSetup();

    deviceManager.setCurrentAudioDeviceType (typeName, true);

    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        type->scanForDevices();
        auto setup = deviceManager.getAudioDeviceSetup();

        if (type->getDeviceNames (false).contains (old.outputDeviceName))
            setup.outputDeviceName = old.outputDeviceName;

        setup.useDefaultInputChannels = true;
        setup.useDefaultOutputChannels = true;
        setup.bufferSize = 0;
        configurar (setup);
    }

    applyGuitarChoice();
    pickSmallBuffer();
    saveSettings();

    if (onDevicesChanged) onDevicesChanged();
}

void AudioEngine::chooseBufferSize (int samples)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.bufferSize = samples;
    configurar (setup);
    saveSettings();

    if (onDevicesChanged) onDevicesChanged();
}

void AudioEngine::saveSettings()
{
    if (auto xml = deviceManager.createStateXml())
        xml->writeTo (audioFile);
}

void AudioEngine::changeListenerCallback (juce::ChangeBroadcaster*)
{
    // Aparelho plugado/desplugado ou configuração trocada.
    // Roda depois, fora do aviso de mudança (não mexe no aparelho no meio da notificação).
    juce::MessageManager::callAsync ([this, alive = juce::WeakReference<AudioEngine> (this)]
    {
        if (alive == nullptr)
            return;

        applyGuitarChoice();
        applyOutputChoice();
        abrirExtras();
        saveSettings();

        if (onDevicesChanged) onDevicesChanged();
    });
}

juce::var AudioEngine::describeDevices()
{
    auto* o = new juce::DynamicObject();
    auto setup = deviceManager.getAudioDeviceSetup();

    juce::StringArray types;
    for (auto* t : deviceManager.getAvailableDeviceTypes())
        types.add (t->getTypeName());

    juce::StringArray inputs, outputs;
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
    {
        inputs  = type->getDeviceNames (true);
        outputs = type->getDeviceNames (false);
    }

    juce::Array<juce::var> buffers;
    int buffer = 0;
    double rate = 0.0;

    if (auto* device = deviceManager.getCurrentAudioDevice())
    {
        for (auto b : device->getAvailableBufferSizes()) buffers.add (b);
        buffer = device->getCurrentBufferSizeSamples();
        rate = device->getCurrentSampleRate();
    }

    o->setProperty ("tipo", deviceManager.getCurrentAudioDeviceType());
    o->setProperty ("tipos", toVar (types));
    o->setProperty ("entradas", toVar (inputs));
    o->setProperty ("saidas", toVar (outputs));
    o->setProperty ("entrada", setup.inputDeviceName);
    o->setProperty ("saida", setup.outputDeviceName);
    o->setProperty ("guitarraEscolha", props->getValue ("guitarra", "auto"));
    o->setProperty ("guitarraDetectada", findGuitarInput());
    o->setProperty ("vozEscolha", props->getValue ("voz", "auto"));
    o->setProperty ("vozDetectada", findVoiceInput());
    o->setProperty ("vozAberta", micAberto);
    o->setProperty ("saidaEscolha", props->getValue ("saida", "windows"));
    o->setProperty ("saidaWindows", outputs.isEmpty() ? juce::String() : outputs[0]);
    o->setProperty ("chamadaEscolha", props->getValue ("chamada", ""));
    o->setProperty ("chamadaAberta", chamadaAberta);
    o->setProperty ("buffers", buffers);
    o->setProperty ("buffer", buffer);
    o->setProperty ("taxa", rate);

    return juce::var (o);
}

AudioEngine::Status AudioEngine::getStatus()
{
    Status s;
    s.guitarDetected = findGuitarInput().isNotEmpty();

    if (auto* device = deviceManager.getCurrentAudioDevice())
    {
        auto setup = deviceManager.getAudioDeviceSetup();
        s.running    = device->isPlaying();
        s.cpu        = deviceManager.getCpuUsage();
        s.falhas     = deviceManager.getXRunCount();
        s.sampleRate = device->getCurrentSampleRate();
        s.bufferSize = device->getCurrentBufferSizeSamples();
        s.deviceType = device->getTypeName();
        s.inputName  = setup.inputDeviceName;
        s.outputName = setup.outputDeviceName;

        if (s.sampleRate > 0)
            s.latencyMs = 1000.0 * (device->getInputLatencyInSamples() + device->getOutputLatencyInSamples()) / s.sampleRate;
    }

    return s;
}

void AudioEngine::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    const auto aparelho = device->getTypeName() + ", " + device->getName() + ", " + juce::String (device->getCurrentSampleRate(), 0) + " Hz, " + juce::String (device->getCurrentBufferSizeSamples()) + " amostras";
    if (aparelho != ultimoAparelho) registrar ("Som ligado: " + aparelho);
    ultimoAparelho = aparelho;
    preparar (device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples(), device->getInputLatencyInSamples(), device->getOutputLatencyInSamples());
}

void AudioEngine::semAparelho (int amostras)
{
    juce::AudioBuffer<float> som (2, amostras);
    audioDeviceIOCallbackWithContext (nullptr, 0, som.getArrayOfWritePointers(), 2, amostras, {});
}

void AudioEngine::preparar (double fs, int bloco, int atrasoEntrada, int saida)
{
    gain = 0.0f;   // entra do silêncio, sem estalo
    chanEnv[0] = chanEnv[1] = 0.0f;
    afinador.preparar (fs);
    calibrador.preparar (fs);
    limite.prepare (fs); transmissao.prepare (fs); testeDeSaida.prepare (fs);
    taxa = fs; blocoMaximo = juce::jmax (bloco, 1024);
    chain.prepare (fs, blocoMaximo);
    voz.prepare (fs, chain.maxBlockSize());
    violao.prepare (fs);
    for (auto* v : { &comGanho, &micRawL, &micRawR, &micMono, &micL, &micR, &vivoL, &vivoR, &tocaL, &tocaR, &callL, &callR })
        v->assign ((size_t) chain.maxBlockSize(), 0.0f);
    micEnv[0] = micEnv[1] = 0.0f;
    instVisto = -1;
    groove.prepare (fs, atrasoEntrada + saida, saida);
    atrasoTotal = atrasoEntrada + saida; atrasoSaida = saida;
    aplicarSincronia();
}

// ---------- cuidados e sincronia (thread da tela) ----------
void AudioEngine::cuidar()
{
    if (chain.quebrou() || voz.quebrou())
    {
        const juce::ScopedLock sl (deviceManager.getAudioCallbackLock());
        registrar (juce::String ("Valor inválido no som, processamento reiniciado: ") + (chain.quebrou() ? "pedais" : "voz"));
        chain.prepare (taxa, blocoMaximo);
        voz.prepare (taxa, chain.maxBlockSize());
    }

    if (medindo && calibrador.terminou())
    {
        medindo = false;
        for (int q = 0; q < 2; ++q)
        {
            const int achou = calibrador.resultado ((Calibrador::Entrada) q), informado = q == 0 ? atrasoTotal : atrasoMic;
            const bool temAparelho = q == 0 || micAberto.isNotEmpty();
            medido[q] = ! temAparelho ? 0 : achou < 0 ? -1 : 1;
            if (achou >= 0 && temAparelho) ajustarSincronia (q == 1, (achou - informado) * 1000.0 / taxa);
        }
        registrar ("Sincronia medida: guitarra " + juce::String (calibrador.resultado (Calibrador::guitarra)) + ", microfone " + juce::String (calibrador.resultado (Calibrador::microfone)) + " amostras");
        if (aoMudarSincronia) aoMudarSincronia();
    }
}

void AudioEngine::calibrar()
{
    groove.stopAll();
    groove.setDrums (false);
    medido[0] = medido[1] = 0;
    medindo = true;
    calibrador.comecar();
    if (aoMudarSincronia) aoMudarSincronia();
}

// cada conjunto de aparelhos tem o seu ajuste: trocar de fone ou de microfone não usa o valor errado
juce::String AudioEngine::chaveDaSincronia (bool microfone)
{
    const auto setup = deviceManager.getAudioDeviceSetup();
    const auto aparelhos = deviceManager.getCurrentAudioDeviceType() + "|" + setup.outputDeviceName + "|" + (microfone ? micAberto : setup.inputDeviceName);
    return juce::String (microfone ? "sincroniaMic-" : "sincronia-") + juce::String::toHexString (aparelhos.hashCode64());
}

void AudioEngine::ajustarSincronia (bool microfone, double ms)
{
    if (props == nullptr || ! std::isfinite (ms)) return;
    props->setValue (chaveDaSincronia (microfone), juce::jlimit (-100.0, 400.0, ms));
    props->saveIfNeeded();
    aplicarSincronia();
    if (aoMudarSincronia) aoMudarSincronia();
}

void AudioEngine::aplicarSincronia()
{
    if (props == nullptr) return;
    auto amostras = [this] (bool mic) { return (int) std::round (props->getDoubleValue (chaveDaSincronia (mic), 0.0) * 0.001 * taxa); };
    // o que a placa deixa de informar costuma estar na saída (fone sem fio, por exemplo): o ajuste entra nela
    const int g = amostras (false);
    groove.setLatency (atrasoTotal + g, atrasoSaida + g);
    groove.setMicLatency (atrasoMic + amostras (true));
}

juce::var AudioEngine::descreverSincronia()
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("medindo", medindo);
    for (int q = 0; q < 2; ++q)
    {
        auto* x = new juce::DynamicObject();
        const double ajuste = props != nullptr ? props->getDoubleValue (chaveDaSincronia (q == 1), 0.0) : 0.0;
        x->setProperty ("ajuste", ajuste);
        x->setProperty ("total", juce::jmax (0.0, (q == 0 ? atrasoTotal : atrasoMic) * 1000.0 / taxa + ajuste));
        x->setProperty ("medido", medido[q]);
        x->setProperty ("aparelho", q == 0 || micAberto.isNotEmpty());
        o->setProperty (q == 0 ? "guitarra" : "microfone", juce::var (x));
    }
    return juce::var (o);
}

void AudioEngine::audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                                    float* const* outputs, int numOutputs,
                                                    int numSamples,
                                                    const juce::AudioIODeviceCallbackContext&)
{
    juce::ScopedNoDenormals noDenormals;

    const float* in0 = numInputs > 0 ? inputs[0] : nullptr;
    const float* in1 = numInputs > 1 ? inputs[1] : nullptr;

    // O cabo P10 → P2 pode levar a guitarra só para o canal esquerdo ou só para o direito:
    // usa o canal que tiver sinal.
    float inPeak = 0.0f;

    for (int c = 0; c < 2; ++c)
    {
        const float* in = c == 0 ? in0 : in1;
        float peak = 0.0f;

        if (in != nullptr)
            for (int i = 0; i < numSamples; ++i)
                peak = juce::jmax (peak, std::abs (in[i]));

        chanEnv[c] = juce::jmax (peak, chanEnv[c] * 0.995f);
        inPeak = juce::jmax (inPeak, peak);
    }

    if (chanEnv[1] > chanEnv[0] * 2.0f && in1 != nullptr)  chosenChannel = 1;
    else if (chanEnv[0] > chanEnv[1] * 2.0f)                chosenChannel = 0;

    const float* in = chosenChannel == 1 ? in1 : in0;
    float* outL = numOutputs > 0 ? outputs[0] : nullptr;
    float* outR = numOutputs > 1 ? outputs[1] : nullptr;

    if (outL == nullptr)
        return;

    // instrumento da faixa que vai gravar: baixo liga a oitava abaixo; violão troca o tratamento do microfone
    const int inst = groove.instrumentoAtual();
    if (inst != instVisto)
    {
        chain.setParam (GuitarChain::modoBaixo, inst == 1 ? 1.0f : 0.0f);
        instVisto = inst;
    }

    const bool fone = ouvirVoz.load(), chamada = chamadaLigada.load();
    const bool afinando = afinador.ligado.load (std::memory_order_relaxed);
    const float target = master.load() * master.load(), ganho = ganhoEntrada.load(), ganhoDoMic = ganhoMic.load();
    if (inPeak < 0.99f) inPeak *= ganho;        // no limite da placa, o aviso de sinal alto continua: o ganho não corrige
    float outPeak = 0.0f, mPeak = 0.0f;

    // pedais + amp, microfone, loop e bateria, em pedaços do tamanho que a corrente aguenta
    for (int start = 0; start < numSamples; )
    {
        const int n = juce::jmin (numSamples - start, chain.maxBlockSize());
        float* l = outL + start;
        float* r = outR != nullptr ? outR + start : outL + start;

        if (calibrador.medindo())   // só o clique sai; a guitarra e o microfone são gravados para medir o atraso
        {
            ponteMic.ler (micRawL.data(), micRawR.data(), n);
            for (int i = 0; i < n; ++i) micMono[(size_t) i] = (micRawL[(size_t) i] + micRawR[(size_t) i]) * 0.5f;
            calibrador.processar (in0 != nullptr ? in0 + start : nullptr, in1 != nullptr ? in1 + start : nullptr, micMono.data(), l, r, n, juce::jmax (0.02f, target * 0.8f));
            if (chamada) { juce::FloatVectorOperations::clear (callL.data(), n); ponteChamada.escrever (callL.data(), callL.data(), n); }
            start += n;
            continue;
        }

        const float* entrada = nullptr;
        if (in != nullptr)
        {
            for (int i = 0; i < n; ++i) { ganhoAgora += (ganho - ganhoAgora) * 0.002f; comGanho[(size_t) i] = in[start + i] * ganhoAgora; }
            entrada = comGanho.data();
        }
        chain.process (entrada, l, r, n);
        if (afinando && inst != 2)   // afinador: lê a guitarra/baixo direto da entrada e deixa o som mudo
        {
            afinador.escrever (entrada, n);
            juce::FloatVectorOperations::clear (l, n);
            if (outR != nullptr) juce::FloatVectorOperations::clear (r, n);
        }

        // microfone: usa o canal que tiver sinal
        ponteMic.ler (micRawL.data(), micRawR.data(), n);
        for (int i = 0; i < n; ++i) { ganhoMicAgora += (ganhoDoMic - ganhoMicAgora) * 0.002f; micRawL[(size_t) i] *= ganhoMicAgora; micRawR[(size_t) i] *= ganhoMicAgora; }
        for (int c = 0; c < 2; ++c)
        {
            const float* m = c == 0 ? micRawL.data() : micRawR.data();
            float pk = 0;
            for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (m[i]));
            micEnv[c] = juce::jmax (pk, micEnv[c] * 0.995f);
            mPeak = juce::jmax (mPeak, pk);
        }
        const float wl = micEnv[1] > micEnv[0] * 4.0f ? 0.0f : micEnv[0] > micEnv[1] * 4.0f ? 1.0f : 0.5f;
        for (int i = 0; i < n; ++i) micMono[(size_t) i] = micRawL[(size_t) i] * wl + micRawR[(size_t) i] * (1.0f - wl);

        if (inst == 2) violao.process (micMono.data(), micL.data(), micR.data(), n);
        else           voz.process (micMono.data(), micL.data(), micR.data(), n);
        if (afinando && inst == 2)   // violão vem pelo microfone
        {
            afinador.escrever (micMono.data(), n);
            juce::FloatVectorOperations::clear (micL.data(), n);
            juce::FloatVectorOperations::clear (micR.data(), n);
        }

        std::copy (l, l + n, vivoL.begin());
        std::copy (outR != nullptr ? r : l, (outR != nullptr ? r : l) + n, vivoR.begin());
        groove.process (l, r, micL.data(), micR.data(), n, tocaL.data(), tocaR.data());
        if (chamada)
        {
            transmissao.process (vivoL.data(), vivoR.data(), micL.data(), micR.data(), inst == 2, tocaL.data(), tocaR.data(), callL.data(), callR.data(), n);
            ponteChamada.escrever (callL.data(), callR.data(), n);
        }

        for (int i = 0; i < n; ++i)
        {
            const float ml = micL[(size_t) i], mr = micR[(size_t) i];
            if (fone) { l[i] += ml; if (outR != nullptr) r[i] += mr; }

            gain += (target - gain) * 0.002f;
            l[i] *= gain;
            if (outR != nullptr) r[i] *= gain;
        }
        testeDeSaida.process (l, r, n, juce::jmax (0.05f, target));
        for (int i = 0; i < n; ++i)
        {
            float sl = l[i], sr = outR != nullptr ? r[i] : sl;
            limite.process (sl, sr);
            l[i] = sl;
            if (outR != nullptr) r[i] = sr;
            outPeak = juce::jmax (outPeak, std::abs (l[i]));
        }

        start += n;
    }

    if (mPeak > micPeak.load())
        micPeak.store (mPeak);

    if (outPeak > outputPeak.load())
        outputPeak.store (outPeak);

    for (int c = 2; c < numOutputs; ++c)
        if (outputs[c] != nullptr)
            juce::FloatVectorOperations::clear (outputs[c], numSamples);

    if (inPeak > guitarPeak.load())
        guitarPeak.store (inPeak);
}
