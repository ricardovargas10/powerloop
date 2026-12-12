#pragma once

#include <JuceHeader.h>
#include "Efeitos.h"
#include "Groove.h"

// Motor de áudio. Fase 1: a guitarra entra, passa direto e sai no fone,
// com medidor de nível, o atraso real e a escolha de entradas/saídas pela tela.
class AudioEngine : public juce::AudioIODeviceCallback,
                    private juce::ChangeListener
{
public:
    AudioEngine() = default;
    ~AudioEngine() override;

    void start (const juce::File& settingsFolder);
    void stop();

    void setMasterVolume (float zeroToOne)   { master.store (juce::jlimit (0.0f, 1.0f, zeroToOne)); }
    float takeGuitarPeak()                   { return guitarPeak.exchange (0.0f); }
    float takeOutputPeak()                   { return outputPeak.exchange (0.0f); }

    // botões dos pedais e do amp (id como "dist.drive", valor do botão 0..100 ou liga/desliga 0/1)
    void setParam (const juce::String& id, float value) { chain.setParam (GuitarChain::paramIndex (id), value); }

    // Escolhas feitas na tela. "auto" = automático, "" = nenhuma, ou o nome do aparelho.
    void chooseGuitarInput (const juce::String& choice);
    void chooseVoiceInput (const juce::String& choice);
    void chooseOutput (const juce::String& name);
    void chooseDeviceType (const juce::String& typeName);
    void chooseBufferSize (int samples);

    struct Status
    {
        bool running = false, guitarDetected = false;
        double latencyMs = 0.0, sampleRate = 0.0;
        int bufferSize = 0;
        juce::String deviceType, inputName, outputName;
    };

    Status getStatus();
    juce::var describeDevices();

    // chamado (na thread da tela) quando a lista de aparelhos ou a escolha muda
    std::function<void()> onDevicesChanged;

    juce::AudioDeviceManager deviceManager;
    Groove groove;   // bateria + loop station (fase 3)

    // AudioIODeviceCallback
    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void chooseDefaults();
    void applyGuitarChoice();
    void pickSmallBuffer();
    juce::String findGuitarInput();
    juce::String findVoiceInput();
    void saveSettings();

    juce::File audioFile;
    std::unique_ptr<juce::PropertiesFile> props;
    std::atomic<float> master { 0.6f }, guitarPeak { 0.0f }, outputPeak { 0.0f };

    // usados só na thread de áudio
    GuitarChain chain;
    float gain = 0.0f;
    float chanEnv[2] {};
    int chosenChannel = 0;

    JUCE_DECLARE_WEAK_REFERENCEABLE (AudioEngine)
};
