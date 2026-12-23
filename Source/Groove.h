#pragma once

#include <JuceHeader.h>
#include "Efeitos.h"

// Bateria e loop station.
// A bateria tem o próprio liga/desliga e não depende do loop.
// O loop é um só: a primeira gravação define o tamanho, e todas as faixas usam o mesmo tamanho e a mesma posição.
// Cada Rec soma uma camada na faixa, no ponto do loop em que foi tocada. O silêncio faz parte do tempo.

// ---------- sons da bateria (sintetizados, sem arquivos) ----------
class DrumSynth
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; dt = (float) (1.0 / fs);
        hatHp.highPass (fs, 7000); crashHp.highPass (fs, 4500); snareHp.highPass (fs, 1200);
        for (auto* v : { &kick, &snare, &hat, &crash, &clk }) v->t = 10.0f;
    }

    void hitKick (float vel)          { kick = { 0.0f, vel }; kickPhase = 0; }
    void hitSnare (float vel)         { snare = { 0.0f, vel }; }
    void hitHat (float vel)           { hat = { 0.0f, vel }; }
    void hitCrash()                   { crash = { 0.0f, 1.0f }; }
    void click (bool accent)          { clk = { 0.0f, 1.0f }; clickFreq = accent ? 1760.0f : 1320.0f; }

    float renderDrums() noexcept
    {
        float out = 0;

        if (kick.t < 0.7f)
        {
            const float f = 48.0f + 120.0f * std::exp (-kick.t / 0.03f);
            kickPhase += f * dt;
            out += std::sin (2 * efx::pi * kickPhase) * std::exp (-kick.t / 0.25f) * 0.9f * kick.vel;
            kick.t += dt;
        }

        if (snare.t < 0.5f)
        {
            out += (snareHp.process (noise()) * std::exp (-snare.t / 0.11f) * 0.55f
                    + std::sin (2 * efx::pi * 190.0f * snare.t) * std::exp (-snare.t / 0.04f) * 0.35f) * snare.vel;
            snare.t += dt;
        }

        if (hat.t < 0.2f)
        {
            out += hatHp.process (noise()) * std::exp (-hat.t / 0.03f) * 0.32f * hat.vel;
            hat.t += dt;
        }

        if (crash.t < 2.5f)
        {
            out += crashHp.process (noise()) * std::exp (-crash.t / 0.9f) * 0.22f;
            crash.t += dt;
        }

        return out;
    }

    float renderClick() noexcept
    {
        if (clk.t >= 0.08f) return 0.0f;
        const float y = std::sin (2 * efx::pi * clickFreq * clk.t) * std::exp (-clk.t / 0.015f) * 0.5f;
        clk.t += dt;
        return y;
    }

private:
    struct Voice { float t = 10.0f, vel = 1.0f; };

    float noise() noexcept
    {
        seed = seed * 1664525u + 1013904223u;
        return (float) (int32_t) seed * (1.0f / 2147483648.0f);
    }

    double fs = 48000;
    float dt = 1.0f / 48000, kickPhase = 0, clickFreq = 1320;
    uint32_t seed = 12345;
    Voice kick, snare, hat, crash, clk;
    efx::Biquad hatHp, crashHp, snareHp;
};

// ---------- bateria + loop station ----------
class Groove
{
public:
    static constexpr int chunkBits = 19, chunkLen = 1 << chunkBits, chunkMask = chunkLen - 1;   // pedaços de ~11 s
    static constexpr int maxChunks = 600;                                                        // até ~109 min
    static constexpr int peakBits = 10;                                                          // 1 pico a cada 1024 amostras
    static constexpr int numBins = 140;
    static constexpr int maxCamadas = 40, maxAparos = 8;
    static constexpr float quieto = 0.008f;                                                      // abaixo disso é só chiado: não grava nem aparece na onda

    enum Estado { Vazia = 0, Contagem, Gravando, ComSom };

    // trechos aparados (fora do loop), em amostras do loop inteiro, em ordem e sem sobrepor
    struct Aparos { int n = 0, ini[maxAparos] {}, fim[maxAparos] {}; };

    // O loop é um só para todas as faixas. "cheio" é a primeira gravação inteira.
    // Toca a janela [ini, ini + vao) sem os trechos aparados: "len" amostras, emendadas.
    struct Laco
    {
        int cheio = 0, ini = 0, vao = 0, len = 0, autoIni = 0, autoLen = 0;
        Aparos ap;

        void janela (int novoIni, int novoVao, const Aparos& a) noexcept
        {
            ini = novoIni; vao = len = novoVao; ap = a;
            for (int i = 0; i < ap.n; ++i) len -= ap.fim[i] - ap.ini[i];
        }

        int ponto (int p) const noexcept      // ponto p do que toca -> amostra do loop inteiro
        {
            int k = ini + p;
            for (int i = 0; i < ap.n && k >= ap.ini[i]; ++i) k += ap.fim[i] - ap.ini[i];
            return k;
        }

