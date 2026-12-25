#pragma once

#include "Base.h"
#include "Amplificador.h"
#include "pedais/NoiseGate.h"
#include "pedais/Oitavas.h"
#include "pedais/WahWah.h"
#include "pedais/Compressor.h"
#include "pedais/Fuzz.h"
#include "pedais/DistorcaoSolo.h"
#include "pedais/Distortion.h"
#include "pedais/Saturacao.h"
#include "pedais/Phaser.h"
#include "pedais/Flanger.h"
#include "pedais/Chorus.h"
#include "pedais/Tremolo.h"
#include "pedais/Eco.h"
#include "pedais/Delay.h"
#include "pedais/ReverbDeMola.h"
#include "pedais/Reverb.h"
#include "pedais/Receita.h"

// Pedal novo: o arquivo dele em pedais (som e ajuste dos botões), os parâmetros nas três listas daqui, a posição
// na corrente (process) e a entrada na lista da tela (ui/estado/parametros.js).
//
// Corrente completa da guitarra:
// gate → (baixo) → oitavas → wah wah → compressor → [receitas de drive] → fuzz → distorção solo → distorção → saturação → amp → caixa
// → phaser → flanger → chorus → tremolo → [receitas de modulação e eco] → eco → delay → reverb de mola → reverb   (do phaser em diante, em estéreo)
class GuitarChain
{
public:
    enum Param
    {
        gateOn, gateLimite, gateSoltura,
        distOn, distDrive, distTom, distNivel,
        delayOn, delayTempo, delayRep, delayMix,
        revOn, revTamanho, revTom, revMix,
        ampOn, ampCanal, ampGanho, ampGrave, ampMedio, ampAgudo, ampPresenca, ampVolume,
        modoBaixo, bpm,
        wahOn, wahModo, wahPosicao, wahSens, wahIntens,
        compOn, compSust, compAtaque, compNivel,
        fuzzOn, fuzzSust, fuzzTom, fuzzVolume,
        soloOn, soloModo, soloDrive, soloTom, soloNivel,
        satOn, satGanho, satTom, satNivel,
        chorusOn, chorusModo, chorusVel, chorusProf, chorusNivel,
        ecoOn, ecoModo, ecoTempo, ecoRep, ecoMix,
        molaOn, molaDecai, molaTom, molaMix,
        oitavasOn, oitavasAbaixo, oitavasAcima, oitavasDireto,
        phaserOn, phaserModo, phaserVel, phaserProf, phaserRes,
        flangerOn, flangerVel, flangerProf, flangerIntens,
        tremoloOn, tremoloModo, tremoloVel, tremoloProf, tremoloNivel,
        numParams
    };

    static int paramIndex (const juce::String& id)
    {
        static const char* names[] = {
            "gate.on", "gate.limite", "gate.soltura",
            "dist.on", "dist.drive", "dist.tom", "dist.nivel",
            "delay.on", "delay.tempo", "delay.rep", "delay.mix",
            "rev.on", "rev.tamanho", "rev.tom", "rev.mix",
            "amp.on", "amp.canal", "amp.ganho", "amp.grave", "amp.medio", "amp.agudo", "amp.presenca", "amp.volume",
            "modo.baixo", "bpm",
            "wah.on", "wah.modo", "wah.posicao", "wah.sens", "wah.intens",
            "comp.on", "comp.sust", "comp.ataque", "comp.nivel",
            "fuzz.on", "fuzz.sust", "fuzz.tom", "fuzz.volume",
            "solo.on", "solo.modo", "solo.drive", "solo.tom", "solo.nivel",
            "sat.on", "sat.ganho", "sat.tom", "sat.nivel",
            "chorus.on", "chorus.modo", "chorus.vel", "chorus.prof", "chorus.nivel",
            "eco.on", "eco.modo", "eco.tempo", "eco.rep", "eco.mix",
            "mola.on", "mola.decai", "mola.tom", "mola.mix",
            "oitavas.on", "oitavas.abaixo", "oitavas.acima", "oitavas.direto",
            "phaser.on", "phaser.modo", "phaser.vel", "phaser.prof", "phaser.res",
            "flanger.on", "flanger.vel", "flanger.prof", "flanger.intens",
            "tremolo.on", "tremolo.modo", "tremolo.vel", "tremolo.prof", "tremolo.nivel"
        };

        for (int i = 0; i < numParams; ++i)
            if (id == names[i]) return i;

        return -1;
    }

