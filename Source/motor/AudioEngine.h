#pragma once

#include <JuceHeader.h>
#include "Corrente.h"
#include "loop/Loop.h"
#include "Ponte.h"
#include "Voz.h"
#include "Afinador.h"
#include "Saida.h"
#include "Calibrador.h"
#include "Transmissao.h"
#include "TesteDeSaida.h"

// Motor de áudio. Fase 1: a guitarra entra, passa direto e sai no fone,
// com medidor de nível, o atraso real e a escolha de entradas/saídas pela tela.
class AudioEngine : public juce::AudioIODeviceCallback,
                    private juce::ChangeListener
{
public:
    AudioEngine() = default;
    ~AudioEngine() override;

    void start (const juce::File& settingsFolder, bool abrirAparelhos = true);
    void stop();
    // chamado ~30x por segundo, na thread da tela: som inválido volta ao normal e a calibração termina
    void cuidar();

    // ---- sincronia das gravações ----
    // o atraso informado pela placa, mais o ajuste da pessoa (medido pelo Calibrar ou à mão), por aparelho
    void calibrar();
    void cancelarCalibracao()                { calibrador.parar(); medindo = false; }
    void ajustarSincronia (bool microfone, double ms);
    juce::var descreverSincronia();
    std::function<void()> aoMudarSincronia;

    void semAparelho (int amostras);   // só nos testes: anda com o motor sem placa de som, com a entrada em silêncio

    void setMasterVolume (float zeroToOne)   { master.store (juce::jlimit (0.0f, 1.0f, zeroToOne)); }
    void setGanhoDoMicrofone (float db)      { ganhoMic.store (juce::Decibels::decibelsToGain (juce::jlimit (-20.0f, 20.0f, db))); }
    void setGanhoDeEntrada (float db)        { ganhoEntrada.store (juce::Decibels::decibelsToGain (juce::jlimit (-20.0f, 20.0f, db))); }      // do instrumento, antes dos pedais e do afinador
    float takeGuitarPeak()                   { return guitarPeak.exchange (0.0f); }
    float takeOutputPeak()                   { return outputPeak.exchange (0.0f); }

    // botões dos pedais e do amp (id como "dist.drive", valor do botão 0..100 ou liga/desliga 0/1)
    void setParam (const juce::String& id, float value)
    {
        if (id == "voz.fone") { ouvirVoz.store (value > 0.5f); return; }
        if (id.startsWith ("voz.")) { voz.setParam (VozChain::paramIndex (id), value); return; }
        if (const int i = GuitarChain::paramIndex (id); i >= 0) chain.setParam (i, value); else chain.setReceita (id, value);
    }
    void definirReceitas (const juce::var& lista)
    {
        const juce::ScopedLock sl (deviceManager.getAudioCallbackLock());
        chain.definirReceitas (lista);
    }
    float takeMicPeak()                      { return micPeak.exchange (0.0f); }

    // Escolhas feitas na tela. "auto" = automático, "" = nenhuma, ou o nome do aparelho.
    void chooseGuitarInput (const juce::String& choice);
    void chooseVoiceInput (const juce::String& choice);
    void chooseOutput (const juce::String& name);        // "windows" = igual ao Windows
    void chooseCallOutput (const juce::String& name);    // "" = desligada
    void chooseDeviceType (const juce::String& typeName);
    void chooseBufferSize (int samples);

    struct Status
    {
        bool running = false, guitarDetected = false;
        double latencyMs = 0.0, sampleRate = 0.0, cpu = 0.0;      // cpu: 0 a 1, do tempo que há para calcular cada bloco
        int bufferSize = 0, falhas = 0;                           // falhas: blocos que não ficaram prontos a tempo
        juce::String deviceType, inputName, outputName;
    };

    Status getStatus();
    juce::var describeDevices();

    // chamado (na thread da tela) quando a lista de aparelhos ou a escolha muda
    std::function<void()> onDevicesChanged;

    // o que vai para o registro de erros: aparelho aberto e falhas (pode vir de outra thread)
    std::function<void (const juce::String&)> aoRegistrar;

    juce::AudioDeviceManager deviceManager;
    Groove groove;   // bateria + loop station (fase 3)
    Afinador afinador;   // enquanto ligado, o instrumento fica mudo
    Transmissao transmissao;
    TesteDeSaida testeDeSaida;

    // AudioIODeviceCallback
    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}
    void audioDeviceError (const juce::String& erro) override { registrar ("Aparelho de som: " + erro); }