        int toca (int k) const noexcept       // o contrário; dentro de um trecho aparado, vale a emenda
        {
            int p = k - ini;
            for (int i = 0; i < ap.n && k > ap.ini[i]; ++i) p -= std::min (k, ap.fim[i]) - ap.ini[i];
            return juce::jlimit (0, juce::jmax (0, len - 1), p);
        }

        bool igual (const Laco& o) const noexcept
        {
            if (cheio != o.cheio || ini != o.ini || vao != o.vao || ap.n != o.ap.n) return false;
            for (int i = 0; i < ap.n; ++i) if (ap.ini[i] != o.ap.ini[i] || ap.fim[i] != o.ap.fim[i]) return false;
            return true;
        }
    };

    // Uma camada de som. A primeira gravação cresce em pedaços; as outras já nascem do tamanho do loop.
    struct Audio
    {
        float* L[maxChunks] {};
        float* R[maxChunks] {};
        std::vector<std::unique_ptr<float[]>> own;
        std::atomic<int> chunks { 0 };
        std::vector<float> peaks;
        int zero = 0;                    // amostra em que o loop inteiro começa (a primeira gravação compensa o atraso aqui)
        int janIni = 0, janVao = -1;     // janela do loop em que a volta (fim -> começo) já é contínua nesta camada
        bool completa = false;           // tem som de verdade fora da janela (a primeira gravação)
        float pico = 0;

        explicit Audio (int amostras = 0)
        {
            peaks.assign (amostras > 0 ? (size_t) (amostras >> peakBits) + 2 : (size_t) maxChunks << (chunkBits - peakBits), 0.0f);
            while (amostras > 0 && capacity() < amostras && addChunk()) {}
        }

        bool addChunk()
        {
            const int c = chunks.load();
            if (c >= maxChunks) return false;
            auto l = std::make_unique<float[]> ((size_t) chunkLen);
            auto r = std::make_unique<float[]> ((size_t) chunkLen);
            L[c] = l.get(); R[c] = r.get();
            own.push_back (std::move (l)); own.push_back (std::move (r));
            chunks.store (c + 1, std::memory_order_release);
            return true;
        }

        int capacity() const noexcept { return chunks.load (std::memory_order_acquire) << chunkBits; }

        void escreve (int i, float l, float r, bool soma = false) noexcept
        {
            float& a = L[i >> chunkBits][i & chunkMask];
            float& b = R[i >> chunkBits][i & chunkMask];
            a = soma ? a + l : l;
            b = soma ? b + r : r;
            const float m = juce::jmax (std::abs (a), std::abs (b));
            if (const auto p = (size_t) (i >> peakBits); p < peaks.size()) peaks[p] = juce::jmax (peaks[p], m);
            pico = juce::jmax (pico, m);
        }

        float l (int i) const noexcept { return L[i >> chunkBits][i & chunkMask]; }
        float r (int i) const noexcept { return R[i >> chunkBits][i & chunkMask]; }
    };

    struct Track
    {
        Track() { camadas.reserve ((size_t) maxCamadas + 8); }

        int id = 0;
        std::atomic<int> estado { Vazia };
        std::atomic<bool> muted { false }, hidden { false }, dirty { true };
        std::atomic<float> volume { 1.0f };
        std::atomic<int> instrumento { 0 };      // 0 guitarra, 1 baixo, 2 violão, 3 voz
        std::atomic<bool> detalhe { false };     // a tela pediu a onda de perto (zoom do corte)
        double detDe = 0, detAte = 1;            // o trecho pedido (fração do loop inteiro)

        // com a trava
        std::vector<std::unique_ptr<Audio>> camadas;   // o que toca: todas somadas
        std::unique_ptr<Audio> grava, reserva;         // a camada em gravação e a próxima, já separada
        Audio* escrevendo = nullptr;
        Audio* anterior = nullptr;                     // camada que fechou agora: termina com um fade enquanto a próxima começa
        Laco guardado;                                 // o loop de quando a faixa foi removida (para restaurar)
        bool primeira = false, exata = false;          // primeira gravação (define o loop); exata = começou pela contagem
        int atraso = 0, pos = 0, escritas = 0, desde = 0, cauda = 0, caudaAnterior = 0, contagem = 0, somEm = -1;
        float ganho = 0.0f;

