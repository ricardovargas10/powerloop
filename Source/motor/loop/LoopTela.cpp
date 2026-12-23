#include "Loop.h"

// O que a tela recebe do Loop Station: estado das faixas e ondas.

juce::var Groove::describe() const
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
juce::var Groove::takePeaks()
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

// o trecho pedido pelo zoom em 1200 barras, olhando amostra por amostra quando está bem perto
juce::var Groove::detalheDe (const Track& t, const std::vector<const Audio*>& cs, int cheio) const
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