private:
    void registrar (const juce::String& texto) { if (aoRegistrar) aoRegistrar (texto); }
    void configurar (const juce::AudioDeviceManager::AudioDeviceSetup&);
    juce::String ultimoAparelho;

    void preparar (double fs, int bloco, int atrasoEntrada, int atrasoSaida);
    void aplicarSincronia();
    juce::String chaveDaSincronia (bool microfone);

    Calibrador calibrador;
    bool medindo = false;
    int medido[2] { 0, 0 };                                  // da última calibração: 0 nenhuma, 1 mediu, −1 não captou
    int atrasoTotal = 0, atrasoSaida = 0, atrasoMic = 0;     // o que os aparelhos informam, em amostras
    double taxa = 48000;
    int blocoMaximo = 1024;

    // aparelhos a mais: o microfone (só entrada) e a saída da chamada (só saída)
    struct MicCallback : juce::AudioIODeviceCallback
    {
        AudioEngine& e;
        explicit MicCallback (AudioEngine& en) : e (en) {}
        void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                               const juce::AudioIODeviceCallbackContext&) override
        {
            for (int c = 0; c < numOut; ++c) if (out[c] != nullptr) juce::FloatVectorOperations::clear (out[c], n);
            if (numIn > 0 && in[0] != nullptr)
                e.ponteMic.escrever (in[0], numIn > 1 ? in[1] : nullptr, n);
        }
        void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
        void audioDeviceStopped() override {}
    };

    struct ChamadaCallback : juce::AudioIODeviceCallback
    {
        AudioEngine& e;
        explicit ChamadaCallback (AudioEngine& en) : e (en) {}
        void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* out, int numOut, int n,
                                               const juce::AudioIODeviceCallbackContext&) override
        {
            if (numOut == 0 || out[0] == nullptr) return;
            e.ponteChamada.ler (out[0], numOut > 1 ? out[1] : nullptr, n);
            for (int c = 2; c < numOut; ++c) if (out[c] != nullptr) juce::FloatVectorOperations::clear (out[c], n);
        }
        void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
        void audioDeviceStopped() override {}
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void applyOutputChoice();
    void abrirExtras();
    void fecharExtras();
    juce::AudioIODeviceType* tipoCompartilhado();
    void chooseDefaults();
    void applyGuitarChoice();
    void pickSmallBuffer();
    juce::String findGuitarInput();
    juce::String findVoiceInput();
    void saveSettings();

    juce::File audioFile;
    std::unique_ptr<juce::PropertiesFile> props;
    std::atomic<float> ganhoEntrada { 1.0f }, ganhoMic { 1.0f }, master { 0.6f }, guitarPeak { 0.0f }, outputPeak { 0.0f };

    // microfone e chamada
    Ponte ponteMic, ponteChamada;
    MicCallback micCb { *this };
    ChamadaCallback chamadaCb { *this };
    std::unique_ptr<juce::AudioIODevice> micDevice, chamadaDevice;
    juce::String micAberto, chamadaAberta;
    double extrasRate = 0;
    std::atomic<bool> chamadaLigada { false }, ouvirVoz { false };
    std::atomic<float> micPeak { 0.0f };

    // usados só na thread de áudio
    GuitarChain chain;
    VozChain voz;
    ViolaoChain violao;
    std::vector<float> micRawL, micRawR, micMono, micL, micR, vivoL, vivoR, tocaL, tocaR, callL, callR;
    float micEnv[2] {};
    std::vector<float> comGanho;
    float ganhoAgora = 1.0f, ganhoMicAgora = 1.0f;
    int instVisto = -1;
    float gain = 0.0f;
    efx::Limitador limite;
    float chanEnv[2] {};
    int chosenChannel = 0;

    JUCE_DECLARE_WEAK_REFERENCEABLE (AudioEngine)
};