    GuitarChain()
    {
        const float defaults[numParams] = { 1, 45, 30,   0, 65, 50, 55,   1, 62, 40, 25,   1, 55, 45, 30,
                                            1, 0, 62, 55, 48, 60, 40, 70,   0, 92,     // amp sempre limpo (canal 0)
                                            0, 0, 35, 60, 50,                         // wah wah (desligado)
                                            0, 55, 30, 25,                            // compressor
                                            0, 60, 45, 40,                            // fuzz
                                            0, 0, 55, 55, 42,                         // distorção solo
                                            0, 45, 55, 50,                            // saturação
                                            0, 0, 30, 50, 50,                         // chorus
                                            0, 0, 28, 35, 30,                         // eco
                                            0, 40, 60, 30,                            // reverb de mola
                                            0, 60, 35, 70,                            // oitavas
                                            0, 0, 30, 60, 40,                         // phaser
                                            0, 25, 60, 50,                            // flanger
                                            0, 0, 55, 60, 50 };                       // tremolo
        for (int i = 0; i < numParams; ++i) p[i].store (defaults[i]);
    }

    void setParam (int index, float v)
    {
        if (index < 0 || index >= numParams || ! std::isfinite (v)) return;
        p[index].store (juce::jlimit (0.0f, 240.0f, v));       // botões de 0 a 100; o andamento vai até 240
        ++version;
    }

    // os pedais de receita, na ordem em que o som passa. Quem chama segura o áudio (AudioEngine). Os que continuam mantêm os botões
    void definirReceitas (const juce::var& lista)
    {
        std::vector<std::unique_ptr<efx::Receita>> novas;
        if (auto* l = lista.getArray())
            for (auto& x : *l)
                if (auto r = efx::Receita::ler (x); r != nullptr && paramIndex (r->id + ".on") < 0 && novas.size() < 64)
                {
                    if (auto* velha = achaReceita (r->id)) { r->ligado = velha->ligado.load(); for (int i = 0; i < efx::Receita::maxControles; ++i) r->pedido[i] = velha->pedido[i].load(); }
                    r->prepare (fs, osFs);
                    novas.push_back (std::move (r));
                }
        receitas.swap (novas);
    }
    // botão de um pedal de receita: "blues.on", "blues.ganho", "blues.modo"
    void setReceita (const juce::String& nome, float v)
    {
        auto* r = achaReceita (nome.upToFirstOccurrenceOf (".", false, false));
        if (r == nullptr || ! std::isfinite (v)) return;
        const auto qual = nome.fromFirstOccurrenceOf (".", false, false);
        if (qual == "on") r->ligado = v; else if (qual == "modo") r->modo = juce::jlimit (0.0f, 2.0f, v);
        else if (const int i = r->nomes.indexOf (qual); i >= 0) r->pedido[i] = juce::jlimit (0.0f, 100.0f, v);
    }

    void prepare (double sampleRate, int maxBlock)
    {
        fs = sampleRate;
        maxBlock = juce::jmax (maxBlock, 64);

        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, false);
        oversampler->initProcessing ((size_t) maxBlock);
        osFs = fs * 4;

        mono.setSize (1, maxBlock, false, true, false);
        left.resize ((size_t) maxBlock); right.resize ((size_t) maxBlock);
        blockSize = maxBlock;

        gate.prepare (fs);
        octave.prepare (fs);
        delay.prepare (fs);
        reverb.prepare (fs);

