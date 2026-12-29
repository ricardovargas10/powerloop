#pragma once

#include <JuceHeader.h>
#include "Bateria.h"
#include "Faixa.h"

// Bateria e loop station.
// A bateria tem o próprio liga/desliga. Com um loop tocando, o compasso é o dele: ela recomeça no 1 a cada volta. Sem loop, anda sozinha.
// O loop é um só: a primeira gravação define o tamanho, e todas as faixas usam o mesmo tamanho e a mesma posição.
// Cada Rec soma uma camada na faixa, no ponto do loop em que foi tocada. O silêncio faz parte do tempo.

// ---------- bateria + loop station ----------
class Groove : public LoopTipos
{
public:
    Groove()
    {
        tracks.reserve (64);
        historico.reserve (4096);
        for (auto& p : pattern) p.store (0);
    }

    // ===== thread de áudio =====
    // roundTripLatency: da saída até a gravação; outLatency: só a parte da saída (até você ouvir)
    void prepare (double sampleRate, int roundTripLatency, int outLatency)
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        fs = sampleRate;
        latency = juce::jmax (0, roundTripLatency);
        saidaLat = juce::jlimit (0, latency, outLatency);
        volBateria = -1.0f;
        drums.prepare (fs);
        fadeIn = juce::jmax (1, (int) (0.003 * fs));
        fadeOut = juce::jmax (1, (int) (0.015 * fs));
        cruza = juce::jmax (1, (int) (0.005 * fs));
        recomputeTiming();
    }

    // L/R chegam com a guitarra ao vivo (já com pedais); saem com o loop + bateria somados.
    // micL/micR: o microfone já tratado (voz ou violão); vai pra faixa quando ela é de violão ou voz.
    // tocaL/tocaR (opcionais): só os loops e a bateria, sem o som ao vivo e sem o metrônomo.
    void process (float* L, float* R, const float* micL, const float* micR, int n, float* tocaL = nullptr, float* tocaR = nullptr) noexcept
    {
        if (tocaL != nullptr) { juce::FloatVectorOperations::clear (tocaL, n); juce::FloatVectorOperations::clear (tocaR, n); }
        // a tela segura a trava por microssegundos: espera um pouco em vez de perder o bloco
        bool travou = false;
        for (int k = 0; k < 4000 && ! (travou = lock.tryEnter()); ++k) {}
        if (! travou) return;
        blocoMs = juce::Time::getMillisecondCounterHiRes();
        blocoN = n;

        const float dv = drumVolume.load(), cv = clickVolume.load();
        if (volBateria < 0.0f) { volBateria = dv; volClique = cv; }
        const bool drumsRunning = drumsOn.load (std::memory_order_relaxed);
        const int beatLen = stepStart[4];
        // um loop fechado um pouco depois do compasso: nessa sobra não entra outro 1, que bateria junto com o da volta
        const int sobra = laco.len > barLen ? laco.len % barLen : 0, fimDosCompassos = sobra < stepStart[2] ? laco.len - sobra : laco.len;

        for (int i = 0; i < n; ++i)
        {
            const float liveL = L[i], liveR = R[i];
            float addL = 0, addR = 0;

            const bool andando = tocando && laco.len > 0 && esperaInicio == 0, sobrando = andando && loopPos >= fimDosCompassos;

            // bateria
            if (drumsRunning)
            {
                bool umAtrasado = false;
                if (const int p = andando ? loopPos % barLen : drumPos; p != drumPos)
                {
                    umAtrasado = p > 0 && p < stepStart[2] && drumPos >= barLen - stepStart[2];      // o loop começou logo antes do 1 da bateria: ele toca agora
                    drumPos = p;
                    achaPasso();
                }
                if ((drumPos == 0 && ! sobrando) || umAtrasado)
                {
                    crashNow = fillThisBar;
                    fillThisBar = fillRequest.exchange (false);
                    if (desdeUm >= stepStart[1]) { triggerStep (0); desdeUm = 0; }                   // o 1 acabou de tocar: não repete
                    nextStep = drumPos == 0 ? 1 : juce::jmax (1, nextStep);
                }
                else if (nextStep < 16 && drumPos == stepStart[nextStep])
                {
                    if (! sobrando) triggerStep (nextStep);
                    ++nextStep;
                }

                if (desdeUm < 1 << 29) ++desdeUm;
                if (++drumPos >= barLen) { drumPos = 0; nextStep = 0; }
            }

            // marcação de compasso (4 tempos, no andamento): recomeça no 1 da primeira gravação e no 1 de cada volta.
            // O clique do metrônomo vai só para a saída (fone); a gravação usa a entrada, então ele nunca é gravado.
            {
                bool contando = false, comecou = false;
                for (auto& tp : tracks)
                {
                    const int st = tp->estado.load (std::memory_order_relaxed);
                    if (st == Contagem) contando = true;
                    if (st == Gravando && tp->primeira && tp->escritas == 0) comecou = true;
                }
                if (andando)      { metroPos = loopPos % barLen; metroCompasso = loopPos / barLen; }
                else if (comecou) { metroPos = 0; metroCompasso = 0; }
                if (! contando && ! sobrando && metronomo.load (std::memory_order_relaxed))
                    for (int b = 0; b < 4; ++b)
                        if (metroPos == stepStart[b * 4]) drums.click (b == 0);
                if (++metroPos >= barLen) { metroPos = 0; ++metroCompasso; }
            }

            // gravação
            for (auto& tp : tracks)
            {
                Track& t = *tp;
                const int st = t.estado.load (std::memory_order_relaxed);

                if (st == Contagem)
                {
                    for (int b = 0; b < 4; ++b)
                        if (t.contagem == b * beatLen) drums.click (b == 0);
                    if (++t.contagem >= 4 * beatLen) comecaGravar (t);
                }
                else if (t.escrevendo != nullptr)
                {
                    if (t.instrumento.load (std::memory_order_relaxed) >= 2)
                        gravaAmostra (t, micL != nullptr ? micL[i] : 0.0f, micR != nullptr ? micR[i] : 0.0f);
                    else
                        gravaAmostra (t, liveL, liveR);
                }
            }

            // o loop: uma posição só, todas as faixas juntas
            if (esperaInicio > 0) --esperaInicio;
            else if (tocando && laco.len > 0)
            {
                float gt = 1.0f;
                if (entrada < fadeIn) gt = (float) entrada++ / (float) fadeIn;
                if (acao != Nada) gt *= (float) saindo / (float) juce::jmax (1, saidaTotal);

                const Onde o = onde (laco, loopPos);
                for (auto& tp : tracks)
                {
                    Track& t = *tp;
                    if (t.hidden.load (std::memory_order_relaxed)) continue;
                    const float alvo = t.muted.load (std::memory_order_relaxed) ? 0.0f : t.volume.load (std::memory_order_relaxed);
                    t.ganho += (alvo - t.ganho) * 0.002f;
                    if (t.camadas.empty() || t.ganho < 1.0e-5f) continue;

                    float sl = 0, sr = 0;
                    for (auto& c : t.camadas)
                    {
                        float cl, cr;
                        ler (*c, laco, o, loopPos, cl, cr);
                        sl += cl; sr += cr;
                    }
                    const float g = t.ganho * gt;
                    addL += sl * g;
                    addR += sr * g;
                }

                if (++loopPos >= laco.len) loopPos = 0;
                if (acao != Nada && --saindo <= 0)
                {
                    if (acao == Saltar) { loopPos = saltoPara; entrada = 0; }
                    else                { loopPos = 0; tocando = false; }
                    acao = Nada;
                }
            }

            volBateria += (dv - volBateria) * 0.002f;
            volClique += (cv - volClique) * 0.002f;
            const float bat = drums.renderDrums() * volBateria;
            const float d = bat + drums.renderClick() * volClique;
            if (tocaL != nullptr) { tocaL[i] = addL + bat; tocaR[i] = addR + bat; }
            L[i] = liveL + addL + d;
            R[i] = liveR + addR + d;
        }

        for (auto& t : tracks)
        {
            t->escritasShared.store (t->escritas, std::memory_order_relaxed);
            t->somShared.store (t->somEm, std::memory_order_relaxed);
        }
        posShared.store (loopPos, std::memory_order_relaxed);
        tocandoShared.store (tocando && acao != Parar, std::memory_order_relaxed);
        drumPosShared.store (drumPos, std::memory_order_relaxed);
        metroShared.store (metroPos, std::memory_order_relaxed);
        compassoShared.store (metroCompasso, std::memory_order_relaxed);
        lock.exit();
    }

    // ===== thread da tela =====

    // chamado ~30x por segundo: separa memória pra quem está gravando e fecha gravação que encheu
    void service()
    {
        for (auto& t : tracks)
        {
            if (t->estado != Gravando) continue;
            t->dirty = true;

            if (t->primeira)
            {
                if (auto* w = t->grava.get())
                {
                    const int need = (t->escritasShared.load() + chunkLen / 2) / chunkLen + 2;
                    while (w->chunks.load() < need && w->addChunk()) {}
                }
                // duração em compassos: fecha sozinho, um pouco antes do fim, e o loop começa a tocar na hora certa
                if (const int alvo = compassos.load() * barLen; alvo > 0 && (t->exata || t->somShared.load() >= 0))
                {
                    { const juce::SpinLock::ScopedLockType sl (lock); if (t->estado == Gravando && t->primeira && ateOFim (*t, t->exata ? t->atraso : t->somEm, alvo) < (int) (0.1 * fs)) finaliza (*t, 0, alvo); }
                    emptyTrash();
                    if (t->estado != Gravando) continue;
                }
                if (t->encheu.exchange (false))
                {
                    { const juce::SpinLock::ScopedLockType sl (lock); if (t->estado == Gravando) finaliza (*t); }
                    emptyTrash();
                }
            }
            else if (t->querReserva.exchange (false) && laco.cheio > 0)
            {
                auto a = std::make_unique<Audio> (laco.cheio);
                const juce::SpinLock::ScopedLockType sl (lock);
                if (t->reserva == nullptr) t->reserva = std::move (a);
            }
        }
        for (auto& t : tracks) juntaCamadas (*t);
    }

    void setBpm (float v)
    {
        v = juce::jlimit (40.0f, 240.0f, v);
        if (std::abs (v - bpm) < 0.01f) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        bpm = v;
        recomputeTiming();
    }

    float getBpm() const                  { return bpm; }
    // o andamento em que o loop gravado tem um número inteiro de compassos, o mais perto do atual
    float andamentoDoLoop() const
    {
        if (laco.len <= 0) return bpm;
        double b = juce::jmax (1.0, std::round (laco.len / (double) barLen)) * 4 * 60 * fs / laco.len;
        while (b > 240) b /= 2;
        while (b < 40) b *= 2;
        return (float) b;
    }
    void setCompassos (int n)             { compassos.store (juce::jlimit (0, 16, n)); }      // duração da primeira gravação; 0 = livre
    void setMode (int m)                  { mode.store (juce::jlimit (0, 2, m)); }
    void setDrumVolume (float v0to100)    { const float g = v0to100 / 100.0f; drumVolume.store (g * g * 1.2f); }
    void setMetronomoVolume (float v0to100) { const float g = v0to100 / 100.0f; clickVolume.store (g * g * 1.25f); }   // 80 = o nível de sempre
    void setPattern (int lane, int mask)  { if (lane >= 0 && lane < 3) pattern[lane].store ((uint16_t) mask); }
    void setCountIn (bool on)             { countIn.store (on); }
    void setMetronomo (bool on)           { metronomo.store (on); }
    void setMicLatency (int samples)      { micLatency = juce::jmax (0, samples); }
    // vale para as próximas gravações (roundTrip e out como no prepare)
    void setLatency (int roundTrip, int out)
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        latency = juce::jmax (0, roundTrip);
        saidaLat = juce::jlimit (0, latency, out);
    }
    int instrumentoAtual() const          { return instAtual.load (std::memory_order_relaxed); }

    // escolha lá de cima: o que você está tocando agora (guitarra, baixo ou violão), gravando ou não
    void setInstrumentoAtual (int v)      { instAtual = juce::jlimit (0, 2, v); }

    // botão de instrumento da faixa: muda a faixa e já deixa o som pronto pra tocar esse instrumento
    // (voz não mexe no que você está tocando: a voz passa sempre pelo microfone)
    void setInstrument (int id, int v)
    {
        v = juce::jlimit (0, 3, v);
        if (auto* t = find (id)) t->instrumento = v;
        if (v < 3) instAtual = v;
    }

    // zoom do corte: a tela pede a onda de perto do trecho [de, ate] do loop inteiro
    void pedirDetalhe (int id, double de, double ate)
    {
        if (auto* t = find (id))
        {
            t->detDe = juce::jlimit (0.0, 1.0, de);
            t->detAte = juce::jlimit (t->detDe, 1.0, ate);
            t->detalhe = true; t->dirty = true;
        }
    }
    void requestFill()                    { if (drumsOn) fillRequest.store (true); }

    void setDrums (bool on)
    {
        if (on == drumsOn.load()) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        drumPos = 0;
        nextStep = 0;
        desdeUm = 1 << 29;
        fillThisBar = crashNow = false;
        fillRequest = false;
        drumsOn = on;
    }

    bool drumsRunning() const { return drumsOn; }

    void reset()
    {
        std::vector<std::unique_ptr<Track>> old;
        std::vector<Hist> velho;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            old.swap (tracks);
            tracks.reserve (64);
            zeraLaco();
        }
        velho.swap (historico);
        historico.reserve (4096);
    }

    void addTrack (int id)
    {
        auto t = std::make_unique<Track>();
        t->id = id;
        t->instrumento = instAtual.load();   // faixa nova já vem com o instrumento que você está tocando
        const juce::SpinLock::ScopedLockType sl (lock);
        tracks.push_back (std::move (t));
    }

    void hideTrack (int id, bool hide)
    {
        auto* t = find (id);
        if (t == nullptr) return;
        std::vector<std::unique_ptr<Audio>> outras;
        if (! hide && laco.cheio > 0 && t->guardado.cheio != laco.cheio)   // enquanto estava removida, começou outro loop
            for (auto& c : t->camadas) outras.push_back (repetida (*c, t->guardado, laco));
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            if (hide)
            {
                if (t->estado == Gravando) finaliza (*t);
                else if (t->estado == Contagem) cancela (*t);
                paraDeEscrever (*t);
                t->guardado = laco;
            }
            else if (! outras.empty())
            {
                for (size_t i = 0; i < outras.size(); ++i) std::swap (t->camadas[i], outras[i]);
            }
            else if (laco.cheio <= 0 && ! t->camadas.empty()) laco = t->guardado;
            t->hidden = hide;
            confereLaco();
        }
        tudoMudou();
        emptyTrash();
    }

    void discardTrack (int id)
    {
        std::unique_ptr<Track> old;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto it = tracks.begin(); it != tracks.end(); ++it)
                if ((*it)->id == id) { old = std::move (*it); tracks.erase (it); break; }
            for (auto it = historico.begin(); it != historico.end();)
            {
                if (it->id != id) { ++it; continue; }
                for (auto& c : it->camadas) dispose (std::move (c));
                it = historico.erase (it);
            }
            confereLaco();
        }
        emptyTrash();
    }

    // Rec da faixa: começa a gravar uma camada; de novo, encerra. O loop segue tocando.
    // Sem loop, a primeira gravação define o tamanho: do primeiro som (ou do fim da contagem) até o Rec final.
    // idadeMs: há quanto tempo o botão foi apertado (a tela informa); negativo = exatamente no fim do último bloco.
    void pressRec (int id, double idadeMs = -1.0)
    {
        auto* t = find (id);
        if (t == nullptr) return;

        // do fim do último bloco até o momento em que o botão foi apertado, em amostras (com a trava)
        const double agora = juce::Time::getMillisecondCounterHiRes();
        auto medeDesvio = [this, agora, idadeMs]
        {
            return idadeMs < 0 ? 0 : juce::jlimit ((int) (-0.15 * fs), (int) (0.05 * fs),
                                                   (int) ((agora - juce::jmin (100.0, idadeMs) - blocoMs) * 0.001 * fs) - blocoN);
        };

        if (t->estado == Gravando || t->estado == Contagem)
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            const int desvio = medeDesvio();
            if (t->estado == Gravando) finaliza (*t, desvio); else cancela (*t);
        }
        else
        {
            {
                // outra faixa gravando a mesma entrada (ou a primeira gravação): encerra e a gravação passa para esta
                const juce::SpinLock::ScopedLockType sl (lock);
                const int desvio = medeDesvio();
                for (auto& u : tracks)
                {
                    if (u.get() == t) continue;
                    if (u->estado == Contagem) cancela (*u);
                    else if (u->estado == Gravando && (u->primeira || (u->instrumento >= 2) == (t->instrumento >= 2))) finaliza (*u, desvio);
                }
            }

            const int cheio = laco.cheio;
            auto a = std::make_unique<Audio> (cheio);
            if (cheio <= 0) { a->addChunk(); a->addChunk(); }

            const juce::SpinLock::ScopedLockType sl (lock);
            paraDeEscrever (*t);
            dispose (std::move (t->grava));
            dispose (std::move (t->reserva));
            t->grava = std::move (a);
            t->primeira = cheio <= 0;
            t->exata = countIn;
            t->atraso = t->instrumento >= 2 ? micLatency : latency;
            t->contagem = 0; t->escritas = 0; t->somEm = -1;
            t->escritasShared = 0; t->somShared = -1;
            if (t->instrumento < 3) instAtual = t->instrumento.load();
            else if (instAtual.load() == 2) instAtual = 0;   // gravar voz: o microfone sai do modo violão
            if (countIn && (t->primeira || ! tocando || acao == Parar)) t->estado = Contagem;
            else comecaGravar (*t);
            t->dirty = true;
        }
        emptyTrash();
    }

    void stopAll()
    {
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto& t : tracks)
            {
                if (t->estado == Gravando)      finaliza (*t);
                else if (t->estado == Contagem) cancela (*t);
            }
            if (tocando) { acao = Parar; saindo = saidaTotal = fadeOut; }
            else loopPos = 0;
            tocandoShared = false;
            drumsOn = false;
        }
        emptyTrash();
    }

    void playAll()
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        if (laco.len > 0 && (! tocando || acao == Parar)) comecaTocar();
    }

    // o botão de tocar/parar mostra "parar" quando isto é verdade
    bool anythingPlaying() const
    {
        if (tocandoShared || (drumsOn && laco.len <= 0)) return true;
        for (auto& t : tracks)
            if (t->estado == Gravando || t->estado == Contagem) return true;
        return false;
    }

    void setMuted (int id, bool m)          { if (auto* t = find (id)) t->muted = m; }
    void setTrackVolume (int id, float v)   { if (auto* t = find (id)) { const float g = v / 80.0f; t->volume = g * g; } }

    // Corte do loop inteiro, para todas as faixas: ini e fim de 0 a 1 da primeira gravação, e os trechos aparados
    // [[a, b], ...] na mesma régua, que saem do loop. (false = há uma gravação em andamento)
    bool setCorte (double ini, double fim, const juce::var& aparos = {})
    {
        if (laco.cheio <= 0) return true;
        const int ml = juce::jmin (laco.cheio, minLen());
        const int i0 = juce::jlimit (0, laco.cheio - ml, (int) std::round (ini * laco.cheio));
        const int i1 = juce::jlimit (i0 + ml, laco.cheio, (int) std::round (fim * laco.cheio));
        std::vector<std::pair<int, int>> r;
        if (auto* arr = aparos.getArray())
            for (auto& x : *arr)
                if (x.isArray() && x.size() >= 2)
                    r.push_back ({ (int) std::round ((double) x[0] * laco.cheio), (int) std::round ((double) x[1] * laco.cheio) });
        return mudaJanela (i0, i1, std::move (r));
    }

    // volta para o começo e o fim marcados na gravação (os trechos aparados ficam)
    bool autoCorte()
    {
        std::vector<std::pair<int, int>> r;
        for (int i = 0; i < laco.ap.n; ++i) r.push_back ({ laco.ap.ini[i], laco.ap.fim[i] });
        return laco.cheio <= 0 || mudaJanela (laco.autoIni, laco.autoIni + laco.autoLen, std::move (r));
    }

    // marcador: um só para todas as faixas (0 a 1 do loop). Tocando, todas pulam juntas; parado, o Play sai dali.
    void setPosicao (double frac)
    {
        if (laco.len <= 0) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        for (auto& t : tracks) if (t->estado == Gravando) return;   // gravando, o marcador não sai do lugar
        const int alvo = juce::jlimit (0, laco.len - 1, (int) std::round (frac * laco.len));
        if (tocando && acao != Parar) { saltoPara = alvo; acao = Saltar; saindo = saidaTotal = fadeIn; }
        else { if (tocando) { tocando = false; acao = Nada; } loopPos = alvo; posShared = alvo; }
    }

    // Apagar: a faixa fica vazia (Desfazer recupera). Sem nenhuma faixa com som, o tamanho do loop fica livre.
    void clearTrack (int id)
    {
        auto* t = find (id);
        if (t == nullptr) return;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            ++grupo;
            apaga (*t);
            confereLaco();
            limitaHistorico();
        }
        tudoMudou();
        emptyTrash();
    }

    // Desfaz a última camada ou o último Apagar. Gravando, cancela a gravação.
    bool undo()
    {
        bool fez = false;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto& t : tracks)
                if (t->estado == Gravando || t->estado == Contagem) { cancela (*t); fez = true; }

            for (int i = (int) historico.size() - 1; i >= 0 && ! fez; --i)
            {
                auto* t = find (historico[(size_t) i].id);
                if (t == nullptr || t->hidden) continue;
                fez = true;
                if (! historico[(size_t) i].apagou)
                {
                    if (! t->camadas.empty())
                    {
                        paraDeEscrever (*t);
                        dispose (std::move (t->camadas.back()));
                        t->camadas.pop_back();
                    }
                    if (t->camadas.empty()) t->estado = Vazia;
                    historico.erase (historico.begin() + i);
                    break;
                }
                const int g = historico[(size_t) i].grupo;
                for (int j = i; j >= 0; --j)
                {
                    auto& h = historico[(size_t) j];
                    if (! h.apagou || h.grupo != g) continue;
                    if (auto* u = find (h.id))
                    {
                        if (laco.cheio <= 0) laco = h.laco;
                        if (h.laco.cheio == laco.cheio && u->camadas.empty())
                        {
                            for (auto& c : h.camadas) u->camadas.push_back (std::move (c));
                            u->estado = ComSom;
                        }
                    }
                    for (auto& c : h.camadas) dispose (std::move (c));
                    historico.erase (historico.begin() + j);
                }
            }
            if (fez) confereLaco();
        }
        tudoMudou();
        emptyTrash();
        return fez;
    }

    juce::var describe() const;

    // desenho das ondas que mudaram. Tudo na mesma régua: o loop.
    juce::var takePeaks();

    // ===== salvar e abrir loops =====
    // Exportar para outros programas: uma volta do loop em WAV de 24 bits, como se ouve (a bateria e o metrônomo não entram).
    bool exporta (const juce::File& arquivo) const;
    // um arquivo por faixa gravada, com as mudas também; faixas: [{ id, nome }]. Devolve quantos gravou (0 = não deu)
    int exportaFaixas (const juce::File& pasta, const juce::var& faixas) const;

    // pasta do loop: faixa-N.wav (as camadas somadas) + projeto.json. Todas as faixas têm o tamanho do loop inteiro.
    bool saveProject (const juce::File& folder, const juce::var& faixas, const juce::var& extra, const juce::var& ficha = {});
    bool comecaGuardar (const juce::File& folder, const juce::var& faixas, const juce::var& extra, const juce::var& ficha = {});
    int guardaUmPouco (double ms);
    void paraDeGuardar()                  { guardando = nullptr; }

    // abre o loop salvo no lugar das faixas atuais; devolve a lista pra tela (so >= 0: lê o som só dessa faixa)
    juce::var loadProject (const juce::File& folder, int firstId, int so = -1);

    // Traz para a faixa vazia a gravação de um loop salvo. Sem loop, ela define o tamanho (com o corte dela);
    // em um loop de outro tamanho, repete até preencher. Devolve os dados da faixa, ou vazio se não deu.
    juce::var carregaFaixa (int id, const juce::File& folder, int indice);

    bool ocupado() const
    {
        for (auto& t : tracks) if (t->estado == Gravando || t->estado == Contagem) return true;
        return false;
    }

    bool hasAudio() const
    {
        for (auto& t : tracks)
            if (! t->hidden && t->estado != Vazia) return true;
        return false;
    }