        std::atomic<int> escritasShared { 0 }, somShared { -1 };
        std::atomic<bool> encheu { false }, querReserva { false };
    };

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
        drums.prepare (fs);
        fadeIn = juce::jmax (1, (int) (0.003 * fs));
        fadeOut = juce::jmax (1, (int) (0.015 * fs));
        cruza = juce::jmax (1, (int) (0.005 * fs));
        recomputeTiming();
    }

    // L/R chegam com a guitarra ao vivo (já com pedais); saem com o loop + bateria somados.
    // micL/micR: o microfone já tratado (voz ou violão); vai pra faixa quando ela é de violão ou voz.
    void process (float* L, float* R, const float* micL, const float* micR, int n) noexcept
    {
        // a tela segura a trava por microssegundos: espera um pouco em vez de perder o bloco
        bool travou = false;
        for (int k = 0; k < 4000 && ! (travou = lock.tryEnter()); ++k) {}
        if (! travou) return;
        blocoMs = juce::Time::getMillisecondCounterHiRes();
        blocoN = n;

        const float dv = drumVolume.load();
        const bool drumsRunning = drumsOn.load (std::memory_order_relaxed);
        const int beatLen = stepStart[4];

        for (int i = 0; i < n; ++i)
        {
            const float liveL = L[i], liveR = R[i];
            float addL = 0, addR = 0;

            // bateria
            if (drumsRunning)
            {
                if (drumPos == 0)
                {
                    nextStep = 0;
                    crashNow = fillThisBar;
                    fillThisBar = fillRequest.exchange (false);
                }

                if (nextStep < 16 && drumPos == stepStart[nextStep])
                    triggerStep (nextStep++);

                if (++drumPos >= barLen) drumPos = 0;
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
                if (tocando)      { metroPos = loopPos % barLen; metroCompasso = loopPos / barLen; }
                else if (comecou) { metroPos = 0; metroCompasso = 0; }
                if (! contando && metronomo.load (std::memory_order_relaxed))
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
            if (tocando && laco.len > 0)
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

            const float d = drums.renderDrums() * dv + drums.renderClick() * 0.8f;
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
    void setMode (int m)                  { mode.store (juce::jlimit (0, 2, m)); }
    void setDrumVolume (float v0to100)    { const float g = v0to100 / 100.0f; drumVolume.store (g * g * 1.2f); }
    void setPattern (int lane, int mask)  { if (lane >= 0 && lane < 3) pattern[lane].store ((uint16_t) mask); }
    void setCountIn (bool on)             { countIn.store (on); }
    void setMetronomo (bool on)           { metronomo.store (on); }
    void setMicLatency (int samples)      { micLatency = juce::jmax (0, samples); }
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

    juce::var describe() const
    {
        auto* o = new juce::DynamicObject();
        const int bl = juce::jmax (1, barLen);
        const bool anda = tocandoShared;
        bool desfaz = false;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto& h : historico) for (auto& t : tracks) if (t->id == h.id && ! t->hidden) desfaz = true;
        }
        o->setProperty ("bateria", drumsOn.load());
        o->setProperty ("virada", fillRequest.load() || (drumsOn && fillThisBar));
        o->setProperty ("passo", drumsOn ? drumPosShared.load() * 16 / bl : -1);
        o->setProperty ("bpm", bpm);
        o->setProperty ("tocando", anythingPlaying());
        o->setProperty ("podeDesfazer", desfaz);
        o->setProperty ("instrumento", instAtual.load());

        // o loop: um tamanho e uma posição para todas as faixas
        o->setProperty ("andando", anda);
        o->setProperty ("dur", laco.len / fs);
        o->setProperty ("pos", laco.len > 0 ? (double) posShared.load() / laco.len : 0.0);
        o->setProperty ("seg", posShared.load() / fs);
        {
            // marcação: compasso (desde o 1 da gravação ou da volta) e tempo de 1 a 4
            const int mp = metroShared.load();
            int batida = 0;
            for (int b = 1; b < 4; ++b) if (mp >= stepStart[b * 4]) batida = b;
            o->setProperty ("compasso", compassoShared.load() + 1);
            o->setProperty ("batida", batida + 1);
        }

        juce::Array<juce::var> list;
        for (auto& t : tracks)
        {
            auto* f = new juce::DynamicObject();
            const int st = t->estado.load(), som = t->somShared.load(), w = t->escritasShared.load();
            const bool espera = st == Gravando && t->primeira && ! t->exata && som < 0;   // Rec apertado, nenhuma nota ainda
            f->setProperty ("id", t->id);
            f->setProperty ("estado", st == Vazia ? "vazia" : st == Contagem ? "contagem" : espera ? "aguardando" : st == Gravando ? "gravando" : anda ? "tocando" : "parada");
            f->setProperty ("instrumento", t->instrumento.load());
            f->setProperty ("gravado", st != Gravando || espera ? 0.0 : (t->primeira && ! t->exata ? w - som : w) / fs);
            f->setProperty ("contagem", st == Contagem ? t->contagem / juce::jmax (1, stepStart[4]) + 1 : 0);
            list.add (juce::var (f));
        }
        o->setProperty ("faixas", list);
        return juce::var (o);
    }

    // desenho das ondas que mudaram. Tudo na mesma régua: o loop.
    juce::var takePeaks()
    {
        juce::Array<juce::var> list;

        // o maior pico de [start, start + span) em nb barras, juntando as camadas
        auto bins = [] (const std::vector<const Audio*>& cs, int start, int span, int nb = numBins)
        {
            juce::Array<juce::var> pk;
            pk.ensureStorageAllocated (nb);
            for (int b = 0; b < nb; ++b)
            {
                float m = 0;
                for (auto* a : cs)
                {
                    const int s = (a->zero + start + (int) ((int64_t) span * b / nb)) >> peakBits;
                    const int e = juce::jmax (s + 1, (a->zero + start + (int) ((int64_t) span * (b + 1) / nb)) >> peakBits);
                    for (int k = s; k < e && k < (int) a->peaks.size(); ++k) m = juce::jmax (m, a->peaks[(size_t) k]);
                }
                pk.add (barra (m));
            }
            return pk;
        };

        // o que toca, do começo ao fim do loop (sem os trechos aparados)
        auto tocado = [] (const std::vector<const Audio*>& cs, const Laco& lc)
        {
            juce::Array<juce::var> pk;
            pk.ensureStorageAllocated (numBins);
            for (int b = 0; b < numBins; ++b)
            {
                const int p0 = (int) ((int64_t) lc.len * b / numBins), p1 = juce::jmax (p0 + 1, (int) ((int64_t) lc.len * (b + 1) / numBins));
                float m = 0;
                for (int p = p0; p < p1; p += 1 << peakBits)
                    for (auto* a : cs)
                        if (const auto k = (size_t) ((a->zero + lc.ponto (p)) >> peakBits); k < a->peaks.size()) m = juce::jmax (m, a->peaks[k]);
                pk.add (barra (m));
            }
            return pk;
        };

        for (auto& t : tracks)
        {
            if (! t->dirty.exchange (false)) continue;

            std::vector<const Audio*> cs;
            cs.reserve ((size_t) maxCamadas + 8);
            const Audio* g = nullptr;
            Laco lc; bool primeira = false; int escritas = 0, som = -1;
            {
                const juce::SpinLock::ScopedLockType sl (lock);
                for (auto& c : t->camadas) cs.push_back (c.get());
                if (t->estado == Gravando) g = t->grava.get();
                lc = laco; primeira = t->primeira; escritas = t->escritas; som = t->exata ? 0 : t->somEm;
            }

            auto* f = new juce::DynamicObject();
            f->setProperty ("id", t->id);

            if (g != nullptr && primeira)
            {
                // primeira gravação: régua de 8 s que dobra quando passa do fim
                if (som >= 0)
                {
                    const int feito = escritas - som;
                    int regua = (int) (8.0 * fs);
                    while (regua < feito) regua *= 2;
                    Audio const* so = g;
                    f->setProperty ("picosRec", bins ({ so }, som - g->zero, regua));
                }
            }
            else if (lc.len > 0)
            {
                f->setProperty ("picos", tocado (cs, lc));
                if (g != nullptr) f->setProperty ("picosRec", tocado ({ g }, lc));

                if (! cs.empty())
                {
                    f->setProperty ("inteiro", bins (cs, 0, lc.cheio));
                    if (t->detalhe.exchange (false)) f->setProperty ("detalhe", detalheDe (*t, cs, lc.cheio));
                    f->setProperty ("ini", (double) lc.ini / lc.cheio);
                    f->setProperty ("fim", (double) (lc.ini + lc.vao) / lc.cheio);
                    juce::Array<juce::var> regioes;
                    for (int i = 0; i < lc.ap.n; ++i)
                        regioes.add (juce::Array<juce::var> { (double) lc.ap.ini[i] / lc.cheio, (double) lc.ap.fim[i] / lc.cheio });
                    f->setProperty ("aparos", regioes);
                    f->setProperty ("total", lc.cheio / fs);
                }
            }
            list.add (juce::var (f));
        }
        return list;
    }

    // ===== salvar e abrir loops =====
    // pasta do loop: faixa-N.wav (as camadas somadas) + projeto.json. Todas as faixas têm o tamanho do loop inteiro.
    bool saveProject (const juce::File& folder, const juce::var& faixas, const juce::var& extra)
    {
        const auto tmp = folder.getSiblingFile (folder.getFileName() + ".salvando");
        tmp.deleteRecursively();
        if (! tmp.createDirectory()) return false;
        const juce::ScopeGuard semSobra { [&tmp] { if (tmp.exists()) tmp.deleteRecursively(); } };

        juce::Array<juce::var> list;
        juce::WavAudioFormat wav;

        for (int i = 0; i < faixas.size(); ++i)
        {
            const auto& f = faixas[i];
            auto* o = new juce::DynamicObject();
            o->setProperty ("nome", f["nome"]);
            o->setProperty ("vol", f["vol"]);
            o->setProperty ("mudo", f["mudo"]);
            if (auto* t = find ((int) f["id"]))
            {
                o->setProperty ("instrumento", t->instrumento.load());
                std::vector<const Audio*> cs;
                cs.reserve ((size_t) maxCamadas + 8);
                { const juce::SpinLock::ScopedLockType sl (lock); for (auto& c : t->camadas) cs.push_back (c.get()); }
                if (! cs.empty() && laco.cheio > 0)
                {
                    const auto name = "faixa-" + juce::String (i + 1) + ".wav";
                    if (! writeWav (cs, tmp.getChildFile (name), wav)) return false;
                    o->setProperty ("arquivo", name);
                    o->setProperty ("ini", laco.ini / fs);
                    o->setProperty ("fim", (laco.ini + laco.vao) / fs);
                    bool volta = true;
                    for (auto* c : cs) if (c->janIni != laco.ini || c->janVao != laco.vao) volta = false;
                    o->setProperty ("volta", volta);
                }
            }
            list.add (juce::var (o));
        }

        auto* lp = new juce::DynamicObject();
        lp->setProperty ("cheio", laco.cheio);   lp->setProperty ("ini", laco.ini);         lp->setProperty ("len", laco.vao);
        lp->setProperty ("autoIni", laco.autoIni); lp->setProperty ("autoLen", laco.autoLen); lp->setProperty ("taxa", fs);
        juce::Array<juce::var> ap;
        for (int k = 0; k < laco.ap.n; ++k) ap.add (juce::Array<juce::var> { laco.ap.ini[k], laco.ap.fim[k] });
        lp->setProperty ("aparos", ap);

        auto* root = new juce::DynamicObject();
        root->setProperty ("versao", 3);
        root->setProperty ("loop", juce::var (lp));
        root->setProperty ("faixas", list);
        root->setProperty ("extra", extra);
        if (! tmp.getChildFile ("projeto.json").replaceWithText (juce::JSON::toString (juce::var (root))))
            return false;

        // o loop antigo só é apagado depois que o novo estiver no lugar; se algo falhar, ele volta como estava
        const auto antigo = folder.getSiblingFile (folder.getFileName() + ".antigo").getNonexistentSibling();
        const bool tinha = folder.exists();
        if (tinha && ! folder.moveFileTo (antigo)) return false;
        if (! tmp.moveFileTo (folder))
        {
            if (tinha) antigo.moveFileTo (folder);
            return false;
        }
        if (tinha) antigo.deleteRecursively();
        return true;
    }

    // abre o loop salvo no lugar das faixas atuais; devolve a lista pra tela (so >= 0: lê o som só dessa faixa)
    juce::var loadProject (const juce::File& folder, int firstId, int so = -1)
    {
        auto json = juce::JSON::parse (folder.getChildFile ("projeto.json"));
        if (! json.isObject()) return {};

        juce::AudioFormatManager fm;
        fm.registerBasicFormats();

        std::vector<std::unique_ptr<Track>> fresh;
        juce::Array<juce::var> out;
        const auto& faixas = json["faixas"];
        const bool novo = json["loop"].isObject();
        std::vector<Antiga> antigas ((size_t) juce::jmax (0, faixas.size()));
        Laco lc;

        for (int i = 0; i < faixas.size(); ++i)
            if (faixas[i]["arquivo"].toString().isNotEmpty() && (so < 0 || so == i || ! novo))
            {
                auto& v = antigas[(size_t) i];
                v.a = readWav (folder.getChildFile (faixas[i]["arquivo"].toString()), fm, v.total);
                if (v.a != nullptr && ! novo) lerAntiga (v, faixas[i]);
            }

        if (novo)
        {
            const auto& lp = json["loop"];
            const double k = (double) lp["taxa"] > 0 ? fs / (double) lp["taxa"] : 1.0;
            auto conv = [&lp, k] (const char* n) { return (int) std::round ((double) lp[n] * k); };
            lc.cheio = juce::jlimit (0, (maxChunks - 1) << chunkBits, conv ("cheio"));
            const int ini = juce::jlimit (0, juce::jmax (0, lc.cheio - 1), conv ("ini"));
            std::vector<std::pair<int, int>> r;
            if (auto* ap = lp["aparos"].getArray())
                for (auto& x : *ap)
                    if (x.isArray() && x.size() >= 2) r.push_back ({ (int) std::round ((double) x[0] * k), (int) std::round ((double) x[1] * k) });
            lc = comJanela (lc, ini, ini + juce::jlimit (0, lc.cheio - ini, conv ("len")), std::move (r));
            lc.autoIni = juce::jlimit (0, juce::jmax (0, lc.cheio - 1), conv ("autoIni"));
            lc.autoLen = juce::jlimit (0, lc.cheio - lc.autoIni, conv ("autoLen"));
        }
        else
        {
            lc.cheio = tamanhoAntigo (antigas);
            lc.autoLen = lc.cheio;
            lc.janela (0, lc.cheio, {});
        }

        for (int i = 0; i < faixas.size(); ++i)
        {
            const auto& f = faixas[i];
            auto t = std::make_unique<Track>();
            t->id = firstId + i;
            t->muted = (bool) f["mudo"];
            t->instrumento = juce::jlimit (0, 3, (int) f["instrumento"]);
            const float v = f["vol"].isVoid() ? 80.0f : (float) (double) f["vol"];
            t->volume = (v / 80.0f) * (v / 80.0f);

            const auto& w = antigas[(size_t) i];
            if (w.a != nullptr && lc.len > 0)
            {
                auto c = std::make_unique<Audio> (lc.cheio);
                // até a 0.2.11 o arquivo não dizia se a volta era contínua: só é certo que é sem corte
                if (! novo || (f["volta"].isVoid() ? lc.ini == lc.autoIni && lc.vao == lc.autoLen : (bool) f["volta"])) { c->janIni = lc.ini; c->janVao = lc.vao; }
                c->completa = true;

                // na 0.2.11, aparar silenciava o trecho só nesta faixa: o loop abre com o mesmo som
                std::vector<std::pair<int, int>> mudos;
                if (auto* ap = novo ? f["aparos"].getArray() : nullptr)
                    for (auto& x : *ap)
                        if (x.isArray() && x.size() >= 2) mudos.push_back ({ (int) std::round ((double) x[0] * fs), (int) std::round ((double) x[1] * fs) });

                for (int p = 0; p < lc.cheio; ++p)
                {
                    float l = 0, r = 0;
                    if (novo) { if (p < w.total) { l = w.a->l (p); r = w.a->r (p); } }
                    else w.amostra (p, fadeIn, fadeOut, l, r);
                    for (auto& [m0, m1] : mudos)
                    {
                        const float g = p >= m0 && p < m1 ? 0.0f : juce::jmin (1.0f, (float) (p < m0 ? m0 - p : p - m1 + 1) / (float) fadeIn);
                        l *= g; r *= g;
                    }
                    c->escreve (p, l, r);
                }
                t->camadas.push_back (std::move (c));
                t->estado = ComSom;
            }

            auto* o = new juce::DynamicObject();
            o->setProperty ("id", t->id);
            o->setProperty ("nome", f["nome"]);
            o->setProperty ("vol", v);
            o->setProperty ("mudo", f["mudo"]);
            o->setProperty ("instrumento", t->instrumento.load());
            out.add (juce::var (o));
            fresh.push_back (std::move (t));
        }
        fresh.reserve (64);

        std::vector<Hist> velho;
        velho.reserve (4096);
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            fresh.swap (tracks);
            velho.swap (historico);
            zeraLaco();
            laco = lc;
            confereLaco();
        }

        auto* res = new juce::DynamicObject();
        res->setProperty ("faixas", out);
        res->setProperty ("extra", json["extra"]);
        return juce::var (res);
    }

    // Traz para a faixa vazia a gravação de um loop salvo. Sem loop, ela define o tamanho (com o corte dela);
    // em um loop de outro tamanho, repete até preencher. Devolve os dados da faixa, ou vazio se não deu.
    juce::var carregaFaixa (int id, const juce::File& folder, int indice)
    {
        auto* t = find (id);
        if (t == nullptr || t->estado != Vazia || ocupado()) return {};

        auto de = std::make_unique<Groove>();
        de->prepare (fs, 0, 0);
        const auto aberto = de->loadProject (folder, 1, indice);
        if (! aberto.isObject() || ! juce::isPositiveAndBelow (indice, (int) de->tracks.size())) return {};
        auto& origem = *de->tracks[(size_t) indice];
        if (origem.camadas.empty()) return {};

        const bool mesmo = laco.cheio <= 0 || laco.cheio == de->laco.cheio;
        auto c = mesmo ? std::move (origem.camadas[0]) : repetida (*origem.camadas[0], de->laco, laco);
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            paraDeEscrever (*t);
            if (laco.cheio <= 0) { zeraLaco(); laco = de->laco; }
            t->instrumento = origem.instrumento.load();
            t->volume = origem.volume.load();
            t->muted = origem.muted.load();
            t->grava = std::move (c);
            guardaCamada (*t);
            t->estado = ComSom;
        }
        tudoMudou();
        return aberto["faixas"][indice];
    }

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
        acao = Nada; entrada = 0; tocando = true;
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
            t.pos = ((loopPos - t.atraso) % laco.len + laco.len) % laco.len;   // o que chega agora foi tocado "atraso" antes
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

    void finaliza (Track& t, int desvio = 0)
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
        loopPos = juce::jlimit (0, len - 1, folga + saidaLat - desvio);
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
        loopPos = 0; tocando = false; acao = Nada;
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
    std::unique_ptr<Audio> repetida (const Audio& c, const Laco& de, const Laco& para) const
    {
        auto n = std::make_unique<Audio> (para.cheio);
        if (de.len > 0 && para.len % de.len == 0) { n->janIni = para.ini; n->janVao = para.vao; }
        if (de.len > 0)
            for (int p = 0; p < para.len; ++p)
            {
                float l, r;
                ler (c, de, onde (de, p % de.len), p % de.len, l, r);
                escreveNoLoop (*n, para, p, l, r, false);
            }
        return n;
    }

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
    struct Antiga
    {
        std::unique_ptr<Audio> a;
        int total = 0, offset = 0, length = 0;
        int n = 0, ini[maxAparos] {}, len[maxAparos] {}, aparado = 0;
        bool sinc = false, mascara = false;
        int jIni = 0, jLen = 0, ancora = 0;

        int toca() const noexcept { return mascara ? jLen : length - aparado; }

        // o que ela tocava no ponto p do loop
        void amostra (int p, int fadeIn, int fadeOut, float& l, float& r) const noexcept
        {
            const int T = toca();
            if (T <= 0) return;
            const int q = sinc ? ((p - ancora) % T + T) % T : p % T;
            float g = q < fadeIn ? (float) q / (float) fadeIn : T - q <= fadeOut ? (float) (T - q) / (float) fadeOut : 1.0f;
            int k = mascara ? jIni + q : offset + q, d = fadeIn;
            if (mascara)
            {
                if (k < offset || k >= offset + length) return;
                for (int i = 0; i < n; ++i)
                {
                    if (k >= ini[i] && k < ini[i] + len[i]) return;
                    d = std::min (d, k < ini[i] ? ini[i] - k : k - ini[i] - len[i]);
                }
            }
            else
                for (int i = 0, pulado = 0; i < n; ++i)
                {
                    d = std::min (d, std::abs (q - (ini[i] - offset - pulado)));
                    if (k < ini[i]) break;
                    k += len[i]; pulado += len[i];
                }
            if (d < fadeIn) g *= (float) d / (float) fadeIn;
            if (k >= 0 && k < total) { l = a->l (k) * g; r = a->r (k) * g; }
        }
    };

    void lerAntiga (Antiga& v, const juce::var& f) const
    {
        auto amostra = [&v, this] (const juce::var& x, int padrao)
        { return x.isVoid() ? padrao : juce::jlimit (0, v.total, (int) std::round ((double) x * fs)); };
        v.offset = 0; v.length = v.total;
        const int i0 = amostra (f["ini"], 0), i1 = amostra (f["fim"], v.total);
        if (i1 - i0 >= juce::jmin (v.total, minLen())) { v.offset = i0; v.length = i1 - i0; }

        // sincronia (0.2.10), guardada em amostras da taxa em que foi salvo
        if ((int) f["sinc"] > 0 && (double) f["taxa"] > 0)
        {
            const double k = fs / (double) f["taxa"];
            auto conv = [&f, k] (const char* n) { return (int) std::round ((double) f[n] * k); };
            v.sinc = true;
            v.mascara = f["mascara"].isVoid() ? (int) f["sinc"] != 2 : (bool) f["mascara"];
            v.jIni = conv ("janIni"); v.jLen = conv ("janLen"); v.ancora = conv ("ancora");
            if (v.mascara && v.jLen <= 0) v.sinc = v.mascara = false;
        }

        std::vector<std::pair<int, int>> r;
        if (auto* ap = f["aparos"].getArray())
            for (auto& x : *ap) if (x.isArray() && x.size() >= 2) r.push_back ({ amostra (x[0], 0), amostra (x[1], 0) });
        if (! f["trechoIni"].isVoid()) r.push_back ({ amostra (f["trechoIni"], 0), amostra (f["trechoFim"], 0) });   // 0.2.8
        for (auto& x : r) { x.first = juce::jmax (x.first, v.offset + 1); x.second = juce::jmin (x.second, v.offset + v.length - 1); }
        const auto a = arrumaAparos (std::move (r));
        for (int i = 0; i < a.n; ++i) { v.ini[i] = a.ini[i]; v.len[i] = a.fim[i] - a.ini[i]; v.aparado += v.len[i]; }
        v.n = a.n;
    }

    // o loop novo tem o tamanho da faixa mais longa (ou o menor múltiplo em que todas fecham, nas sincronizadas)
    static int tamanhoAntigo (const std::vector<Antiga>& vs)
    {
        int maior = 0;
        for (auto& v : vs) if (v.a != nullptr) maior = juce::jmax (maior, v.toca());
        for (int m = 1; m <= 6 && maior > 0; ++m)
        {
            if ((int64_t) maior * m > ((int64_t) (maxChunks - 1) << chunkBits)) break;
            bool fecha = true;
            for (auto& v : vs) if (v.a != nullptr && v.toca() > 0 && (! v.sinc || (maior * m) % v.toca() != 0)) fecha = false;
            if (fecha) return maior * m;
        }
        return maior;
    }

    // ---- arquivos ----
    bool writeWav (const std::vector<const Audio*>& cs, const juce::File& file, juce::WavAudioFormat& wav)
    {
        auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream());
        if (stream == nullptr) return false;

        // 32 bits: as camadas somadas podem passar do nível máximo de um arquivo de 24 bits
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                       .withSampleRate (fs)
                                                       .withNumChannels (2)
                                                       .withBitsPerSample (32));
        if (writer == nullptr) return false;

        juce::AudioBuffer<float> buf (2, 8192);
        for (int done = 0; done < laco.cheio; )
        {
            const int n = juce::jmin (8192, laco.cheio - done);
            buf.clear();
            for (auto* a : cs)
                for (int i = 0; i < n; ++i)
                {
                    buf.addSample (0, i, a->l (a->zero + done + i));
                    buf.addSample (1, i, a->r (a->zero + done + i));
                }
            if (! writer->writeFromAudioSampleBuffer (buf, 0, n)) return false;
            done += n;
        }
        return true;
    }

    std::unique_ptr<Audio> readWav (const juce::File& file, juce::AudioFormatManager& fm, int& total)
    {
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples <= 0) return nullptr;

        const double ratio = reader->sampleRate / fs;
        const int64_t srcLen = reader->lengthInSamples;
        const int len = (int) juce::jmin<int64_t> ((int64_t) maxChunks * chunkLen - 1, (int64_t) std::floor (srcLen / ratio));
        if (len <= 0) return nullptr;

        auto a = std::make_unique<Audio> (len);
        juce::AudioBuffer<float> in (2, 8192);
        juce::LagrangeInterpolator li[2];
        int outPos = 0;

        for (int64_t pos = 0; pos < srcLen && outPos < len; )
        {
            const int n = (int) juce::jmin<int64_t> (8192, srcLen - pos);
            in.clear();
            reader->read (&in, 0, n, pos, true, true);
            if (reader->numChannels == 1) in.copyFrom (1, 0, in, 0, 0, n);

            if (std::abs (ratio - 1.0) < 1.0e-6)
            {
                for (int i = 0; i < n && outPos < len; ++i, ++outPos)
                    a->escreve (outPos, in.getSample (0, i), in.getSample (1, i));
            }
            else
            {
                const int outN = juce::jmin (len - outPos, (int) (n / ratio));
                std::vector<float> l ((size_t) outN), r ((size_t) outN);
                li[0].process (ratio, in.getReadPointer (0), l.data(), outN, n, 0);
                li[1].process (ratio, in.getReadPointer (1), r.data(), outN, n, 0);
                for (int i = 0; i < outN; ++i, ++outPos) a->escreve (outPos, l[(size_t) i], r[(size_t) i]);
            }
            pos += n;
        }

        total = outPos;
        return a;
    }

    static double barra (float pico) { return pico < quieto ? 0.0 : std::round (juce::jmin (1.0f, pico) * 1000.0f) / 1000.0; }

    // o trecho pedido pelo zoom em 1200 barras, olhando amostra por amostra quando está bem perto
    juce::var detalheDe (const Track& t, const std::vector<const Audio*>& cs, int cheio) const
    {
        const int d0 = (int) (t.detDe * cheio), d1 = juce::jmax (d0 + 1, (int) (t.detAte * cheio)), nb = 1200;
        juce::Array<juce::var> det;
        det.ensureStorageAllocated (nb);
        for (int b = 0; b < nb; ++b)
        {
            const int b0 = d0 + (int) ((int64_t) (d1 - d0) * b / nb);
            const int b1 = juce::jmin (cheio, juce::jmax (b0 + 1, d0 + (int) ((int64_t) (d1 - d0) * (b + 1) / nb)));
            float m = 0;
            if (b1 - b0 >= 4096)
            {
                for (auto* a : cs)
                    for (int k = (a->zero + b0) >> peakBits; k < ((a->zero + b1) >> peakBits) && k < (int) a->peaks.size(); ++k) m = juce::jmax (m, a->peaks[(size_t) k]);
            }
            else
                for (int k = b0; k < b1; ++k)
                {
                    float l = 0, r = 0;
                    for (auto* a : cs) { l += a->l (a->zero + k); r += a->r (a->zero + k); }
                    m = juce::jmax (m, std::abs (l), std::abs (r));
                }
            det.add (barra (m));
        }
        auto* d = new juce::DynamicObject();
        d->setProperty ("de", t.detDe);
        d->setProperty ("ate", t.detAte);
        d->setProperty ("picos", det);
        return juce::var (d);
    }

    void recomputeTiming()
    {
        const double stepLen = fs * 60.0 / bpm / 4.0;
        barLen = juce::jmax (16, (int) std::round (stepLen * 16));
        for (int k = 0; k <= 16; ++k) stepStart[k] = (int) std::round (k * barLen / 16.0);
        if (drumPos >= barLen) drumPos = 0;
        nextStep = 16;
        for (int k = 0; k < 16; ++k) if (stepStart[k] >= drumPos) { nextStep = k; break; }
    }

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
    int drumPos = 0, nextStep = 0;
    bool fillThisBar = false, crashNow = false;

    std::atomic<int> mode { 2 }, drumPosShared { 0 }, instAtual { 0 };
    std::atomic<float> drumVolume { 0.43f };
    std::atomic<uint16_t> pattern[3];
    std::atomic<bool> countIn { false }, fillRequest { false }, drumsOn { false };

    DrumSynth drums;
};
