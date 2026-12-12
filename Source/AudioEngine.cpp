#include "AudioEngine.h"

namespace
{
    // Entrada da placa de som do PC (onde a guitarra é plugada)
    bool isGuitarInputName (const juce::String& name)
    {
        auto n = name.toLowerCase();
        return n.contains ("realtek") || n.contains ("line in") || n.contains ("high definition");
    }

    // Microfones (o mic USB e a webcam): nunca viram "guitarra" no automático
    bool isKnownMic (const juce::String& name)
    {
        auto n = name.toLowerCase();
        return n.contains ("fifine") || n.contains ("emeet") || n.contains ("cam") || n.contains ("usb");
    }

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

void AudioEngine::start (const juce::File& settingsFolder)
{
    settingsFolder.createDirectory();
    audioFile = settingsFolder.getChildFile ("audio.xml");

    juce::PropertiesFile::Options o;
    o.applicationName = "PowerLoop";
    o.filenameSuffix = ".settings";
    props = std::make_unique<juce::PropertiesFile> (settingsFolder.getChildFile ("escolhas.settings"), o);

    auto saved = juce::XmlDocument::parse (audioFile);
    deviceManager.initialise (2, 2, saved.get(), true);

    if (saved == nullptr)
        chooseDefaults();

    applyGuitarChoice();
    deviceManager.addChangeListener (this);
    deviceManager.addAudioCallback (this);
}

void AudioEngine::stop()
{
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
    deviceManager.setAudioDeviceSetup (setup, true);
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
            deviceManager.setAudioDeviceSetup (setup, true);
        }
    }
}

juce::String AudioEngine::findGuitarInput()
{
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
        for (auto& name : type->getDeviceNames (true))
            if (isGuitarInputName (name) && ! isKnownMic (name))
                return name;

    return {};
}

juce::String AudioEngine::findVoiceInput()
{
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
        for (auto& name : type->getDeviceNames (true))
            if (isKnownMic (name) && ! name.containsIgnoreCase ("cam"))
                return name;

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
        deviceManager.setAudioDeviceSetup (setup, true);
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
    // A voz passa pelo app na fase 4: por enquanto a escolha só fica guardada.
    props->setValue ("voz", choice);
    props->saveIfNeeded();

    if (onDevicesChanged) onDevicesChanged();
}

void AudioEngine::chooseOutput (const juce::String& name)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.outputDeviceName = name;
    setup.useDefaultOutputChannels = true;
    deviceManager.setAudioDeviceSetup (setup, true);
    pickSmallBuffer();
    saveSettings();

    if (onDevicesChanged) onDevicesChanged();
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
        deviceManager.setAudioDeviceSetup (setup, true);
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
    deviceManager.setAudioDeviceSetup (setup, true);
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
    gain = 0.0f;   // entra do silêncio, sem estalo
    chanEnv[0] = chanEnv[1] = 0.0f;
    chain.prepare (device->getCurrentSampleRate(), juce::jmax (device->getCurrentBufferSizeSamples(), 1024));
    groove.prepare (device->getCurrentSampleRate(), device->getInputLatencyInSamples() + device->getOutputLatencyInSamples());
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

    // pedais + amp, em pedaços do tamanho que a corrente aguenta
    for (int start = 0; start < numSamples; )
    {
        const int n = juce::jmin (numSamples - start, chain.maxBlockSize());
        float* r = outR != nullptr ? outR + start : outL + start;
        chain.process (in != nullptr ? in + start : nullptr, outL + start, r, n);
        groove.process (outL + start, r, n);
        start += n;
    }

    const float target = master.load() * master.load();

    float outPeak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        gain += (target - gain) * 0.002f;
        outL[i] = std::tanh (outL[i] * gain);   // limitador suave: protege o ouvido
        if (outR != nullptr) outR[i] = std::tanh (outR[i] * gain);
        outPeak = juce::jmax (outPeak, std::abs (outL[i]));
    }

    if (outPeak > outputPeak.load())
        outputPeak.store (outPeak);

    for (int c = 2; c < numOutputs; ++c)
        if (outputs[c] != nullptr)
            juce::FloatVectorOperations::clear (outputs[c], numSamples);

    if (inPeak > guitarPeak.load())
        guitarPeak.store (inPeak);
}
