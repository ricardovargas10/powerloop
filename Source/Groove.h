#pragma once

#include <JuceHeader.h>
#include "Efeitos.h"

// Bateria e loop station.
// A bateria tem o próprio liga/desliga e não depende das faixas.
// Sincronizadas (padrão): a primeira faixa gravada é a base e define a volta. As outras ficam presas a ela:
// tamanho de 1, 2, 3… voltas, no mesmo passo (um relógio comum), e o silêncio antes da entrada é respeitado.
// Independentes: cada faixa começa a gravar no Rec e termina no Rec (ou Play); o tamanho é o tempo que você tocou.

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

// ---------- bateria + faixas ----------
class Groove
{
public:
    enum State { Empty = 0, Count, Rec, Play, Stopped };

    static constexpr int chunkBits = 19, chunkLen = 1 << chunkBits, chunkMask = chunkLen - 1;   // pedaços de ~11 s
    static constexpr int maxChunks = 600;                                                        // até ~109 min por faixa
    static constexpr int peakBits = 10;                                                          // 1 pico a cada 1024 amostras
    static constexpr int numBins = 140;

    // Uma gravação. Cresce em pedaços: a tela aloca o próximo pedaço antes de precisar.
    struct Audio
    {
        float* L[maxChunks] {};
        float* R[maxChunks] {};
        std::vector<std::unique_ptr<float[]>> own;
        std::atomic<int> chunks { 0 };
        std::vector<float> peaks;
        int length = 0, offset = 0;        // o pedaço que toca (o corte)
        int total = 0;                     // a gravação inteira, pra dá pra abrir o corte de novo
        int autoIni = 0, autoFim = 0;      // o corte automático (sem o silêncio do começo e do fim)
        static constexpr int maxAparos = 8;
        int aparoIni[maxAparos] {}, aparoLen[maxAparos] {};   // regiões aparadas no meio, em ordem e sem sobrepor (a gravação continua inteira)
        int numAparos = 0, aparado = 0;                         // aparado = soma das regiões

        // sincronia: sinc = presa à volta da base. Nas faixas presas (mascara), a janela [jIni, jIni + jLen) tem n voltas
        // e não muda; corte e aparar só silenciam. ancora = posição do relógio no começo da janela (a base tem 0).
        bool sinc = false, mascara = false, base = false;   // base: a faixa que define a volta
        int jIni = 0, jLen = 0, ancora = 0;

        int toca() const noexcept { return mascara ? jLen : length - aparado; }  // quanto toca de verdade
        int vista() const noexcept { return std::max ({ total, offset + length, mascara ? jIni + jLen : 0 }); }   // o que a tela mostra

        // faixa presa: 1 = toca, 0 = silenciado (fora do corte ou numa região aparada), com rampa curta nas bordas
        float abre (int k, int fade) const noexcept
        {
            const int a0 = offset, a1 = offset + length;
            if (k < a0 || k >= a1) return 0.0f;
            int d = 1 << 30;
            if (a0 > jIni) d = std::min (d, k - a0);
            if (a1 < jIni + jLen) d = std::min (d, a1 - k);
            for (int i = 0; i < numAparos; ++i)
            {
                const int r0 = aparoIni[i], r1 = r0 + aparoLen[i];
                if (k >= r0 && k < r1) return 0.0f;
                d = std::min (d, k < r0 ? r0 - k : k - r1);
            }
            return d >= fade ? 1.0f : (float) d / (float) fade;
        }

        // posição na faixa → amostra da gravação, pulando as regiões aparadas; dist = distância até a emenda mais perto
        int amostraDe (int pos, int& dist) const noexcept
        {
            int k = offset + pos, pulado = 0;
            dist = 1 << 30;
            for (int i = 0; i < numAparos; ++i)
            {
                dist = std::min (dist, std::abs (pos - (aparoIni[i] - offset - pulado)));
                if (k < aparoIni[i]) break;
                k += aparoLen[i]; pulado += aparoLen[i];
            }
            return k;
        }

        Audio() { peaks.assign ((size_t) maxChunks << (chunkBits - peakBits), 0.0f); }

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

        void write (int i, float l, float r) noexcept
        {
            L[i >> chunkBits][i & chunkMask] = l;
            R[i >> chunkBits][i & chunkMask] = r;
            float& p = peaks[(size_t) (i >> peakBits)];
            p = juce::jmax (p, std::abs (l), std::abs (r));
        }

        float l (int i) const noexcept { return L[i >> chunkBits][i & chunkMask]; }
        float r (int i) const noexcept { return R[i >> chunkBits][i & chunkMask]; }
    };

    struct Track
    {
        int id = 0;
        std::atomic<int> state { Empty };
        std::atomic<bool> muted { false }, hidden { false }, dirty { true }, fullRequest { false };
        std::atomic<float> volume { 1.0f };
        std::atomic<int> instrumento { 0 };      // 0 guitarra, 1 baixo, 2 violão, 3 voz
        std::atomic<bool> detalhe { false };     // a tela pediu a onda de perto (zoom do corte)
        double detDe = 0, detAte = 1;            // o trecho pedido (fração da gravação inteira)
        std::unique_ptr<Audio> cur, rec, undo;
        bool undoValid = false, wasPlaying = false;
        std::atomic<Audio*> writing { nullptr };
        std::atomic<int> posShared { 0 }, writtenShared { 0 };

        // usados na thread de áudio (ou com a trava)
        int pos = 0, written = 0, tail = 0, countPos = 0, recOffset = 0;
        int salto = -1, saindo = 0, entrando = 1 << 30;   // marcador movido na tela: abaixa, pula e volta (sem estalo)
        bool retomar = false;                           // marcador movido com a faixa parada: o próximo Play sai dali
        bool alinhar = false, saltoSinc = false;        // faixa presa: entra (ou volta) no ponto em que o relógio está
        int64_t recRelogio = 0;                         // relógio no começo da gravação
        float gainNow = 0.0f;
    };

    Groove()
    {
        tracks.reserve (64);
        for (auto& p : pattern) p.store (0);
    }