private:
    enum Acao { Nada = 0, Parar, Saltar };

    // o que o Desfazer sabe reverter: uma camada gravada ou um Apagar (com as camadas guardadas)
    struct Hist
    {
        int id = 0;
        bool apagou = false;
        int grupo = 0;
        std::vector<std::unique_ptr<Audio>> camadas;
        Laco laco;
    };

    Track* find (int id)
    {
        for (auto& t : tracks)
            if (t->id == id) return t.get();
        return nullptr;
    }

    int minLen() const { return (int) (0.15 * fs); }

    // ---- com a trava (thread de áudio ou da tela) ----
    float emenda (int p, int len) const noexcept   // loop cortado: rampa curta onde o fim encontra o começo
    {
        if (p < fadeIn) return (float) p / (float) fadeIn;
        if (len - p <= fadeOut) return (float) (len - p) / (float) fadeOut;
        return 1.0f;
    }

    // Onde o ponto p do loop está na gravação. Logo depois de um trecho aparado, "antes" é a continuação do som de
    // antes dele: os dois se cruzam em 5 ms e a emenda não estala.
    struct Onde { int k = 0, antes = -1; float mix = 1.0f; };

    Onde onde (const Laco& lc, int p) const noexcept
    {
        Onde o; o.k = lc.ini + p;
        for (int i = 0; i < lc.ap.n && o.k >= lc.ap.ini[i]; ++i)
        {
            o.k += lc.ap.fim[i] - lc.ap.ini[i];
            const int q = o.k - lc.ap.fim[i];
            o.antes = q < cruza ? lc.ap.ini[i] + q : -1;
            o.mix = (float) q / (float) cruza;
        }
        return o;
    }

    void ler (const Audio& c, const Laco& lc, const Onde& o, int p, float& l, float& r) const noexcept
    {
        l = c.l (c.zero + o.k);
        r = c.r (c.zero + o.k);
        if (o.antes >= 0)
        {
            l = l * o.mix + c.l (c.zero + o.antes) * (1.0f - o.mix);
            r = r * o.mix + c.r (c.zero + o.antes) * (1.0f - o.mix);
        }
        if (c.janIni != lc.ini || c.janVao != lc.vao) { const float g = emenda (p, lc.len); l *= g; r *= g; }
    }

    // Escreve no ponto p do loop. Perto de cada emenda, o som segue um pouco (e começa um pouco antes) na parte que
    // está fora do loop: assim a camada continua sem estalo se o corte mudar ou o trecho aparado voltar.
    void escreveNoLoop (Audio& a, const Laco& lc, int p, float l, float r, bool soma) const noexcept
    {
        const int k = lc.ponto (p);
        a.escreve (a.zero + k, l, r, soma);

        auto copia = [&] (int sai, int entra)     // o som sai em "sai" e continua em "entra"
        {
            const int d = k - entra, f = sai - k;
            int alvo = -1; float g = 0;
            if (d >= 0 && d < 2 * cruza)  { alvo = sai + d;   g = d < cruza ? 1.0f : (float) (2 * cruza - d) / (float) cruza; }
            else if (f > 0 && f <= cruza) { alvo = entra - f; g = (float) (cruza - f) / (float) cruza; }
            if (alvo >= 0 && alvo < lc.cheio) a.escreve (a.zero + alvo, l * g, r * g, soma);
        };
        for (int i = 0; i < lc.ap.n; ++i) copia (lc.ap.ini[i], lc.ap.fim[i]);
        if (! a.completa) copia (lc.ini + lc.vao, lc.ini);
    }

    void comecaTocar() noexcept
    {
        if (acao == Parar) loopPos = 0;
        acao = Nada; entrada = 0; tocando = true; esperaInicio = 0;
        tocandoShared = true;
        for (auto& t : tracks) t->ganho = t->muted ? 0.0f : t->volume.load();
    }

    void comecaGravar (Track& t) noexcept
    {
        t.escritas = 0; t.desde = 0; t.cauda = 0; t.somEm = -1;
        if (! t.primeira)
        {
            if (! tocando || acao == Parar) comecaTocar();
            else if (acao == Saltar) { loopPos = saltoPara; acao = Nada; entrada = 0; }
            t.pos = ((loopPos - esperaInicio - t.atraso) % laco.len + laco.len) % laco.len;   // o que chega agora foi tocado "atraso" antes
            t.grava->janIni = laco.ini; t.grava->janVao = laco.vao;
            t.querReserva = true;
        }
        t.escrevendo = t.grava.get();
        t.estado = Gravando;
    }

    void gravaAmostra (Track& t, float l, float r) noexcept
    {
        Audio& a = *t.escrevendo;
        const bool valendo = t.estado.load (std::memory_order_relaxed) == Gravando;

        if (t.primeira)   // a primeira gravação é corrida: o loop ainda não tem tamanho
        {
            if (t.escritas >= a.capacity()) { t.encheu = true; return; }
            a.escreve (t.escritas++, l, r);
            if (t.somEm < 0 && juce::jmax (std::abs (l), std::abs (r)) > 0.015f)
            {
                t.somEm = t.escritas - 1;
                if (! t.exata)      // o tempo mais perto da primeira nota é o 1 do primeiro compasso (o clique não sai do lugar)
                {
                    const int tempo = juce::jmax (1, stepStart[4]);
                    metroPos -= (metroPos + tempo / 2) / tempo * tempo;
                    metroCompasso = 0;
                }
            }
            return;
        }

        float g = 1.0f;
        if (t.desde < fadeIn) g = (float) t.desde++ / (float) fadeIn;
        if (! valendo && t.cauda <= fadeOut) g *= (float) t.cauda / (float) fadeOut;

        if (t.anterior != nullptr)
        {
            const float k = (float) t.caudaAnterior / (float) fadeOut;
            escreveNoLoop (*t.anterior, laco, t.pos, l * g * k, r * g * k, true);
            g *= 1.0f - k;
            if (--t.caudaAnterior <= 0) t.anterior = nullptr;
        }

        escreveNoLoop (a, laco, t.pos, l * g, r * g, t.escritas >= laco.len);
        ++t.escritas;
        if (++t.pos >= laco.len) t.pos = 0;

        if (valendo) { if (t.escritas == laco.len) fechaPassada (t); }
        else if (--t.cauda <= 0) { t.escrevendo = nullptr; t.dirty = true; }
    }

    // gravou uma volta inteira sem parar: o que foi tocado começa a tocar e a gravação segue na próxima camada
    void fechaPassada (Track& t) noexcept
    {
        Audio& a = *t.grava;
        if (a.pico < quieto)      // volta em silêncio: usa a mesma camada
        {
            std::fill (a.peaks.begin(), a.peaks.end(), 0.0f);
            a.pico = 0; t.escritas = 0;
            return;
        }
        if (t.reserva == nullptr || t.camadas.size() >= t.camadas.capacity() || historico.size() >= historico.capacity())
            return;               // sem memória separada: continua somando na mesma camada
        t.reserva->janIni = laco.ini; t.reserva->janVao = laco.vao;
        t.anterior = t.grava.get();
        t.caudaAnterior = fadeOut;
        guardaCamada (t);
        t.grava = std::move (t.reserva);
        t.escrevendo = t.grava.get();
        t.escritas = 0;
        t.querReserva = true;
        t.dirty = true;
    }

    void guardaCamada (Track& t)
    {
        t.camadas.push_back (std::move (t.grava));
        Hist h;
        h.id = t.id;
        historico.push_back (std::move (h));
    }

    // amostras que faltam para o ponto em que o loop fecha com "alvo" amostras desde a nota
    int ateOFim (const Track& t, int nota, int alvo) const noexcept { return alvo + nota - t.escritas - (t.atraso - saidaLat); }

    // alvo: o tamanho pedido (duração em compassos); 0 = o loop fecha agora
    void finaliza (Track& t, int desvio = 0, int alvo = 0)
    {
        t.dirty = true;
        if (t.grava == nullptr) { cancela (t); return; }
        Audio& a = *t.grava;

        if (! t.primeira)
        {
            if (t.escritas == 0 || a.pico < quieto) { cancela (t); return; }   // nada tocado: não cria camada
            guardaCamada (t);
            dispose (std::move (t.reserva));
            t.cauda = t.atraso + fadeOut;      // o som tocado até agora ainda está chegando
            t.estado = ComSom;
            return;
        }

        // Primeira gravação: o loop vai da primeira nota (ou do fim da contagem) até este Rec.
        // Os dois pontos contam pelo momento em que você tocou, sem o atraso da placa.
        if (! t.exata && t.somEm < 0) { cancela (t); return; }
        a.zero = t.exata ? t.atraso : 0;
        const int nota = t.exata ? a.zero : achaInicio (a, t.escritas);
        const int ini = juce::jmax (0, nota - (t.exata ? 0 : (int) (0.012 * fs)) - a.zero);   // um pouco antes da palhetada
        const int folga = nota - a.zero - ini;
        if (alvo > 0) desvio = ateOFim (t, nota, alvo);
        const int cheio = t.escritas + desvio + (t.atraso - saidaLat) - folga - a.zero;
        const int len = cheio - ini;
        if (len < juce::jmax (minLen(), 2 * t.atraso + 2 * fadeOut)) { cancela (t); return; }

        const int precisa = a.zero + juce::jmax (cheio, t.escritas) + 1;
        while (a.capacity() < precisa && a.addChunk()) {}
        if (a.capacity() < precisa) { cancela (t); return; }

        zeraLaco();
        laco.cheio = cheio;
        laco.autoIni = ini; laco.autoLen = len;
        laco.janela (ini, len, {});
        a.janIni = ini; a.janVao = len; a.completa = true;

        const int base = a.zero + ini;
        for (int i = 0; i < fadeIn; ++i)
        {
            const int k = base + i;
            const float g = (float) i / (float) fadeIn;
            a.L[k >> chunkBits][k & chunkMask] *= g;
            a.R[k >> chunkBits][k & chunkMask] *= g;
        }

        // o som que passa do fim soma no começo, com fade: a emenda fica contínua
        const int feito = t.escritas - base;
        for (int i = 0; i < juce::jmin (feito - len, fadeOut); ++i)
        {
            const float g = (float) (fadeOut - i) / (float) fadeOut;
            a.escreve (base + i, a.l (base + len + i) * g, a.r (base + len + i) * g, true);
        }
        guardaCamada (t);
        t.primeira = false;
        t.estado = ComSom;
        t.escritas = feito;                          // o que ainda falta chegar continua sendo escrito
        t.pos = feito % len;
        t.desde = fadeIn;
        t.cauda = len + fadeOut - feito;
        if (t.cauda <= 0) paraDeEscrever (t);

        // o loop começa a tocar já no ponto certo: no momento do Rec, você está no começo
        comecaTocar();
        const int p = folga + saidaLat - desvio;
        loopPos = juce::jlimit (0, len - 1, p);
        if (alvo > 0) esperaInicio = juce::jmax (0, -p);
        posShared = loopPos;
    }

    void cancela (Track& t)
    {
        paraDeEscrever (t);
        dispose (std::move (t.grava));
        dispose (std::move (t.reserva));
        t.primeira = false;
        t.estado = t.camadas.empty() ? Vazia : ComSom;
        t.dirty = true;
    }

    void paraDeEscrever (Track& t) noexcept { t.escrevendo = t.anterior = nullptr; t.cauda = 0; }

    void apaga (Track& t)
    {
        if (t.estado == Gravando || t.estado == Contagem) cancela (t);
        paraDeEscrever (t);
        if (! t.camadas.empty())
        {
            Hist h;
            h.id = t.id; h.apagou = true; h.grupo = grupo; h.laco = laco;
            for (auto& c : t.camadas) h.camadas.push_back (std::move (c));
            t.camadas.clear();
            historico.push_back (std::move (h));
        }
        t.estado = Vazia;
    }

    // sem nenhuma faixa com som (à vista), não há loop: a próxima gravação define outro tamanho
    void confereLaco()
    {
        for (auto& t : tracks)
            if (! t->hidden && ! t->camadas.empty()) return;
        for (auto& t : tracks)
            if (! t->hidden && ! t->primeira && t->estado == Gravando) cancela (*t);
        zeraLaco();
    }

    void zeraLaco() noexcept
    {
        laco = {};
        loopPos = 0; tocando = false; acao = Nada; esperaInicio = 0;
        posShared = 0; tocandoShared = false;
    }

    // guarda no máximo os 2 últimos "Apagar" (as gravações ocupam memória)
    void limitaHistorico()
    {
        int vistos = 0, ultimo = -1;
        for (int i = (int) historico.size() - 1; i >= 0; --i)
        {
            const auto& h = historico[(size_t) i];
            if (! h.apagou || h.grupo == ultimo) continue;
            ultimo = h.grupo;
            if (++vistos <= 2) continue;
            for (int j = 0; j <= i; ++j) for (auto& c : historico[(size_t) j].camadas) dispose (std::move (c));
            historico.erase (historico.begin(), historico.begin() + i + 1);
            return;
        }
    }

    // os trechos que cabem na janela [ini, fim); os que encostam nas pontas mudam a própria janela
    Laco comJanela (Laco lc, int ini, int fim, std::vector<std::pair<int, int>> r) const
    {
        for (auto& x : r) { x.first = juce::jlimit (ini, fim, x.first); x.second = juce::jlimit (ini, fim, x.second); }
        r.erase (std::remove_if (r.begin(), r.end(), [this] (auto& x) { return x.second - x.first < 3 * cruza; }), r.end());
        auto a = arrumaAparos (std::move (r), 3 * cruza);
        if (a.n > 0 && a.ini[0] - ini < 3 * cruza)
        {
            ini = a.fim[0]; --a.n;
            for (int i = 0; i < a.n; ++i) { a.ini[i] = a.ini[i + 1]; a.fim[i] = a.fim[i + 1]; }
        }
        if (a.n > 0 && fim - a.fim[a.n - 1] < 3 * cruza) fim = a.ini[--a.n];
        lc.janela (ini, juce::jmax (0, fim - ini), a);
        return lc;
    }

    bool mudaJanela (int ini, int fim, std::vector<std::pair<int, int>> r)
    {
        const Laco novo = comJanela (laco, ini, fim, std::move (r));
        if (novo.igual (laco)) return true;
        tudoMudou();
        if (novo.len < juce::jmin (laco.cheio, minLen())) return true;   // curto demais: fica como estava
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto& t : tracks) if (t->estado == Gravando) return false;
            for (auto& t : tracks) paraDeEscrever (*t);
            const int k = laco.ponto (loopPos);
            laco = novo;
            loopPos = laco.toca (k);
            if (acao == Saltar) acao = Nada;
            if (laco.ponto (loopPos) != k) entrada = 0;
            posShared = loopPos;
        }
        return true;
    }

    void tudoMudou() { for (auto& t : tracks) t->dirty = true; }

    void dispose (std::unique_ptr<Audio> a) { if (a != nullptr) trash.push_back (std::move (a)); }
    void emptyTrash() { trash.clear(); }   // libera memória fora da trava

    // ---- thread da tela ----

    // muitas camadas numa faixa: junta as duas mais antigas (o Desfazer deixa de separar essas duas)
    void juntaCamadas (Track& t)
    {
        const Audio* a = nullptr; const Audio* b = nullptr;
        Laco lc;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            if ((int) t.camadas.size() <= maxCamadas) return;
            a = t.camadas[0].get(); b = t.camadas[1].get(); lc = laco;
        }
        auto s = std::make_unique<Audio> (lc.cheio);
        if (a->janIni == b->janIni && a->janVao == b->janVao) { s->janIni = a->janIni; s->janVao = a->janVao; }
        s->completa = a->completa || b->completa;
        for (int p = 0; p < lc.cheio; ++p) s->escreve (p, a->l (a->zero + p) + b->l (b->zero + p), a->r (a->zero + p) + b->r (b->zero + p));
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            dispose (std::move (t.camadas[0]));
            dispose (std::move (t.camadas[1]));
            t.camadas[1] = std::move (s);
            t.camadas.erase (t.camadas.begin());
            for (auto it = historico.begin(); it != historico.end(); ++it)
                if (it->id == t.id && ! it->apagou) { historico.erase (it); break; }
        }
        emptyTrash();
    }

    // a mesma camada num loop de outro tamanho: repete até preencher
    std::unique_ptr<Audio> repetida (const Audio& c, const Laco& de, const Laco& para) const;

    // em ordem, juntando as que se encostam (ou que ficam a menos de "cola" amostras)
    static Aparos arrumaAparos (std::vector<std::pair<int, int>> r, int cola = 0)
    {
        std::sort (r.begin(), r.end());
        Aparos a;
        for (auto [i0, i1] : r)
        {
            if (i1 <= i0) continue;
            if (a.n > 0 && i0 <= a.fim[a.n - 1] + cola) a.fim[a.n - 1] = juce::jmax (a.fim[a.n - 1], i1);
            else if (a.n < maxAparos) { a.ini[a.n] = i0; a.fim[a.n++] = i1; }
        }
        return a;
    }

    // Primeira nota da gravação.
    // Usa os picos (1 a cada 1024 amostras) pra achar rápido e depois acerta na amostra.
    int achaInicio (const Audio& a, int to) const
    {
        const int pb0 = 0, pb1 = juce::jmin ((int) a.peaks.size() - 1, (to - 1) >> peakBits);
        float top = 0;
        for (int k = pb0; k <= pb1; ++k) top = juce::jmax (top, a.peaks[(size_t) k]);
        if (top < 0.01f) return 0;                                 // só chiado: deixa como está

        const float thr = juce::jmax (0.004f, top * 0.06f);        // ~24 dB abaixo do mais alto
        int first = pb0;
        while (first < pb1 && a.peaks[(size_t) first] <= thr) ++first;
        int s = first << peakBits;
        const int fim = juce::jmin (to, (first + 1) << peakBits);
        while (s < fim - 1 && std::abs (a.l (s)) <= thr && std::abs (a.r (s)) <= thr) ++s;
        return s;
    }

    // ---- loops salvos até a 0.2.10: cada faixa tinha o seu tamanho, corte e sincronia ----
    struct Antiga;

    void lerAntiga (Antiga& v, const juce::var& f) const;

    // o loop novo tem o tamanho da faixa mais longa (ou o menor múltiplo em que todas fecham, nas sincronizadas)
    static int tamanhoAntigo (const std::vector<Antiga>& vs);

    // ---- arquivos ----
    struct Gravador;
    std::shared_ptr<Gravador> preparaGravador (const juce::File& folder, const char* sufixo, const juce::var& faixas, const juce::var& extra, const juce::var& ficha);
    bool gravaPedaco (Gravador&);
    static bool fechaGravador (Gravador&);
    std::shared_ptr<Gravador> guardando;

    struct Parte { juce::File arquivo; std::vector<const Track*> faixas; };
    bool exportaPartes (const std::vector<Parte>& partes) const;

    std::unique_ptr<Audio> readWav (const juce::File& file, juce::AudioFormatManager& fm, int& total);

    static double barra (float pico) { return pico < quieto ? 0.0 : std::round (juce::jmin (1.0f, pico) * 1000.0f) / 1000.0; }

    // o trecho pedido pelo zoom em 1200 barras, olhando amostra por amostra quando está bem perto
    juce::var detalheDe (const Track& t, const std::vector<const Audio*>& cs, int cheio) const;

    void recomputeTiming()
    {
        const double stepLen = fs * 60.0 / bpm / 4.0;
        barLen = juce::jmax (16, (int) std::round (stepLen * 16));
        for (int k = 0; k <= 16; ++k) stepStart[k] = (int) std::round (k * barLen / 16.0);
        if (drumPos >= barLen) drumPos = 0;
        achaPasso();
    }
    void achaPasso() noexcept { nextStep = 0; while (nextStep < 16 && stepStart[nextStep] < drumPos) ++nextStep; }

    void triggerStep (int s) noexcept
    {
        const int m = mode.load (std::memory_order_relaxed);

        if (m == 1)
        {
            if (s % 4 == 0) drums.click (s == 0);
            return;
        }

        if (m != 2) return;

        if (s == 0 && crashNow) drums.hitCrash();

        if (fillThisBar)
        {
            // virada: bumbo no 1, caixa subindo na segunda metade
            if (s == 0 || s == 6) drums.hitKick (1.0f);
            if (s < 8 && s % 2 == 0) drums.hitHat (0.8f);
            if (s >= 8) drums.hitSnare (0.55f + 0.06f * (float) (s - 8));
            return;
        }

        const int bit = 1 << s;
        if (pattern[0].load (std::memory_order_relaxed) & bit) drums.hitKick (1.0f);
        if (pattern[1].load (std::memory_order_relaxed) & bit) drums.hitSnare (1.0f);
        if (pattern[2].load (std::memory_order_relaxed) & bit) drums.hitHat (s % 4 == 0 ? 1.0f : 0.7f);
    }

    mutable juce::SpinLock lock;
    std::vector<std::unique_ptr<Track>> tracks;
    std::vector<std::unique_ptr<Audio>> trash;
    std::vector<Hist> historico;
    int grupo = 0;

    double fs = 48000;
    float bpm = 92;
    float volBateria = -1.0f, volClique = 0.8f;                // deslizam até o volume pedido
    int latency = 0, saidaLat = 0, micLatency = 0, blocoN = 0, fadeIn = 144, fadeOut = 720, cruza = 240;

    // o loop (com a trava)
    Laco laco;
    int loopPos = 0, saltoPara = 0, saindo = 0, saidaTotal = 1, entrada = 1 << 30, acao = Nada;
    bool tocando = false;
    std::atomic<int> posShared { 0 };
    std::atomic<bool> tocandoShared { false };

    double blocoMs = 0;                      // quando chegou o último bloco

    std::atomic<bool> metronomo { false };
    int metroPos = 0, metroCompasso = 0;
    std::atomic<int> metroShared { 0 }, compassoShared { 0 };
    int barLen = 1, stepStart[17] {};
    int drumPos = 0, nextStep = 0, desdeUm = 1 << 29;           // desdeUm: amostras desde o último 1 da bateria
    int esperaInicio = 0;                                      // o loop fechou antes do fim: quanto falta para a primeira volta
    std::atomic<int> compassos { 0 };
    bool fillThisBar = false, crashNow = false;

    std::atomic<int> mode { 2 }, drumPosShared { 0 }, instAtual { 0 };
    std::atomic<float> drumVolume { 0.43f }, clickVolume { 0.8f };
    std::atomic<uint16_t> pattern[3];
    std::atomic<bool> countIn { false }, fillRequest { false }, drumsOn { false };

    DrumSynth drums;
};
