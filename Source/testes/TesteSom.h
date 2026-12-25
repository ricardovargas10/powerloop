#pragma once

#include <JuceHeader.h>
#include "../motor/AudioEngine.h"
#include "../AtalhosGlobais.h"
#include "../Dados.h"
#include "../Registro.h"
#include "TesteLoop.h"
#include "TestePedais.h"
#include "TestePresets.h"
#include "TesteBackup.h"
#include "TesteCorrecoes.h"

// Teste interno (PowerLoop.exe --teste-som <pasta>): grava em WAV o som dos pedais com uma guitarra simulada
// e escreve as medidas em .txt. Quem compara com a referência é o testes/testar.py.
namespace TesteSom
{
inline void rodar (const juce::File& folder)
{
    folder.createDirectory();
    folder.getChildFile ("0-versao.txt").replaceWithText (POWERLOOP_VERSAO);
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
        { "p8-saturacao", { { "delay.on", 0 }, { "rev.on", 0 }, { "sat.on", 1 } } },
        { "p9-saturacao-max", { { "delay.on", 0 }, { "rev.on", 0 }, { "sat.on", 1 }, { "sat.ganho", 100 } } },
        { "p10-chorus", { { "delay.on", 0 }, { "rev.on", 0 }, { "chorus.on", 1 } } },
        { "p11-vibrato", { { "delay.on", 0 }, { "rev.on", 0 }, { "chorus.on", 1 }, { "chorus.modo", 1 }, { "chorus.vel", 70 } } },
        { "p12-eco-analogico", { { "delay.on", 0 }, { "rev.on", 0 }, { "eco.on", 1 } } },
        { "p13-eco-modulado", { { "delay.on", 0 }, { "rev.on", 0 }, { "eco.on", 1 }, { "eco.modo", 1 } } },
        { "p14-eco-reverso", { { "delay.on", 0 }, { "rev.on", 0 }, { "eco.on", 1 }, { "eco.modo", 2 }, { "eco.mix", 100 } } },
        { "p15-reverb-de-mola", { { "delay.on", 0 }, { "rev.on", 0 }, { "mola.on", 1 } } },
        { "p16-oitavas", { { "delay.on", 0 }, { "rev.on", 0 }, { "oitavas.on", 1 } } },
        { "p17-phaser", { { "delay.on", 0 }, { "rev.on", 0 }, { "phaser.on", 1 } } },
        { "p18-phaser-intenso", { { "delay.on", 0 }, { "rev.on", 0 }, { "phaser.on", 1 }, { "phaser.modo", 1 }, { "phaser.res", 80 } } },
        { "p19-flanger", { { "delay.on", 0 }, { "rev.on", 0 }, { "flanger.on", 1 } } },
        { "p20-tremolo", { { "delay.on", 0 }, { "rev.on", 0 }, { "tremolo.on", 1 } } },
        { "p21-tremolo-cortado", { { "delay.on", 0 }, { "rev.on", 0 }, { "tremolo.on", 1 }, { "tremolo.modo", 1 }, { "tremolo.prof", 100 } } },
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

    // saturação, chorus, eco e reverb de mola: medidas e limites
    folder.getChildFile ("18-pedais-estereo.txt").replaceWithText (TestePedais::rodar (dry, fs));

    TestePresets::rodar (folder);

    // loop: gravação, camadas, marcador, corte, salvar e abrir
    folder.getChildFile ("17-loop.txt").replaceWithText (TesteLoop::rodar (folder));

    // loops salvos por versões anteriores (o testes/testar.py coloca as pastas aqui)
    folder.getChildFile ("19-loops-antigos.txt").replaceWithText (TesteLoop::abrirAntigos (folder.getChildFile ("loops-antigos")));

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
        g->prepare (fs, 960, 480);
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

    // saída, botões, valores inválidos, entrada da guitarra e calibração
    folder.getChildFile ("21-correcoes.txt").replaceWithText (TesteCorrecoes::rodar());

    // o que a pessoa salvou: cópia por versão, arquivo estragado e limite de cópias
    {
        juce::String txt;
        int falhas = 0;
        auto confere = [&] (const char* nome, bool ok) { txt << (ok ? "ok     " : "FALHOU ") << nome << "\n"; if (! ok) ++falhas; };
        const auto d = Dados::em (folder.getChildFile ("dados-teste"));
        d.app.deleteRecursively();
        auto le = [&d] (const char* chave) { return d.ler()[chave].toString(); };
        d.copiar ("0.0.1");
        confere ("sem nada salvo: nenhuma copia", ! d.copias().exists() && ! d.ler()["atual"].isString());
        d.salvar ("atual", "{\"bpm\":90}");
        d.salvar ("predefinicoes", "[1]");
        d.copiar ("0.0.2");
        d.salvar ("atual", "{\"bpm\":120}");
        d.copiar ("0.0.2");
        confere ("le o que salvou", le ("atual") == "{\"bpm\":120}" && le ("predefinicoes") == "[1]");
        confere ("a copia da versao fica como estava", d.copias().getChildFile ("0.0.2/atual.json").loadFileAsString() == "{\"bpm\":90}");
        d.salvar ("atual", "{\"bpm\":12");
        confere ("arquivo estragado: volta a copia", le ("atual") == "{\"bpm\":90}" && le ("predefinicoes") == "[1]");
        for (int i = 3; i < 10; ++i) { juce::Thread::sleep (20); d.copiar ("0.0." + juce::String (i)); }
        confere ("so as 5 ultimas copias", d.copias().getNumberOfChildFiles (juce::File::findDirectories) == 5 && d.copias().getChildFile ("0.0.9").exists() && ! d.copias().getChildFile ("0.0.2").exists());
        // registro de erros
        const auto reg = d.app.getChildFile ("registro.txt");
        Registro::abrir (d.app);
        Registro::escrever ("primeira linha\nsegunda");
        Registro::caiu (nullptr);
        const auto lido = reg.loadFileAsString();
        confere ("registro: hora, texto e onde caiu", lido.substring (2, 3) == "/" && lido.contains ("  primeira linha") && lido.contains ("Fechou com erro") && lido.contains ("PowerLoop+0x"));
        reg.replaceWithText (juce::String::repeatedString ("x", 600 * 1024));
        Registro::abrir (d.app);
        Registro::escrever ("novo");
        confere ("registro grande: guarda o anterior e comeca outro", reg.getSize() < 100 && d.app.getChildFile ("registro-anterior.txt").getSize() > 500000);

        txt << (falhas == 0 ? "TUDO CERTO" : "FALHAS") << "\n";
        folder.getChildFile ("20-dados.txt").replaceWithText (txt);
    }

    // backup e diagnóstico (0.4.6)
    folder.getChildFile ("22-backup.txt").replaceWithText (TesteBackup::rodar (folder.getChildFile ("backup-teste")));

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
        // com um programa de administrador ou um jogo na frente, o Windows não aceita teclas simuladas: aí o teste não vale, em vez de falhar
        const bool aceitas = SendInput (4, in, sizeof (INPUT)) == 4;
        juce::Thread::sleep (30);
        const bool vistas = aceitas && (GetAsyncKeyState (VK_F9) & 0x8000) != 0;
        SendInput (4, in + 4, sizeof (INPUT));
        for (int i = 0; i < 30 && disparou.isEmpty(); ++i) bombear (100);
        if (disparou.isEmpty() && ! vistas) disparou = "teclas simuladas bloqueadas";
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
}