        wah.prepare (fs);
        comp.prepare (fs, 10, 150);
        chorus.prepare (fs); eco.prepare (fs); mola.prepare (fs);
        oitavas.prepare (fs); phaser.prepare (fs); flanger.prepare (fs); tremolo.prepare (fs);
        molaResto = 0;
        for (auto* f : { &fGate, &fDist, &fDelay, &fRev, &fAmp, &fAmpPre, &fBass, &fWah, &fComp, &fFuzz, &fSolo, &fSat, &fChorus, &fEco, &fMola, &fOitavas, &fPhaser, &fFlanger, &fTremolo }) f->prepare (fs);
        fOitavas.value = p[oitavasOn] > 0.5f; fPhaser.value = p[phaserOn] > 0.5f; fFlanger.value = p[flangerOn] > 0.5f; fTremolo.value = p[tremoloOn] > 0.5f;
        fSat.value = p[satOn] > 0.5f; fChorus.value = p[chorusOn] > 0.5f; fEco.value = p[ecoOn] > 0.5f; fMola.value = p[molaOn] > 0.5f;
        fWah.value = p[wahOn] > 0.5f; fComp.value = p[compOn] > 0.5f; fFuzz.value = p[fuzzOn] > 0.5f; fSolo.value = p[soloOn] > 0.5f;
        fGate.value = p[gateOn] > 0.5f; fDist.value = p[distOn] > 0.5f; fAmp.value = fAmpPre.value = p[ampOn] > 0.5f;
        fBass.value = p[modoBaixo] > 0.5f; fDelay.value = p[delayOn] > 0.5f; fRev.value = p[revOn] > 0.5f;

        for (auto& r : receitas) r->prepare (fs, osFs);

        seenVersion = version.load();
        botoes.jaNoLugar (p);
        update();
        quebrado = false;
        fuzz.limpar(); solo.limpar(); dist.limpar(); sat.limpar(); amp.limpar();
    }

    int maxBlockSize() const { return blockSize; }

    // um valor inválido entrou nos filtros e não sai mais sozinho: fica em silêncio até o prepare
    bool quebrou() const { return quebrado.load(); }

    // processa um bloco mono e devolve esquerda/direita
    void process (const float* in, float* outL, float* outR, int n)
    {
        if (const int v = version.load(); seenVersion != v)
        {
            seenVersion = v;
            botoes.pedir (p, fs, [] (int i) { return ! naHora ((Param) i); });
            update();
        }
        for (int feito = 0; feito < n && ! quebrado; )
        {
            int m = n - feito;
            if (botoes.andando()) { m = juce::jmin (m, botoes.bloco); botoes.andar(); update(); }
            bloco (in != nullptr ? in + feito : nullptr, outL + feito, outR + feito, m);
            if (! efx::tudoFinito (outL + feito, m) || ! efx::tudoFinito (outR + feito, m)) quebrado = true;
            feito += m;
        }
        if (quebrado) { juce::FloatVectorOperations::clear (outL, n); juce::FloatVectorOperations::clear (outR, n); }
    }