    // ===== thread de áudio =====
    void prepare (double sampleRate, int roundTripLatency)
    {
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            fs = sampleRate;
            latency = juce::jmax (0, roundTripLatency);
            drums.prepare (fs);
            fadeIn = juce::jmax (1, (int) (0.003 * fs));
            fadeOut = juce::jmax (1, (int) (0.015 * fs));
            recomputeTiming();
        }
    }

    // L/R chegam com a guitarra ao vivo (já com pedais); saem com faixas + bateria somadas.
    // micL/micR: o microfone já tratado (voz ou violão); vai pra faixa quando ela é de violão ou voz.
    void process (float* L, float* R, const float* micL, const float* micR, int n) noexcept
    {
        const juce::GenericScopedTryLock<juce::SpinLock> sl (lock);
        if (! sl.isLocked())
            return;

        // relógio da volta: anda enquanto uma faixa presa toca ou alguma grava; parado, recomeça na próxima vez
        bool ativo = false;
        if (cicloLen > 0)
            for (auto& tp : tracks)
            {
                const int st = tp->state.load (std::memory_order_relaxed);
                if (! tp->hidden.load (std::memory_order_relaxed)
                    && (st == Rec || st == Count || (st == Play && tp->cur != nullptr && tp->cur->sinc)))
                    ativo = true;
            }
        if (ativo && ! transporte) { relogio = relogioInicio; relogioInicio = 0; }
        transporte = ativo;
        for (auto& tp : tracks)
            if (tp->alinhar)
            {
                tp->alinhar = false;
                const Audio* a = tp->cur.get();
                if (a != nullptr && a->sinc && a->toca() > 0)
                {
                    tp->pos = noRelogio (*a);
                    if (tp->pos > 0) tp->entrando = 0;   // entrou no meio: rampa curta, sem estalo
                }
            }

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

            // marcação de compasso (4 tempos, no andamento): recomeça no 1 de cada gravação e no 1 de cada volta da base.
            // O clique do metrônomo vai só para a saída (fone); a gravação usa a entrada, então ele nunca é gravado.
            {
                bool contando = false, comecou = false;
                for (auto& tp : tracks)
                {
                    const int st = tp->state.load (std::memory_order_relaxed);
                    if (tp->hidden.load (std::memory_order_relaxed)) continue;
                    if (st == Count) contando = true;
                    if (st == Rec && tp->written == 0 && (cicloLen <= 0 || ! sincronizar.load (std::memory_order_relaxed))) comecou = true;
                }
                const bool volta = transporte && cicloLen > 0 && ((relogio % cicloLen) + cicloLen) % cicloLen == 0;
                if (comecou || volta) { metroPos = 0; metroCompasso = 0; }
                if (! contando && metronomo.load (std::memory_order_relaxed))
                    for (int b = 0; b < 4; ++b)
                        if (metroPos == stepStart[b * 4]) drums.click (b == 0);
                if (++metroPos >= barLen) { metroPos = 0; ++metroCompasso; }
            }

            // faixas
            for (auto& tp : tracks)
            {
                Track& t = *tp;
                if (t.hidden.load (std::memory_order_relaxed))
                    continue;

                const int st = t.state.load (std::memory_order_relaxed);
                Audio* w = t.writing.load (std::memory_order_relaxed);

                if (st == Count)
                {
                    for (int b = 0; b < 4; ++b)
                        if (t.countPos == b * beatLen) drums.click (b == 0);

                    if (++t.countPos >= 4 * beatLen)
                    {
                        t.written = 0;
                        t.state.store (Rec);
                    }
                }
                else if (st == Rec || t.tail > 0)
                {
                    if (w != nullptr)
                    {
                        if (t.written < w->capacity())
                        {
                            if (t.written == 0 && st == Rec) t.recRelogio = relogio;
                            if (t.instrumento.load (std::memory_order_relaxed) >= 2)
                                w->write (t.written++, micL != nullptr ? micL[i] : 0.0f, micR != nullptr ? micR[i] : 0.0f);
                            else
                                w->write (t.written++, liveL, liveR);
                            if (st != Rec && --t.tail == 0) t.writing.store (nullptr);
                        }
                        else if (st == Rec)
                            t.fullRequest.store (true);
                    }
                }

                const Audio* a = t.cur.get();
                if (a != nullptr && a->toca() > 0)
                {
                    const float target = st == Play && ! t.muted.load (std::memory_order_relaxed)
                                             ? t.volume.load (std::memory_order_relaxed) : 0.0f;
                    t.gainNow += (target - t.gainNow) * 0.002f;

                    if (st == Play || t.gainNow > 1.0e-5f)
                    {
                        int dist = 1 << 30;
                        const int len = a->toca();
                        const int k = a->mascara ? a->jIni + t.pos : a->amostraDe (t.pos, dist);
                        float g = t.gainNow;
                        if (a->mascara) g *= a->abre (k, fadeIn);
                        if (t.salto >= 0 || t.saltoSinc)
                        {
                            if (t.saindo <= 0)
                            {
                                t.pos = t.saltoSinc ? noRelogio (*a) : juce::jlimit (0, len - 1, t.salto);
                                t.salto = -1; t.saltoSinc = false; t.entrando = 0;
                                continue;
                            }
                            g *= (float) t.saindo-- / (float) fadeIn;
                        }
                        if (t.entrando < fadeIn) g *= (float) t.entrando++ / (float) fadeIn;
                        if (t.pos < fadeIn)                g *= (float) t.pos / (float) fadeIn;
                        else if (len - t.pos <= fadeOut)   g *= (float) (len - t.pos) / (float) fadeOut;
                        if (dist < fadeIn) g *= (float) dist / (float) fadeIn;   // emenda das regiões aparadas: sem estalo
                        if (k < a->total)   // faixa presa que parou antes do fim da volta: o resto é silêncio
                        {
                            addL += a->l (k) * g;
                            addR += a->r (k) * g;
                        }
                        if (++t.pos >= len) t.pos = 0;   // acabou o som: recomeça
                    }
                }
            }

            if (transporte) ++relogio;

            const float d = drums.renderDrums() * dv + drums.renderClick() * 0.8f;
            L[i] = liveL + addL + d;
            R[i] = liveR + addR + d;
        }

        for (auto& t : tracks)
        {
            t->posShared.store (t->pos, std::memory_order_relaxed);
            t->writtenShared.store (t->written, std::memory_order_relaxed);
        }

        drumPosShared.store (drumPos, std::memory_order_relaxed);
        metroShared.store (metroPos, std::memory_order_relaxed);
        compassoShared.store (metroCompasso, std::memory_order_relaxed);
    }

    // ===== thread da tela =====

    // chamado ~30x por segundo: separa memória pra quem está gravando e fecha gravação que encheu
    void service()
    {
        for (auto& t : tracks)
        {
            if (auto* w = t->writing.load())
            {
                const int need = (t->writtenShared.load() + chunkLen / 2) / chunkLen + 2;
                while (w->chunks.load() < need && w->addChunk()) {}
            }

            if (t->fullRequest.exchange (false))
            {
                {
                    const juce::SpinLock::ScopedLockType sl (lock);
                    if (t->state == Rec) finalize (*t);
                }
                emptyTrash();
            }

            if (t->state == Rec)
                t->dirty = true;
        }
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
    void setSincronizar (bool on)         { sincronizar.store (on); }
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

    // zoom do corte: a tela pede a onda de perto do trecho [de, ate] da gravação inteira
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
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            old.swap (tracks);
            tracks.reserve (64);
            cicloLen = 0; baseId = 0; relogio = relogioInicio = 0;
        }
        lastUndoId = -1;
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
        if (auto* t = find (id))
        {
            {
                const juce::SpinLock::ScopedLockType sl (lock);
                if (hide)
                {
                    if (t->state == Rec)        finalize (*t);
                    else if (t->state == Count) cancel (*t);
                    if (t->state == Play)       t->state = Stopped;
                }
                t->hidden = hide;
                recalculaCiclo();
            }
            emptyTrash();
        }
    }

    void discardTrack (int id)
    {
        std::unique_ptr<Track> old;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto it = tracks.begin(); it != tracks.end(); ++it)
                if ((*it)->id == id) { old = std::move (*it); tracks.erase (it); break; }
            recalculaCiclo();
        }
        if (lastUndoId == id) lastUndoId = -1;
    }

    // botão Rec: vazia/com som → grava (substitui); gravando → termina e já toca em loop
    void pressRec (int id)
    {
        auto* t = find (id);
        if (t == nullptr) return;

        const int st = t->state;

        if (st == Rec || st == Count)
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            if (st == Rec) finalize (*t); else cancel (*t);
        }
        else
        {
            auto a = std::make_unique<Audio>();
            a->addChunk(); a->addChunk();
            const juce::SpinLock::ScopedLockType sl (lock);
            dispose (std::move (t->rec));
            t->rec = std::move (a);
            t->wasPlaying = st == Play;
            t->writing = t->rec.get();
            t->written = 0;
            t->tail = 0;
            t->countPos = 0;
            t->recOffset = t->instrumento >= 2 ? micLatency : latency;
            // sincronizadas: a contagem vale para a base; faixa presa grava na hora, no tempo da base
            const bool presa = sincronizar.load() && cicloLen > 0 && outraSinc (*t);
            if (t->instrumento < 3) instAtual = t->instrumento.load();
            else if (instAtual.load() == 2) instAtual = 0;   // gravar voz: o microfone sai do modo violão
            t->state = countIn && ! presa ? Count : Rec;
            t->dirty = true;
        }

        emptyTrash();
    }

    // botão Play: toca do começo / para; gravando → termina e toca
    void pressPlay (int id)
    {
        auto* t = find (id);
        if (t == nullptr) return;

        {
            const juce::SpinLock::ScopedLockType sl (lock);
            switch (t->state.load())
            {
                case Rec:     finalize (*t); break;
                case Count:   cancel (*t); break;
                case Play:    t->state = Stopped; break;
                case Stopped: { const int p = t->pos; const bool r = t->retomar; startPlaying (*t); if (r && ! t->alinhar && t->cur != nullptr && p < t->cur->toca()) t->pos = p; break; }
                default: break;
            }
        }
        emptyTrash();
    }

    void stopAll()
    {
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto& t : tracks)
            {
                if (t->state == Rec)        finalize (*t);
                else if (t->state == Count) cancel (*t);
                if (t->state == Play)       t->state = Stopped;
            }
            drumsOn = false;
        }
        emptyTrash();
    }

    void playAll()
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        for (auto& t : tracks)
            if (! t->hidden && t->state == Stopped)
                startPlaying (*t);
    }

    bool anythingPlaying() const
    {
        if (drumsOn) return true;
        for (auto& t : tracks)
            if (! t->hidden && t->state != Empty && t->state != Stopped) return true;
        return false;
    }

    void setMuted (int id, bool m)          { if (auto* t = find (id)) t->muted = m; }

    // corte manual: ini e fim de 0 a 1 da gravação inteira
    void setTrim (int id, double ini, double fim)
    {
        auto* t = find (id);
        if (t == nullptr) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        Audio* a = t->cur.get();
        if (a == nullptr || a->total <= 0 || t->state == Empty || t->state == Rec || t->state == Count || baseTravada (*t)) return;
        const int V = a->vista(), j0 = a->mascara ? a->jIni : 0, j1 = a->mascara ? a->jIni + a->jLen : a->total;   // presa: o corte fica dentro da janela
        const int ml = juce::jmin (j1 - j0, minLen());
        int i0 = juce::jlimit (j0, j1 - ml, (int) std::round (ini * V));
        int i1 = juce::jlimit (i0 + ml, j1, (int) std::round (fim * V));
        a->offset = i0; a->length = i1 - i0;
        ajustaAparos (*a);
        recalculaCiclo();
        if (t->pos >= a->toca()) t->pos = 0;
        t->dirty = true;
    }

    // Cortar na base: com faixas presas a ela, o corte passa a silenciar (a volta não muda); sozinha, volta a encurtar.
    void prepararCorte (int id)
    {
        auto* t = find (id);
        if (t == nullptr || t->cur == nullptr || ! t->cur->base || t->state == Empty || t->state == Rec || t->state == Count) return;
        const bool presas = sincronizar.load() && outraSinc (*t);
        Audio* a = t->cur.get();
        if (presas && ! a->mascara)
        {
            std::unique_ptr<Audio> b;
            if (a->numAparos > 0) b = assar (*a);   // emendas viram uma gravação contínua (fora da trava)
            {
                const juce::SpinLock::ScopedLockType sl (lock);
                if (b != nullptr) { dispose (std::move (t->cur)); t->cur = std::move (b); a = t->cur.get(); }
                a->mascara = true;
                a->jIni = a->offset; a->jLen = a->length;
                a->autoIni = a->jIni; a->autoFim = a->jIni + a->jLen;
                if (t->pos >= a->toca()) t->pos = 0;
                t->dirty = true;
                recalculaCiclo();
            }
            emptyTrash();
        }
        else if (! presas && a->mascara)
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            a->mascara = false;
            ajustaAparos (*a);
            if (t->pos >= a->toca()) t->pos = 0;
            t->dirty = true;
            recalculaCiclo();
        }
    }

    // marcador de tempo: frac de 0 a 1 do trecho que toca. Tocando, pula para lá; parada, o próximo Play começa dali.
    void setPosicao (int id, double frac)
    {
        auto* t = find (id);
        if (t == nullptr) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        Audio* a = t->cur.get();
        if (a == nullptr || a->toca() <= 0) return;
        const int alvo = juce::jlimit (0, a->toca() - 1, (int) std::round (frac * a->toca()));
        if (sincronizar.load() && a->sinc && cicloLen > 0)
        {
            // sincronizadas: o marcador é um só. Todas as faixas presas vão juntas para o novo ponto.
            if (transporte)
            {
                relogio += alvo - noRelogio (*a);
                for (auto& u : tracks)
                    if (! u->hidden && u->state == Play && u->cur != nullptr && u->cur->sinc) { u->saltoSinc = true; u->saindo = fadeIn; }
            }
            else
            {
                relogioInicio = a->ancora + alvo;
                if (t->state == Stopped) { t->pos = alvo; t->posShared.store (alvo); }
            }
            return;
        }
        if (t->state == Play) { t->salto = alvo; t->saindo = fadeIn; }
        else if (t->state == Stopped) { t->pos = alvo; t->retomar = true; t->posShared.store (alvo); }
    }

    // aparar: lista de regiões [ini, fim], de 0 a 1 da gravação inteira (lista vazia = toca tudo)
    void setAparos (int id, const juce::var& lista)
    {
        auto* t = find (id);
        if (t == nullptr) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        Audio* a = t->cur.get();
        if (a == nullptr || a->total <= 0 || t->state == Empty || t->state == Rec || t->state == Count || baseTravada (*t)) return;
        const int V = a->vista();
        a->numAparos = 0;
        if (auto* arr = lista.getArray())
            for (auto& r : *arr)
                if (a->numAparos < Audio::maxAparos && r.isArray() && r.size() >= 2)
                {
                    const int i0 = (int) std::round ((double) r[0] * V), i1 = (int) std::round ((double) r[1] * V);
                    if (i1 > i0) { a->aparoIni[a->numAparos] = i0; a->aparoLen[a->numAparos] = i1 - i0; ++a->numAparos; }
                }
        ajustaAparos (*a);
        recalculaCiclo();
        if (t->pos >= a->toca()) t->pos = 0;
        t->dirty = true;
    }

    // regiões em ordem, dentro do corte, juntando as que se encostam; sempre sobra o mínimo tocando
    void ajustaAparos (Audio& a)
    {
        std::vector<std::pair<int, int>> r, ok;
        for (int i = 0; i < a.numAparos; ++i) r.push_back ({ a.aparoIni[i], a.aparoIni[i] + a.aparoLen[i] });
        std::sort (r.begin(), r.end());
        for (auto [i0, i1] : r)
        {
            i0 = juce::jmax (i0, a.offset + 1);
            i1 = juce::jmin (i1, a.offset + a.length - 1);
            if (i1 - i0 < 1) continue;
            if (! ok.empty() && i0 <= ok.back().second) ok.back().second = juce::jmax (ok.back().second, i1);
            else ok.push_back ({ i0, i1 });
        }
        auto soma = [&ok] { int s = 0; for (auto& p : ok) s += p.second - p.first; return s; };
        while (! ok.empty() && a.length - soma() < juce::jmin (a.length, minLen())) ok.pop_back();
        a.numAparos = juce::jmin ((int) ok.size(), Audio::maxAparos);
        a.aparado = 0;
        for (int i = 0; i < a.numAparos; ++i)
        {
            a.aparoIni[i] = ok[(size_t) i].first;
            a.aparoLen[i] = ok[(size_t) i].second - ok[(size_t) i].first;
            a.aparado += a.aparoLen[i];
        }
    }

    // volta pro corte automático
    void autoTrim (int id)
    {
        auto* t = find (id);
        if (t == nullptr) return;
        const juce::SpinLock::ScopedLockType sl (lock);
        Audio* a = t->cur.get();
        if (a == nullptr || a->autoFim <= a->autoIni || t->state == Empty || t->state == Rec || t->state == Count || baseTravada (*t)) return;
        a->offset = a->autoIni; a->length = a->autoFim - a->autoIni;
        ajustaAparos (*a);
        recalculaCiclo();
        if (t->pos >= a->toca()) t->pos = 0;
        t->dirty = true;
    }
    void setTrackVolume (int id, float v)   { if (auto* t = find (id)) { const float g = v / 80.0f; t->volume = g * g; } }

    // Apagar: fica vazia (dá pra desfazer com Z)
    void clearTrack (int id)
    {
        if (auto* t = find (id))
        {
            {
                const juce::SpinLock::ScopedLockType sl (lock);
                if (t->state == Rec || t->state == Count) cancel (*t);
                stopTail (*t);
                if (t->cur != nullptr)
                {
                    t->wasPlaying = t->state == Play;
                    dispose (std::move (t->undo));
                    t->undo = std::move (t->cur);
                    t->undoValid = true;
                    lastUndoId = id;
                }
                t->state = Empty;
                t->dirty = true;
                recalculaCiclo();
            }
            emptyTrash();
        }
    }

    // desfaz a última gravação ou o último Apagar
    bool undo()
    {
        auto* t = find (lastUndoId);
        if (t == nullptr || ! t->undoValid) return false;

        {
            const juce::SpinLock::ScopedLockType sl (lock);
            if (t->state == Rec || t->state == Count) cancel (*t);
            stopTail (*t);
            dispose (std::move (t->cur));
            t->cur = std::move (t->undo);
            t->undoValid = false;

            if (t->cur == nullptr)   t->state = Empty;
            else if (t->wasPlaying)  startPlaying (*t);
            else                     t->state = Stopped;

            t->dirty = true;
            recalculaCiclo();
        }
        emptyTrash();
        lastUndoId = -1;
        return true;
    }

    juce::var describe() const
    {
        auto* o = new juce::DynamicObject();
        const int bl = juce::jmax (1, barLen);
        o->setProperty ("bateria", drumsOn.load());
        o->setProperty ("virada", fillRequest.load() || (drumsOn && fillThisBar));
        o->setProperty ("passo", drumsOn ? drumPosShared.load() * 16 / bl : -1);
        o->setProperty ("bpm", bpm);
        o->setProperty ("tocando", anythingPlaying());
        o->setProperty ("podeDesfazer", lastUndoId >= 0);
        o->setProperty ("instrumento", instAtual.load());
        o->setProperty ("sincronizar", sincronizar.load());
        {
            // marcação: compasso (desde o 1 da gravação ou da volta) e tempo de 1 a 4
            const int mp = metroShared.load();
            int batida = 0;
            for (int b = 1; b < 4; ++b) if (mp >= stepStart[b * 4]) batida = b;
            o->setProperty ("compasso", compassoShared.load() + 1);
            o->setProperty ("batida", batida + 1);
        }

        static const char* names[] = { "vazia", "contagem", "gravando", "tocando", "parada" };
        juce::Array<juce::var> list;

        for (auto& t : tracks)
        {
            auto* f = new juce::DynamicObject();
            const int st = juce::jlimit (0, 4, t->state.load());
            const int len = t->cur != nullptr ? t->cur->toca() : 0;
            f->setProperty ("id", t->id);
            f->setProperty ("estado", names[st]);
            f->setProperty ("instrumento", t->instrumento.load());
            // 0 independente, 1 presa à base, 2 base (3 = base com o corte travado: há faixas presas a ela)
            f->setProperty ("sinc", t->cur == nullptr || st == Empty || ! t->cur->sinc ? 0 : t->cur->base ? 2 : 1);
            f->setProperty ("dur", len / fs);
            f->setProperty ("pos", len > 0 ? (double) t->posShared.load() / len : 0.0);
            f->setProperty ("seg", t->posShared.load() / fs);
            f->setProperty ("gravado", st == Rec ? t->writtenShared.load() / fs : 0.0);
            f->setProperty ("contagem", st == Count ? t->countPos * 4 / juce::jmax (1, 4 * stepStart[4]) + 1 : 0);
            list.add (juce::var (f));
        }

        o->setProperty ("faixas", list);
        return juce::var (o);
    }

    // desenho das ondas que mudaram
    juce::var takePeaks()
    {
        juce::Array<juce::var> list;

        // picos de [start, start + span) em numBins barras; o que passar de "upto" fica vazio
        auto bins = [] (const Audio* a, int start, int span, int upto, int nb = numBins)
        {
            juce::Array<juce::var> pk;
            for (int b = 0; b < nb; ++b)
            {
                float m = 0;
                const int b0 = start + (int) ((int64_t) span * b / nb);
                if (a != nullptr && span > 0 && b0 < upto)
                {
                    const int s = b0 >> peakBits;
                    const int e = juce::jmax (s + 1, juce::jmin (upto, start + (int) ((int64_t) span * (b + 1) / nb)) >> peakBits);
                    for (int k = s; k < e && k < (int) a->peaks.size(); ++k) m = juce::jmax (m, a->peaks[(size_t) k]);
                }
                pk.add (std::round (juce::jmin (1.0f, m) * 1000.0f) / 1000.0);
            }
            return pk;
        };

        for (auto& t : tracks)
            if (t->dirty.exchange (false))
            {
                auto* f = new juce::DynamicObject();
                f->setProperty ("id", t->id);

                if (t->state == Rec && t->rec != nullptr)
                {
                    // gravando: escala parada (do tamanho da maior faixa, ou 8 s), dobra só se passar do fim
                    const int len = t->writtenShared.load();
                    int escala = (int) (8.0 * fs);
                    for (auto& o : tracks)
                        if (o.get() != t.get() && ! o->hidden && o->cur != nullptr && o->state != Empty)
                            escala = juce::jmax (escala, o->cur->toca());
                    while (escala < len) escala *= 2;
                    f->setProperty ("picos", bins (t->rec.get(), 0, escala, len));
                }
                else if (t->state != Empty && t->state != Count && t->cur != nullptr)
                {
                    const Audio* a = t->cur.get();
                    const int total = a->vista();
                    if (a->mascara)
                    {
                        // faixa presa: a onda pequena mostra a janela inteira; o silenciado fica vazio
                        auto pk = bins (a, a->jIni, a->jLen, a->total);
                        for (int b = 0; b < numBins; ++b)
                            if (a->abre (a->jIni + (int) ((int64_t) a->jLen * (2 * b + 1) / (2 * numBins)), 1) <= 0.0f) pk.set (b, 0.0);
                        f->setProperty ("picos", pk);
                        f->setProperty ("janela", juce::Array<juce::var> { (double) a->jIni / total, (double) (a->jIni + a->jLen) / total });
                    }
                    else if (a->numAparos > 0)
                    {
                        // a onda pequena mostra o que toca: as partes coladas, sem as regiões aparadas
                        juce::Array<juce::var> pk;
                        const int L = juce::jmax (1, a->toca());
                        int ini = a->offset, usados = 0;
                        for (int i = 0; i <= a->numAparos; ++i)
                        {
                            const bool ultima = i == a->numAparos;
                            const int fim = ultima ? a->offset + a->length : a->aparoIni[i];
                            const int nb = ultima ? numBins - usados
                                                  : juce::jlimit (1, numBins - usados - (a->numAparos - i), (int) std::round ((double) numBins * (fim - ini) / L));
                            pk.addArray (bins (a, ini, fim - ini, fim, nb));
                            usados += nb;
                            if (! ultima) ini = a->aparoIni[i] + a->aparoLen[i];
                        }
                        f->setProperty ("picos", pk);
                    }
                    else
                        f->setProperty ("picos", bins (a, a->offset, a->length, a->offset + a->length));
                    f->setProperty ("inteiro", bins (a, 0, total, total));
                    if (t->detalhe.exchange (false))
                    {
                        // zoom: 1200 barras do trecho pedido, olhando amostra por amostra quando está bem perto
                        const int lim = juce::jmin (total, a->capacity());
                        const int d0 = (int) (t->detDe * total), d1 = juce::jmax (d0 + 1, (int) (t->detAte * total));
                        const int nb = 1200;
                        juce::Array<juce::var> det;
                        det.ensureStorageAllocated (nb);
                        for (int b = 0; b < nb; ++b)
                        {
                            const int b0 = d0 + (int) ((int64_t) (d1 - d0) * b / nb);
                            const int b1 = juce::jmin (lim, juce::jmax (b0 + 1, d0 + (int) ((int64_t) (d1 - d0) * (b + 1) / nb)));
                            float m = 0;
                            if (b1 - b0 >= 4096)
                            {
                                for (int k = b0 >> peakBits; k < (b1 >> peakBits) && k < (int) a->peaks.size(); ++k) m = juce::jmax (m, a->peaks[(size_t) k]);
                            }
                            else
                                for (int k = b0; k < b1; ++k) m = juce::jmax (m, std::abs (a->l (k)), std::abs (a->r (k)));
                            det.add (std::round (juce::jmin (1.0f, m) * 1000.0f) / 1000.0);
                        }
                        auto* d = new juce::DynamicObject();
                        d->setProperty ("de", t->detDe);
                        d->setProperty ("ate", t->detAte);
                        d->setProperty ("picos", det);
                        f->setProperty ("detalhe", juce::var (d));
                    }
                    f->setProperty ("ini", (double) a->offset / total);
                    f->setProperty ("fim", (double) (a->offset + a->length) / total);
                    juce::Array<juce::var> ap;
                    for (int i = 0; i < a->numAparos; ++i)
                        ap.add (juce::Array<juce::var> { (double) a->aparoIni[i] / total, (double) (a->aparoIni[i] + a->aparoLen[i]) / total });
                    f->setProperty ("aparos", ap);
                    f->setProperty ("total", total / fs);
                }
                else
                    f->setProperty ("picos", bins (nullptr, 0, 0, 0));

                list.add (juce::var (f));
            }

        return list;
    }

    // ===== salvar e abrir loops =====
    // pasta do loop: faixa-N.wav + projeto.json
    bool saveProject (const juce::File& folder, const juce::var& faixas, const juce::var& extra)
    {
        auto tmp = folder.getSiblingFile (folder.getFileName() + ".salvando");
        tmp.deleteRecursively();
        if (! tmp.createDirectory()) return false;

        juce::Array<juce::var> list;
        juce::WavAudioFormat wav;

        for (int i = 0; i < faixas.size(); ++i)
        {
            const auto& f = faixas[i];
            auto* o = new juce::DynamicObject();
            o->setProperty ("nome", f["nome"]);
            o->setProperty ("vol", f["vol"]);
            o->setProperty ("mudo", f["mudo"]);
            if (auto* tt = find ((int) f["id"])) o->setProperty ("instrumento", tt->instrumento.load());

            if (auto* t = find ((int) f["id"]))
                if (t->cur != nullptr && t->cur->length > 0 && t->state != Empty)
                {
                    const auto name = "faixa-" + juce::String (i + 1) + ".wav";
                    if (! writeWav (*t->cur, tmp.getChildFile (name), wav)) return false;
                    o->setProperty ("arquivo", name);
                    o->setProperty ("ini", t->cur->offset / fs);
                    o->setProperty ("fim", (t->cur->offset + t->cur->length) / fs);
                    o->setProperty ("autoIni", t->cur->autoIni / fs);
                    o->setProperty ("autoFim", t->cur->autoFim / fs);
                    juce::Array<juce::var> ap;
                    for (int k = 0; k < t->cur->numAparos; ++k)
                        ap.add (juce::Array<juce::var> { t->cur->aparoIni[k] / fs, (t->cur->aparoIni[k] + t->cur->aparoLen[k]) / fs });
                    if (! ap.isEmpty()) o->setProperty ("aparos", ap);
                    if (t->cur->sinc)
                    {
                        o->setProperty ("sinc", t->cur->base ? 2 : 1);
                        o->setProperty ("mascara", t->cur->mascara);
                        o->setProperty ("janIni", t->cur->jIni);
                        o->setProperty ("janLen", t->cur->jLen);
                        o->setProperty ("ancora", t->cur->ancora);
                        o->setProperty ("taxa", fs);
                    }
                }

            list.add (juce::var (o));
        }

        auto* root = new juce::DynamicObject();
        root->setProperty ("versao", 2);
        root->setProperty ("faixas", list);
        root->setProperty ("extra", extra);
        if (! tmp.getChildFile ("projeto.json").replaceWithText (juce::JSON::toString (juce::var (root))))
            return false;

        if (folder.exists() && ! folder.deleteRecursively()) return false;
        return tmp.moveFileTo (folder);
    }

    // abre o loop salvo no lugar das faixas atuais; devolve a lista pra tela
    juce::var loadProject (const juce::File& folder, int firstId)
    {
        auto json = juce::JSON::parse (folder.getChildFile ("projeto.json"));
        if (! json.isObject()) return {};

        juce::AudioFormatManager fm;
        fm.registerBasicFormats();

        std::vector<std::unique_ptr<Track>> fresh;
        juce::Array<juce::var> out;
        const auto& faixas = json["faixas"];

        for (int i = 0; i < faixas.size(); ++i)
        {
            const auto& f = faixas[i];
            auto t = std::make_unique<Track>();
            t->id = firstId + i;
            t->muted = (bool) f["mudo"];
            t->instrumento = juce::jlimit (0, 3, (int) f["instrumento"]);
            const float v = f["vol"].isVoid() ? 80.0f : (float) (double) f["vol"];
            t->volume = (v / 80.0f) * (v / 80.0f);

            if (f["arquivo"].toString().isNotEmpty())
                if (auto a = readWav (folder.getChildFile (f["arquivo"].toString()), fm))
                {
                    // corte salvo (loops antigos não têm: toca o arquivo inteiro)
                    auto amostra = [&a, this] (const juce::var& v, int padrao)
                    { return v.isVoid() ? padrao : juce::jlimit (0, a->total, (int) std::round ((double) v * fs)); };
                    const int i0 = amostra (f["ini"], 0), i1 = amostra (f["fim"], a->total);
                    if (i1 - i0 >= juce::jmin (a->total, minLen())) { a->offset = i0; a->length = i1 - i0; }
                    a->autoIni = amostra (f["autoIni"], a->offset);
                    a->autoFim = amostra (f["autoFim"], a->offset + a->length);
                    if (a->autoFim <= a->autoIni) { a->autoIni = a->offset; a->autoFim = a->offset + a->length; }
                    // regiões aparadas (0.2.8 salvava uma só, como trechoIni/trechoFim)
                    auto lerAparo = [&a, &amostra] (const juce::var& i0, const juce::var& i1)
                    {
                        const int x0 = amostra (i0, 0), x1 = amostra (i1, 0);
                        if (x1 > x0 && a->numAparos < Audio::maxAparos) { a->aparoIni[a->numAparos] = x0; a->aparoLen[a->numAparos] = x1 - x0; ++a->numAparos; }
                    };
                    if (auto* ap = f["aparos"].getArray())
                        for (auto& r : *ap) if (r.isArray() && r.size() >= 2) lerAparo (r[0], r[1]);
                    if (! f["trechoIni"].isVoid()) lerAparo (f["trechoIni"], f["trechoFim"]);
                    // sincronia (0.2.10): só vale na mesma taxa de amostragem em que foi gravado
                    if ((int) f["sinc"] > 0 && std::abs ((double) f["taxa"] - fs) < 1.0)
                    {
                        a->sinc = true;
                        a->base = (int) f["sinc"] == 2;
                        a->mascara = f["mascara"].isVoid() ? ! a->base : (bool) f["mascara"];
                        a->jIni = (int) f["janIni"]; a->jLen = (int) f["janLen"]; a->ancora = (int) f["ancora"];
                        if (a->mascara && a->jLen <= 0) a->sinc = a->mascara = false;
                    }
                    ajustaAparos (*a);
                    t->cur = std::move (a);
                    t->state = Stopped;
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

        {
            const juce::SpinLock::ScopedLockType sl (lock);
            fresh.swap (tracks);
            tracks.reserve (64);
            cicloLen = 0; baseId = 0;
            recalculaCiclo();
        }
        lastUndoId = -1;

        auto* res = new juce::DynamicObject();
        res->setProperty ("faixas", out);
        res->setProperty ("extra", json["extra"]);
        return juce::var (res);
    }

    bool hasAudio() const
    {
        for (auto& t : tracks)
            if (! t->hidden && t->cur != nullptr && t->state != Empty) return true;
        return false;
    }

private:
    Track* find (int id)
    {
        for (auto& t : tracks)
            if (t->id == id) return t.get();
        return nullptr;
    }

    // ---- com a trava ----
    void finalize (Track& t)
    {
        if (t.rec == nullptr || t.written < (int) (0.15 * fs))   // curto demais: ignora
        {
            cancel (t);
            return;
        }

        dispose (std::move (t.undo));
        t.undo = std::move (t.cur);
        t.undoValid = true;
        t.cur = std::move (t.rec);
        t.cur->length = t.written;
        t.cur->offset = t.recOffset;   // compensa o atraso: o som que chega agora foi tocado um pouco antes
        t.cur->total = juce::jmin (t.cur->capacity(), t.recOffset + t.written);
        t.tail = t.recOffset;          // e continua gravando esse pedacinho que ainda vai chegar
        if (t.tail == 0) t.writing = nullptr;
        const int fimRec = t.cur->offset + t.cur->length;   // onde você apertou Rec para terminar
        cortarSilencio (*t.cur, t.cur->offset, fimRec);

        Audio& a = *t.cur;
        if (sincronizar.load())
        {
            if (cicloLen <= 0 || ! outraSinc (t))
            {
                // base: a volta vai do primeiro som até o Rec final (o silêncio do fim faz parte do tempo)
                a.length = fimRec - a.offset; a.autoFim = fimRec;
                a.sinc = a.base = true; a.ancora = 0;
                relogio = relogioInicio = 0;
            }
            else
            {
                // presa: o som achado (sem o silêncio) dá o número de voltas; a janela começa no som e fica no relógio
                const int s0 = a.offset, som = a.length;
                const int maxN = juce::jmax (1, (((int) maxChunks << chunkBits) - s0) / cicloLen - 1);
                const int n = juce::jlimit (1, maxN, (int) std::lround ((double) som / cicloLen));
                a.sinc = a.mascara = true;
                a.jIni = s0; a.jLen = n * cicloLen;
                a.offset = a.autoIni = a.jIni; a.length = a.jLen; a.autoFim = a.jIni + a.jLen;
                a.numAparos = 0; a.aparado = 0;
                const int64_t c0 = t.recRelogio + (s0 - t.recOffset);   // relógio no começo da janela
                a.ancora = (int) (((c0 % a.jLen) + a.jLen) % a.jLen);
            }
        }
        recalculaCiclo();   // antes do Play: a base já entra alinhada ao relógio
        startPlaying (t);
        lastUndoId = t.id;
    }

    // a volta vem da base (a faixa sincronizada que não é presa); sem base, fica a das faixas presas que sobraram
    void recalculaCiclo()
    {
        Track* base = nullptr;
        bool presas = false;
        for (auto& u : tracks)
            if (! u->hidden && u->state != Empty && u->cur != nullptr && u->cur->sinc)
            {
                if (! u->cur->base) presas = true;
                else if (base == nullptr || u->id == baseId) base = u.get();
            }
        if (base != nullptr) { baseId = base->id; cicloLen = base->cur->toca(); }
        else { baseId = 0; if (! presas) cicloLen = 0; }
    }

    bool outraSinc (const Track& t) const
    {
        for (auto& u : tracks)
            if (u.get() != &t && ! u->hidden && u->state != Empty && u->cur != nullptr && u->cur->sinc) return true;
        return false;
    }

    // base com faixas presas a ela: o corte fica travado (mudar o tamanho tiraria as outras do tempo)
    bool baseTravada (const Track& t) const
    {
        return sincronizar.load() && t.cur != nullptr && t.cur->base && ! t.cur->mascara && outraSinc (t);
    }

    // a parte que toca (sem as regiões aparadas) numa gravação nova, com a mesma rampa das emendas
    std::unique_ptr<Audio> assar (const Audio& a) const
    {
        const int n = a.toca();
        auto b = std::make_unique<Audio>();
        while (b->capacity() < n + 1 && b->addChunk()) {}
        const int lim = juce::jmin (n, b->capacity());
        for (int p = 0; p < lim; ++p)
        {
            int d = 0;
            const int k = a.amostraDe (p, d);
            const float g = d < fadeIn ? (float) d / (float) fadeIn : 1.0f;
            b->write (p, k < a.total ? a.l (k) * g : 0.0f, k < a.total ? a.r (k) * g : 0.0f);
        }
        b->total = lim; b->offset = 0; b->length = lim; b->autoIni = 0; b->autoFim = lim;
        b->sinc = b->base = true; b->ancora = a.ancora;
        return b;
    }

    int noRelogio (const Audio& a) const noexcept
    {
        const int len = a.toca();
        return len > 0 ? (int) (((relogio - a.ancora) % len + len) % len) : 0;
    }

    // Tira o silêncio do começo e do fim: a faixa fica só com o que foi tocado.
    // Usa os picos (1 a cada 1024 amostras) pra achar rápido e depois acerta na amostra.
    void cortarSilencio (Audio& a, int from, int to)
    {
        a.autoIni = a.offset; a.autoFim = a.offset + a.length;
        if (to - from <= minLen()) return;

        const int pb0 = from >> peakBits, pb1 = juce::jmin ((int) a.peaks.size() - 1, (to - 1) >> peakBits);
        float top = 0;
        for (int k = pb0; k <= pb1; ++k) top = juce::jmax (top, a.peaks[(size_t) k]);
        if (top < 0.01f) return;                                   // só chiado: deixa como está

        const float thr = juce::jmax (0.004f, top * 0.06f);        // ~24 dB abaixo do mais alto
        int first = -1, last = -1;
        for (int k = pb0; k <= pb1 && first < 0; ++k) if (a.peaks[(size_t) k] > thr) first = k;
        for (int k = pb1; k >= pb0 && last < 0; --k)  if (a.peaks[(size_t) k] > thr) last = k;
        if (first < 0) return;

        auto alto = [&a, thr] (int i) { return std::abs (a.l (i)) > thr || std::abs (a.r (i)) > thr; };
        int s = juce::jmax (from, first << peakBits);
        const int sEnd = juce::jmin (to, (first + 1) << peakBits);
        while (s < sEnd - 1 && ! alto (s)) ++s;
        int e = juce::jmin (to, (last + 1) << peakBits) - 1;
        const int eStart = juce::jmax (from, last << peakBits);
        while (e > eStart && ! alto (e)) --e;

        int ini = juce::jmax (from, s - (int) (0.012 * fs));       // um tiquinho antes da palhetada
        int fim = juce::jmin (to, e + (int) (0.08 * fs));          // e um tiquinho do fim da nota
        if (fim - ini < minLen()) fim = juce::jmin (to, ini + minLen());
        if (fim - ini < minLen()) ini = juce::jmax (from, fim - minLen());

        a.offset = ini; a.length = fim - ini;
        a.autoIni = ini; a.autoFim = fim;
    }

    int minLen() const { return (int) (0.15 * fs); }

    void cancel (Track& t)
    {
        t.writing = nullptr;
        t.tail = 0;
        dispose (std::move (t.rec));
        if (t.cur != nullptr) { if (t.wasPlaying) startPlaying (t); else t.state = Stopped; }
        else t.state = Empty;
        t.dirty = true;
    }

    void stopTail (Track& t)
    {
        if (t.tail > 0) { t.tail = 0; t.writing = nullptr; }
    }

    void startPlaying (Track& t)
    {
        t.pos = 0;
        t.salto = -1; t.retomar = false; t.entrando = 1 << 30; t.saltoSinc = false;
        t.alinhar = sincronizar.load() && t.cur != nullptr && t.cur->sinc && cicloLen > 0;
        t.gainNow = t.muted ? 0.0f : t.volume.load();
        t.state = Play;
        t.dirty = true;
    }

    void dispose (std::unique_ptr<Audio> a) { if (a != nullptr) trash.push_back (std::move (a)); }
    void emptyTrash() { trash.clear(); }   // libera memória fora da trava

    // ---- arquivos ----
    bool writeWav (const Audio& a, const juce::File& file, juce::WavAudioFormat& wav)
    {
        auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream());
        if (stream == nullptr) return false;

        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                       .withSampleRate (fs)
                                                       .withNumChannels (2)
                                                       .withBitsPerSample (24));
        if (writer == nullptr) return false;

        juce::AudioBuffer<float> buf (2, 8192);
        const int total = a.total;   // só o que foi gravado (a janela de uma faixa presa pode passar do fim: é silêncio)
        for (int done = 0; done < total; )
        {
            const int n = juce::jmin (8192, total - done);
            for (int i = 0; i < n; ++i)
            {
                buf.setSample (0, i, a.l (done + i));
                buf.setSample (1, i, a.r (done + i));
            }
            if (! writer->writeFromAudioSampleBuffer (buf, 0, n)) return false;
            done += n;
        }
        return true;
    }

    std::unique_ptr<Audio> readWav (const juce::File& file, juce::AudioFormatManager& fm)
    {
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples <= 0) return nullptr;

        const double ratio = reader->sampleRate / fs;
        const int64_t srcLen = reader->lengthInSamples;
        const int len = (int) juce::jmin<int64_t> ((int64_t) maxChunks * chunkLen - 1, (int64_t) std::floor (srcLen / ratio));

        auto a = std::make_unique<Audio>();
        while (a->capacity() < len && a->addChunk()) {}

        juce::AudioBuffer<float> in (2, 8192);
        juce::LagrangeInterpolator li[2];
        int outPos = 0;
        std::vector<float> tmp ((size_t) 8192 + 8);

        for (int64_t pos = 0; pos < srcLen && outPos < len; )
        {
            const int n = (int) juce::jmin<int64_t> (8192, srcLen - pos);
            in.clear();
            reader->read (&in, 0, n, pos, true, true);
            if (reader->numChannels == 1) in.copyFrom (1, 0, in, 0, 0, n);

            if (std::abs (ratio - 1.0) < 1.0e-6)
            {
                for (int i = 0; i < n && outPos < len; ++i, ++outPos)
                    a->write (outPos, in.getSample (0, i), in.getSample (1, i));
            }
            else
            {
                const int outN = juce::jmin (len - outPos, (int) (n / ratio));
                std::vector<float> l ((size_t) outN), r ((size_t) outN);
                li[0].process (ratio, in.getReadPointer (0), l.data(), outN, n, 0);
                li[1].process (ratio, in.getReadPointer (1), r.data(), outN, n, 0);
                for (int i = 0; i < outN; ++i, ++outPos) a->write (outPos, l[(size_t) i], r[(size_t) i]);
            }
            pos += n;
        }

        a->length = outPos;
        a->offset = 0;
        a->total = outPos;
        a->autoIni = 0; a->autoFim = outPos;
        if (a->length <= 0) return nullptr;
        return a;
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

    juce::SpinLock lock;
    std::vector<std::unique_ptr<Track>> tracks;
    std::vector<std::unique_ptr<Audio>> trash;
    int lastUndoId = -1;

    double fs = 48000;
    float bpm = 92;
    int latency = 0, micLatency = 0, fadeIn = 144, fadeOut = 720;
    std::atomic<bool> sincronizar { true }, metronomo { false };
    int metroPos = 0, metroCompasso = 0;
    std::atomic<int> metroShared { 0 }, compassoShared { 0 };
    int cicloLen = 0, baseId = 0;                  // a volta (amostras) e a faixa base
    int64_t relogio = 0, relogioInicio = 0;        // relógio da volta (thread de áudio, ou com a trava)
    bool transporte = false;
    int barLen = 1, stepStart[17] {};
    int drumPos = 0, nextStep = 0;
    bool fillThisBar = false, crashNow = false;

    std::atomic<int> mode { 2 }, drumPosShared { 0 }, instAtual { 0 };
    std::atomic<float> drumVolume { 0.43f };
    std::atomic<uint16_t> pattern[3];
    std::atomic<bool> countIn { false }, fillRequest { false }, drumsOn { false };

    DrumSynth drums;
};
