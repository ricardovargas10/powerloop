#include "Loop.h"

// Loops salvos: gravar, abrir (inclusive os de versões antigas) e trazer uma faixa de outro loop.

struct Groove::Antiga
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

// Um loop sendo gravado no disco, em pedaços: salvar espera até o fim; a sessão é guardada aos poucos, sem parar a tela.
// pasta do loop: faixa-N.wav (as camadas somadas) + projeto.json. Todas as faixas têm o tamanho do loop inteiro.
struct Groove::Gravador
{
    juce::File folder, tmp;
    juce::var root;
    Laco laco;
    std::vector<std::pair<juce::File, std::vector<const Audio*>>> arquivos;
    std::unique_ptr<juce::AudioFormatWriter> writer;
    juce::AudioBuffer<float> buf { 2, 8192 };
    size_t qual = 0;
    int feito = 0;

    ~Gravador() { writer.reset(); if (tmp.exists()) tmp.deleteRecursively(); }
};

std::shared_ptr<Groove::Gravador> Groove::preparaGravador (const juce::File& folder, const char* sufixo, const juce::var& faixas, const juce::var& extra, const juce::var& ficha)
{
    auto g = std::make_shared<Gravador>();
    g->folder = folder;
    g->laco = laco;
    const auto tmp = folder.getSiblingFile (folder.getFileName() + sufixo);
    tmp.deleteRecursively();
    if (! tmp.createDirectory()) return nullptr;
    g->tmp = tmp;

    juce::Array<juce::var> list;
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
                o->setProperty ("arquivo", name);
                o->setProperty ("ini", laco.ini / fs);
                o->setProperty ("fim", (laco.ini + laco.vao) / fs);
                bool volta = true;
                for (auto* c : cs) if (c->janIni != laco.ini || c->janVao != laco.vao) volta = false;
                o->setProperty ("volta", volta);
                g->arquivos.push_back ({ tmp.getChildFile (name), std::move (cs) });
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
    if (auto* f = ficha.getDynamicObject()) for (auto& p : f->getProperties()) root->setProperty (p.name, p.value);      // id e hora: ver fichaDoLoop
    root->setProperty ("loop", juce::var (lp));
    root->setProperty ("faixas", list);
    root->setProperty ("extra", extra);
    g->root = juce::var (root);
    return g;
}

// grava mais um pedaço (até 8192 amostras de uma faixa); falso se deu erro
bool Groove::gravaPedaco (Gravador& g)
{
    auto& [arquivo, camadas] = g.arquivos[g.qual];
    if (g.writer == nullptr)
    {
        auto stream = std::unique_ptr<juce::OutputStream> (arquivo.createOutputStream());
        if (stream == nullptr) return false;
        juce::WavAudioFormat wav;
        // 32 bits: as camadas somadas podem passar do nível máximo de um arquivo de 24 bits
        g.writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (fs).withNumChannels (2).withBitsPerSample (32));
        if (g.writer == nullptr) return false;
        g.feito = 0;
    }

    const int n = juce::jmin (8192, g.laco.cheio - g.feito);
    g.buf.clear();
    for (auto* a : camadas)
        for (int i = 0; i < n; ++i)
        {
            g.buf.addSample (0, i, a->l (a->zero + g.feito + i));
            g.buf.addSample (1, i, a->r (a->zero + g.feito + i));
        }
    if (! g.writer->writeFromAudioSampleBuffer (g.buf, 0, n)) return false;
    g.feito += n;
    if (g.feito >= g.laco.cheio) { g.writer.reset(); ++g.qual; }
    return true;
}

// tudo gravado: a pasta nova entra no lugar da antiga
bool Groove::fechaGravador (Gravador& g)
{
    if (! g.tmp.getChildFile ("projeto.json").replaceWithText (juce::JSON::toString (g.root)))
        return false;

    // o loop antigo só é apagado depois que o novo estiver no lugar; se algo falhar, ele volta como estava
    const auto antigo = g.folder.getSiblingFile (g.folder.getFileName() + ".antigo").getNonexistentSibling();
    const bool tinha = g.folder.exists();
    if (tinha && ! g.folder.moveFileTo (antigo)) return false;
    if (! g.tmp.moveFileTo (g.folder))
    {
        if (tinha) antigo.moveFileTo (g.folder);
        return false;
    }
    if (tinha) antigo.deleteRecursively();
    return true;
}

bool Groove::saveProject (const juce::File& folder, const juce::var& faixas, const juce::var& extra, const juce::var& ficha)
{
    auto g = preparaGravador (folder, ".salvando", faixas, extra, ficha);
    if (g == nullptr) return false;
    while (g->qual < g->arquivos.size())
        if (! gravaPedaco (*g)) return false;
    return fechaGravador (*g);
}

// ---------- a sessão, guardada aos poucos (thread da tela) ----------
bool Groove::comecaGuardar (const juce::File& folder, const juce::var& faixas, const juce::var& extra, const juce::var& ficha)
{
    guardando = nullptr;
    if (ocupado() || laco.cheio <= 0) return false;
    guardando = preparaGravador (folder, ".guardando", faixas, extra, ficha);
    return guardando != nullptr;
}

// anda por até "ms" milissegundos. 0 = nada a fazer ou ainda gravando, 1 = terminou, −1 = parou (o loop mudou ou deu erro)
int Groove::guardaUmPouco (double ms)
{
    if (guardando == nullptr) return 0;
    auto& g = *guardando;
    auto parar = [this] { guardando = nullptr; return -1; };

    // o que está sendo gravado ainda é o que está tocando?
    if (ocupado() || ! g.laco.igual (laco)) return parar();
    for (size_t i = g.qual; i < g.arquivos.size(); ++i)
        for (auto* c : g.arquivos[i].second)
        {
            bool tem = false;
            for (auto& t : tracks) for (auto& x : t->camadas) if (x.get() == c) tem = true;
            if (! tem) return parar();
        }

    const double ate = juce::Time::getMillisecondCounterHiRes() + ms;
    while (g.qual < g.arquivos.size())
    {
        if (! gravaPedaco (g)) return parar();
        if (juce::Time::getMillisecondCounterHiRes() >= ate) return 0;
    }
    const bool ok = fechaGravador (g);
    guardando = nullptr;
    return ok ? 1 : -1;
}

// abre o loop salvo no lugar das faixas atuais; devolve a lista pra tela (so >= 0: lê o som só dessa faixa)
juce::var Groove::loadProject (const juce::File& folder, int firstId, int so)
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
juce::var Groove::carregaFaixa (int id, const juce::File& folder, int indice)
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

// a mesma camada num loop de outro tamanho: repete até preencher
std::unique_ptr<Groove::Audio> Groove::repetida (const Audio& c, const Laco& de, const Laco& para) const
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

void Groove::lerAntiga (Antiga& v, const juce::var& f) const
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
int Groove::tamanhoAntigo (const std::vector<Antiga>& vs)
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

std::unique_ptr<Groove::Audio> Groove::readWav (const juce::File& file, juce::AudioFormatManager& fm, int& total)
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
        for (int ch = 0; ch < 2; ++ch)
            if (! efx::tudoFinito (in.getReadPointer (ch), n))
                for (int i = 0; i < n; ++i) if (! std::isfinite (in.getSample (ch, i))) in.setSample (ch, i, 0.0f);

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