private:
    // chaves e opções mudam na hora (a troca de cada pedal já tem a própria transição); o tempo do delay desliza sozinho
    static bool naHora (Param i)
    {
        switch (i)
        {
            case gateOn: case distOn: case delayOn: case revOn: case ampOn: case wahOn: case compOn: case fuzzOn: case soloOn: case satOn: case chorusOn: case ecoOn: case molaOn:
            case oitavasOn: case phaserOn: case flangerOn: case tremoloOn: case phaserModo: case tremoloModo:
            case wahModo: case soloModo: case chorusModo: case ecoModo: case ampCanal: case modoBaixo: case bpm: case delayTempo: return true;
            default: return false;
        }
    }

    efx::Receita* achaReceita (const juce::String& id) { for (auto& r : receitas) if (r->id == id) return r.get(); return nullptr; }

    void bloco (const float* in, float* outL, float* outR, int n)
    {
        for (auto& r : receitas) r->andar (fs, osFs);
        float* x = mono.getWritePointer (0);

        for (int i = 0; i < n; ++i)
        {
            float s = in != nullptr ? in[i] : 0.0f;
            if (! std::isfinite (s)) s = 0.0f;

            // noise gate
            const float g = fGate.next (p[gateOn] > 0.5f);
            const float gated = gate.process (s);
            s += (gated - s) * g;

            // baixo: uma oitava abaixo
            const float b = fBass.next (bassMode);
            if (b > 0 || octaveWarm)
            {
                const float o = octave.process (s);
                s += (o - s) * b;
                octaveWarm = b > 0;
            }

            // oitavas: desligado, não gasta nada; ao ligar, começa limpo
            const float oi = fOitavas.next (p[oitavasOn] > 0.5f);
            if (oi > 0) { if (! oitavasSoando) oitavas.limpar(); s += (oitavas.process (s) - s) * oi; }
            oitavasSoando = oi > 0;

            // wah wah
            const float wv = fWah.next (p[wahOn] > 0.5f);
            if (wv > 0) { const float w = wah.process (s); s += (w - s) * wv; }

            // compressor
            const float cv = fComp.next (p[compOn] > 0.5f);
            if (cv > 0) { const float c = comp.process (s); s += (c - s) * cv; }

            x[i] = s;
        }

        // distorção e pré do amp em 4x (som mais limpo, sem chiado digital)
        juce::dsp::AudioBlock<float> block (mono.getArrayOfWritePointers(), 1, (size_t) n);
        auto up = oversampler->processSamplesUp (block);
        float* u = up.getChannelPointer (0);
        const int un = (int) up.getNumSamples();
        const bool distWanted = p[distOn] > 0.5f, ampWanted = p[ampOn] > 0.5f;
        const bool fuzzWanted = p[fuzzOn] > 0.5f, soloWanted = p[soloOn] > 0.5f, satWanted = p[satOn] > 0.5f;

        for (auto& r : receitas)
        {
            if (r->tipo != efx::Receita::drive || (! r->quer() && r->fade.value <= 0)) { if (r->tipo == efx::Receita::drive) r->soando = false; continue; }
            if (! r->soando) { r->d.limpar(); r->soando = true; }
            float f = r->fade.value;
            for (int i = 0; i < un; ++i) { if ((i & 3) == 0) f = r->fade.next (r->quer()); u[i] += (r->d.process (u[i]) - u[i]) * f; }
        }

        for (int i = 0; i < un; ++i)
        {
            float s = u[i];

            const float fz = osFade (fFuzz, fFuzzOs, i, fuzzWanted);
            if (fz > 0) s += (fuzz.process (s) - s) * fz;

            const float so = osFade (fSolo, fSoloOs, i, soloWanted);
            if (so > 0) s += (solo.process (s) - s) * so;

            const float d = osFade (fDist, fDistOs, i, distWanted);
            if (d > 0) s += (dist.process (s) - s) * d;

            const float sa = osFade (fSat, fSatOs, i, satWanted);
            if (sa > 0) s += (sat.process (s) - s) * sa;

            const float a = osFade (fAmpPre, fAmpOs, i, ampWanted);
            if (a > 0) s += (amp.pre (s) - s) * a;

            u[i] = s;
        }

        oversampler->processSamplesDown (block);
        const bool phaserWanted = p[phaserOn] > 0.5f, flangerWanted = p[flangerOn] > 0.5f, tremoloWanted = p[tremoloOn] > 0.5f;
        const bool chorusWanted = p[chorusOn] > 0.5f, ecoWanted = p[ecoOn] > 0.5f, molaWanted = p[molaOn] > 0.5f;

        for (int i = 0; i < n; ++i)
        {
            float s = x[i];

            const float a = fAmp.next (ampWanted);
            if (a > 0) s += (amp.tomECaixa (s) - s) * a;

            // daqui em diante o som é estéreo. Phaser, flanger e chorus entram e saem em curva: a cópia pode estar em outra fase
            float sl = s, sr = s, wl, wr;
            auto curva = [] (float f) { return f * f * (3.0f - 2.0f * f); };
            const float pf = curva (fPhaser.next (phaserWanted));
            if (pf > 0) { if (! phaserSoando) phaser.limpar(); phaser.process (sl, sr, wl, wr); sl += (wl - sl) * pf; sr += (wr - sr) * pf; }
            phaserSoando = pf > 0;

            const float ff = curva (fFlanger.next (flangerWanted));
            if (ff > 0) { flanger.process (sl, sr, wl, wr); sl += (wl - sl) * ff; sr += (wr - sr) * ff; }
            else flanger.guardar (sl, sr);

            const float cf = curva (fChorus.next (chorusWanted)), centro = (sl + sr) * 0.5f;
            if (cf > 0) { chorus.process (centro, wl, wr); sl += (wl - sl) * cf; sr += (wr - sr) * cf; }
            else chorus.guardar (centro);

            const float tr = fTremolo.next (tremoloWanted);
            if (tr > 0) { const float g = 1.0f + (tremolo.process() - 1.0f) * tr; sl *= g; sr *= g; }

            for (auto& r : receitas)
            {
                if (r->tipo == efx::Receita::drive) continue;
                const bool quer = r->quer();
                if (r->tipo == efx::Receita::eco)
                {
                    float el, er;
                    r->ec->process ((sl + sr) * 0.5f * r->fade.next (quer), el, er);
                    sl += el * r->ec->mix; sr += er * r->ec->mix;
                    continue;
                }
                const float f = curva (r->fade.next (quer)), meio = (sl + sr) * 0.5f;
                if (r->tipo == efx::Receita::tremolo) { if (f > 0) { const float g = 1.0f + (r->tr->process() - 1.0f) * f; sl *= g; sr *= g; } continue; }
                if (f <= 0) { r->soando = false; if (r->tipo == efx::Receita::chorus) r->ch->guardar (meio); else if (r->tipo == efx::Receita::flanger) r->fl->guardar (sl, sr); continue; }
                if (r->tipo == efx::Receita::chorus) r->ch->process (meio, wl, wr);
                else if (r->tipo == efx::Receita::flanger) r->fl->process (sl, sr, wl, wr);
                else { if (! r->soando) r->ph->limpar(); r->ph->process (sl, sr, wl, wr); }
                r->soando = true;
                sl += (wl - sl) * f; sr += (wr - sr) * f;
            }

            // eco (as repetições continuam soando depois de desligar)
            {
                float el, er;
                eco.process ((sl + sr) * 0.5f * fEco.next (ecoWanted), el, er);
                sl += el * eco.mix; sr += er * eco.mix;
            }

            // delay (as repetições continuam soando depois de desligar)
            const float dl = fDelay.next (p[delayOn] > 0.5f);
            const float dw = delay.process ((sl + sr) * 0.5f * dl, delay.repete) * delay.mix;
            sl += dw; sr += dw;

            // reverb de mola: depois de desligar, a cauda termina e as molas param de ser calculadas
            const float mo = fMola.next (molaWanted);
            if (mo > 0) molaResto = (int) (fs * 5);
            if (molaResto > 0)
            {
                float ml, mr;
                mola.process ((sl + sr) * 0.5f * mo, ml, mr);
                sl += ml * mola.mix; sr += mr * mola.mix;
                if (--molaResto == 0) mola.limpar();
            }

            const float rv = fRev.next (p[revOn] > 0.5f);
            left[(size_t) i] = sl * rv;
            right[(size_t) i] = sr * rv;
            outL[i] = sl; outR[i] = sr;
        }

        // reverb estéreo (a cauda também continua depois de desligar)
        reverb.process (left.data(), right.data(), n);

        for (int i = 0; i < n; ++i)
        {
            outL[i] += left[(size_t) i] * reverb.mix;
            outR[i] += right[(size_t) i] * reverb.mix;
        }
    }

    // os fades da parte 4x andam a cada 4 amostras
    static float osFade (efx::Fade& f, float& held, int i, bool on) { if ((i & 3) == 0) held = f.next (on); return held; }

    // passa os botões para cada pedal quando algum muda
    void update()
    {
        auto v = [this] (Param i) { return botoes.agora[i]; };
        bassMode = v (modoBaixo) > 0.5f;

        gate.ajustar (v (gateLimite), v (gateSoltura));
        wah.ajustar (v (wahModo), v (wahPosicao), v (wahSens), v (wahIntens));
        comp.ajustar (v (compSust), v (compAtaque), v (compNivel));
        fuzz.ajustar (osFs, v (fuzzSust), v (fuzzTom), v (fuzzVolume));
        solo.ajustar (osFs, v (soloModo), v (soloDrive), v (soloTom), v (soloNivel));
        dist.ajustar (osFs, v (distDrive), v (distTom), v (distNivel));
        sat.ajustar (osFs, v (satGanho), v (satTom), v (satNivel));
        amp.ajustar (fs, osFs, bassMode, v (ampCanal), v (ampGanho), v (ampGrave), v (ampMedio), v (ampAgudo), v (ampPresenca), v (ampVolume));
        chorus.ajustar (v (chorusModo), v (chorusVel), v (chorusProf), v (chorusNivel));
        oitavas.ajustar (v (oitavasAbaixo), v (oitavasAcima), v (oitavasDireto));
        phaser.ajustar (v (phaserModo), v (phaserVel), v (phaserProf), v (phaserRes));
        flanger.ajustar (v (flangerVel), v (flangerProf), v (flangerIntens));
        tremolo.ajustar (v (tremoloModo), v (tremoloVel), v (tremoloProf), v (tremoloNivel));
        eco.ajustar (v (ecoModo), v (ecoTempo), v (ecoRep), v (ecoMix));
        delay.ajustar (fs, v (bpm), v (delayTempo), v (delayRep), v (delayMix));
        mola.ajustar (v (molaDecai), v (molaTom), v (molaMix));
        reverb.ajustar (v (revTamanho), v (revTom), v (revMix));
    }

    std::atomic<float> p[numParams];
    std::atomic<int> version { 0 };
    int seenVersion = -1;
    efx::Botoes<numParams> botoes;
    std::atomic<bool> quebrado { false };

    double fs = 48000, osFs = 192000;
    int blockSize = 0;
    std::vector<std::unique_ptr<efx::Receita>> receitas;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> mono;
    std::vector<float> left, right;

    efx::Gate gate;
    efx::OctaveDown octave;
    efx::Oitavas oitavas;
    efx::WahWah wah;
    efx::Compressor comp;
    efx::Fuzz fuzz;
    efx::DistorcaoSolo solo;
    efx::Distortion dist;
    efx::Saturacao sat;
    efx::Amplificador amp;
    efx::Phaser phaser;
    efx::Flanger flanger;
    efx::Chorus chorus;
    efx::Tremolo tremolo;
    efx::Eco eco;
    efx::Delay delay;
    efx::ReverbMola mola;
    efx::Reverb reverb;

    efx::Fade fGate, fDist, fDelay, fRev, fAmp, fAmpPre, fBass, fWah, fComp, fFuzz, fSolo, fSat, fChorus, fEco, fMola, fOitavas, fPhaser, fFlanger, fTremolo;
    float fDistOs = 0, fAmpOs = 0, fFuzzOs = 0, fSoloOs = 0, fSatOs = 0;
    int molaResto = 0;
    bool octaveWarm = false, bassMode = false, oitavasSoando = false, phaserSoando = false;
};
