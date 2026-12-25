#pragma once
#include "../motor/loop/Loop.h"
#include <functional>

// Teste interno do loop (--teste-som): um músico simulado toca junto com o que ouve, com o atraso da placa nos dois sentidos.
// Tempo "real" t: o que sai no índice i é ouvido em i + saida; o que é tocado em t chega no índice t + entrada.
struct TesteLoop
{
    static constexpr int bloco = 480, saida = 480, entrada = 480;
    static constexpr double fs = 48000.0, folga = 0.012;   // o loop começa um pouco antes da primeira nota

    struct Nota { double t; double hz; };                 // nota curta (40 ms) tocada no segundo t

    std::unique_ptr<Groove> g = std::make_unique<Groove>();
    int64_t agora = 0;                                    // índice do próximo bloco
    std::vector<Nota> notas;
    std::function<float (double)> continuo;               // som sustentado, por tempo real
    std::vector<float> ouvido;                            // saída sem o som ao vivo
    juce::String log;
    int falhas = 0;

    TesteLoop() { g->prepare (fs, saida + entrada, saida); }

    static float som (const Nota& n, double t)
    {
        const double d = t - n.t;
        if (d < 0 || d >= 0.04) return 0.0f;
        return (float) (0.5 * std::sin (juce::MathConstants<double>::twoPi * n.hz * d) * juce::jmin (1.0, (0.04 - d) / 0.01));
    }

    float vivo (int64_t i) const
    {
        const double t = (double) (i - entrada) / fs;
        float x = continuo ? continuo (t) : 0.0f;
        for (auto& n : notas) x += som (n, t);
        return x;
    }

    double tempo() const { return (double) agora / fs; }   // tempo real do fim do último bloco

    void ate (double t)
    {
        juce::AudioBuffer<float> io (2, bloco);
        while ((double) agora / fs < t - 1.0e-9)
        {
            std::vector<float> seco ((size_t) bloco);
            for (int i = 0; i < bloco; ++i) { seco[(size_t) i] = vivo (agora + i); io.setSample (0, i, seco[(size_t) i]); io.setSample (1, i, seco[(size_t) i]); }
            g->service();
            g->process (io.getWritePointer (0), io.getWritePointer (1), nullptr, nullptr, bloco);
            for (int i = 0; i < bloco; ++i) ouvido.push_back (io.getSample (0, i) - seco[(size_t) i]);
            agora += bloco;
        }
    }

    // quando cada nota começa a ser ouvida, entre t0 e t1 (energia em volta de uma frequência)
    juce::Array<double> ouve (double t0, double t1, double hz) const
    {
        juce::Array<double> r;
        const int jan = 240;                               // 5 ms
        bool dentro = false; int quieto = 0;
        for (int64_t i = (int64_t) (t0 * fs) - saida; i + jan < (int64_t) (t1 * fs) - saida; i += 24)
        {
            if (i < 0 || i + jan >= (int64_t) ouvido.size()) continue;
            double a = 0, b = 0;
            for (int k = 0; k < jan; ++k)
            {
                const double f = juce::MathConstants<double>::twoPi * hz * k / fs;
                a += ouvido[(size_t) (i + k)] * std::cos (f); b += ouvido[(size_t) (i + k)] * std::sin (f);
            }
            const bool tem = std::sqrt (a * a + b * b) * 2.0 / jan > 0.2;
            if (tem && ! dentro) { r.add ((double) (i + saida + jan / 2) / fs); dentro = true; }
            quieto = tem ? 0 : quieto + 1;
            if (dentro && quieto > 20) dentro = false;
        }
        return r;
    }

    void confere (const juce::String& nome, bool ok, const juce::String& obs = {})
    {
        log << (ok ? "ok     " : "FALHOU ") << nome << (obs.isNotEmpty() ? "  [" + obs + "]" : juce::String()) << "\n";
        if (! ok) ++falhas;
    }

    void espera (const juce::String& nome, const juce::Array<double>& tem, std::initializer_list<double> quer, double tol = 0.003)
    {
        juce::String obs;
        bool ok = tem.size() == (int) quer.size();
        int i = 0;
        for (double q : quer) { if (i < tem.size() && std::abs (tem[i] - q) > tol) ok = false; ++i; }
        for (double x : tem) obs << juce::String (x, 3) << " ";
        obs << "| esperado ";
        for (double q : quer) obs << juce::String (q, 3) << " ";
        confere (nome, ok, obs);
    }

    double zeroIni = 0, zeroTotal = 1, zeroFim = 1;       // régua do loop, em segundos da gravação inteira

    // o que a tela recebe de uma faixa
    juce::var ondas (int id)
    {
        g->pedirDetalhe (id, 0, 1);
        const auto lista = g->takePeaks();
        for (int i = 0; i < lista.size(); ++i) if ((int) lista[i]["id"] == id) return lista[i];
        return {};
    }

    double dur() const { return (double) g->describe()["dur"]; }
    double pos() const { return (double) g->describe()["pos"]; }
    juce::String estado (int i) const { return g->describe()["faixas"][i]["estado"].toString(); }

    // primeira gravação: silêncio, 4 notas (uma por segundo) a partir de t0, Rec 4 s depois da primeira
    void base (double t0)
    {
        ate (t0 - 0.8);
        g->pressRec (1);
        for (int k = 0; k < 4; ++k) notas.push_back ({ t0 + k, 500 });
        ate (t0 + 4.0);
        g->pressRec (1);
    }

    // abre os loops salvos por versões anteriores e toca duas voltas: tamanho, faixas e som precisam ser sempre os mesmos
    static juce::String abrirAntigos (const juce::File& pasta)
    {
        juce::String txt;
        auto dirs = pasta.findChildFiles (juce::File::findDirectories, false);
        dirs.sort();
        for (auto& d : dirs)
        {
            TesteLoop t;
            const auto r = t.g->loadProject (d, 10);
            txt << d.getFileName() << ": ";
            if (! r.isObject()) { txt << "NAO ABRIU\n"; continue; }
            txt << "loop " << juce::String (t.dur(), 4) << " s, faixas";
            for (int i = 0; i < r["faixas"].size(); ++i)
                txt << " [" << r["faixas"][i]["nome"].toString() << " " << t.estado (i) << " vol " << r["faixas"][i]["vol"].toString()
                    << (((bool) r["faixas"][i]["mudo"]) ? " mudo" : "") << " inst " << r["faixas"][i]["instrumento"].toString() << "]";
            t.g->playAll();
            t.ate (t.dur() * 2.0 + 0.1);
            float pico = 0;
            uint64_t soma = 1469598103934665603ull;       // FNV-1a do som em 16 bits
            for (auto x : t.ouvido)
            {
                pico = juce::jmax (pico, std::abs (x));
                soma = (soma ^ (uint16_t) (int16_t) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, x) * 32767.0f)) * 1099511628211ull;
            }
            txt << " | pico " << juce::String (pico, 3) << " som " << juce::String::toHexString ((juce::int64) soma) << "\n";
        }
        return txt;
    }

    static juce::String rodar (const juce::File& pasta)
    {
        juce::String tudo;
        int falhas = 0;
        auto fecha = [&] (TesteLoop& t, const char* titulo) { tudo << titulo << "\n" << t.log << "\n"; falhas += t.falhas; };

        {
            TesteLoop t;
            for (int i = 1; i <= 4; ++i) t.g->addTrack (i);
            t.ate (0.2);
            t.g->pressRec (1); t.ate (0.4);
            t.confere ("Rec sem som: aguardando", t.estado (0) == "aguardando", t.estado (0));
            t.g->pressRec (1);
            t.confere ("Rec de novo sem ter tocado: faixa vazia", t.estado (0) == "vazia" && t.dur() == 0.0);

            t.base (2.0);          // loop de 2,0 a 6,0
            t.confere ("tamanho do loop = 4 s", std::abs (t.dur() - 4.0) < 0.001, juce::String (t.dur(), 5));
            t.ate (14.5);
            t.espera ("base repete no tempo", t.ouve (6.5, 14.4, 500), { 7, 8, 9, 10, 11, 12, 13, 14 });

            // faixa 2: Rec cedo, silêncio, nota no ponto 2,5 s do loop (a "casa 11")
            t.ate (14.6); t.g->pressRec (2);
            t.notas.push_back ({ 16.5, 1500 });
            t.ate (17.0); t.confere ("faixa 2 gravando com a base tocando", t.estado (1) == "gravando" && t.estado (0) == "tocando");
            t.g->pressRec (2);
            t.ate (30.0);
            t.espera ("faixa 2 volta sempre no mesmo ponto", t.ouve (17.0, 30.0, 1500), { 20.5, 24.5, 28.5 });
            t.confere ("tamanho do loop nao mudou", std::abs (t.dur() - 4.0) < 0.001);

            // camada na faixa 2, passando do fim do loop: 3 voltas
            t.ate (31.0); t.g->pressRec (2);        // ponto 1,0 do loop (30,0 = começo)
            t.notas.push_back ({ 31.5, 2500 });     // volta 1: ponto 1,5
            t.notas.push_back ({ 35.2, 2500 });     // volta 2: ponto 1,2
            t.notas.push_back ({ 38.8, 2500 });     // volta 2 (antes de fechar em 39): ponto 0,8
            t.notas.push_back ({ 39.7, 2500 });     // volta 3: ponto 1,7
            t.ate (40.0); t.g->pressRec (2);
            t.ate (46.0);
            t.espera ("ja ouve a volta anterior enquanto grava", t.ouve (35.0, 36.0, 2500), { 35.5 });
            t.espera ("3 voltas somadas", t.ouve (42.0, 46.0, 2500), { 42.8, 43.2, 43.5, 43.7 });
            t.espera ("a camada antiga continua", t.ouve (42.0, 46.0, 1500), { 44.5 });
            t.g->undo(); t.ate (50.0);
            t.espera ("Desfazer tira so a ultima volta", t.ouve (46.0, 50.0, 2500), { 46.8, 47.2, 47.5 });
            t.g->undo(); t.g->undo(); t.ate (54.0);
            t.confere ("Desfazer mais duas: some tudo da segunda gravacao", t.ouve (50.1, 54.0, 2500).isEmpty());
            t.espera ("e a primeira camada fica", t.ouve (50.0, 54.0, 1500), { 52.5 });

            // marcador
            t.g->setPosicao (0.5); t.ate (54.02);      // tocando, vai para 2,0 s do loop
            t.confere ("marcador tocando: pula", std::abs (t.pos() * 4.0 - 2.02) < 0.012, juce::String (t.pos() * 4.0, 3));
            const double zero = t.tempo() - t.pos() * 4.0 + saida / fs + folga;
            t.ate (zero + 4.0);
            t.espera ("base e faixa 2 pulam juntas (faixa 2)", t.ouve (54.1, zero + 4.0, 1500), { zero + 2.5 });
            t.espera ("base e faixa 2 pulam juntas (base)", t.ouve (54.1, zero + 4.0, 500), { zero + 3.0 });

            // parar e tocar
            t.g->stopAll(); t.ate (t.tempo() + 1.0);
            t.confere ("parado, no inicio", t.pos() == 0.0 && t.estado (0) == "parada" && ! (bool) t.g->describe()["tocando"]);
            t.g->playAll(); double z = t.tempo() + saida / fs + folga; t.ate (t.tempo() + 4.0);
            t.espera ("Tocar comeca do inicio, todas juntas", t.ouve (z + 0.1, z + 3.9, 1500), { z + 2.5 });
            t.g->stopAll(); t.ate (t.tempo() + 0.5);
            t.g->setPosicao (0.6); t.confere ("parado: marcador fica em 0,6", std::abs (t.pos() - 0.6) < 0.001);
            t.g->playAll(); z = t.tempo() + saida / fs + folga - 2.4; t.ate (t.tempo() + 1.0);
            t.espera ("Tocar comeca do marcador", t.ouve (z + 2.4, z + 3.3, 1500), { z + 2.5 });

            // mudo, apagar
            t.g->setMuted (2, true); t.ate (t.tempo() + 0.3); double a0 = t.tempo(); t.ate (a0 + 4.0);
            t.confere ("Mudo", t.ouve (a0, a0 + 4.0, 1500).isEmpty() && t.ouve (a0, a0 + 4.0, 500).size() == 4);
            t.g->setMuted (2, false);
            t.g->clearTrack (2); t.confere ("Apagar", t.estado (1) == "vazia" && t.estado (0) == "tocando");
            t.g->undo(); t.confere ("Desfazer o Apagar", t.estado (1) == "tocando");

            // aparar: o trecho sai do loop, em todas as faixas (base em 0, 1, 2, 3 s; faixa 2 em 2,5 s)
            auto regua = [&t] (std::initializer_list<std::pair<double, double>> s)
            {
                juce::Array<juce::var> r;
                for (auto& x : s) r.add (juce::Array<juce::var> { (t.zeroIni + x.first) / t.zeroTotal, (t.zeroIni + x.second) / t.zeroTotal });
                return juce::var (r);
            };
            { const auto o = t.ondas (1); t.zeroTotal = o["total"]; t.zeroIni = (double) o["ini"] * t.zeroTotal; t.zeroFim = o["fim"]; }
            const double i01 = t.zeroIni / t.zeroTotal;
            auto toca = [&t] { t.g->stopAll(); t.ate (t.tempo() + 0.3); t.g->playAll(); return t.tempo() + saida / fs + folga; };
            t.confere ("Aparar 0,5 s", t.g->setCorte (i01, t.zeroFim, regua ({ { 1.25, 1.75 } })) && std::abs (t.dur() - 3.5) < 0.001, juce::String (t.dur(), 4));
            z = toca(); t.ate (z + 7.2);
            t.espera ("o trecho sai e o resto se junta (base)", t.ouve (z - 0.1, z + 6.9, 500), { z, z + 1, z + 1.5, z + 2.5, z + 3.5, z + 4.5, z + 5, z + 6 });
            t.espera ("a faixa 2 acompanha", t.ouve (z - 0.1, z + 6.9, 1500), { z + 2, z + 5.5 });
            t.confere ("Automatico mantem o que foi aparado", t.g->autoCorte() && std::abs (t.dur() - 3.5) < 0.001);
            t.confere ("tela recebe a regiao nas duas faixas", t.ondas (1)["aparos"].size() == 1 && t.ondas (2)["aparos"].size() == 1);

            // gravar por cima do loop aparado, salvar, abrir e restaurar o trecho
            t.g->pressRec (3); a0 = t.tempo(); t.notas.push_back ({ z + 10.5 + 0.3, 2500 }); t.notas.push_back ({ z + 10.5 + 2.2, 2500 }); t.ate (z + 13.5); t.g->pressRec (3); t.ate (z + 21.0);
            t.espera ("camada no loop aparado volta no ponto certo", t.ouve (z + 14.0, z + 20.9, 2500), { z + 14.3, z + 16.2, z + 17.8, z + 19.7 });
            {
                juce::Array<juce::var> f3;
                for (int i = 1; i <= 3; ++i) { auto* f = new juce::DynamicObject(); f->setProperty ("id", i); f->setProperty ("nome", "F" + juce::String (i)); f->setProperty ("vol", 80); f->setProperty ("mudo", false); f3.add (juce::var (f)); }
                const auto pa = pasta.getChildFile ("loop-aparado");
                t.confere ("salvou aparado", t.g->saveProject (pa, f3, {}));
                TesteLoop u; u.g->loadProject (pa, 10); const double w = saida / fs + folga;
                u.confere ("abre com 3,5 s", std::abs (u.dur() - 3.5) < 0.001, juce::String (u.dur(), 4));
                u.g->playAll(); u.ate (3.6);
                u.espera ("base", u.ouve (0, 3.4, 500), { w, w + 1, w + 1.5, w + 2.5 });
                u.espera ("camada", u.ouve (0, 3.4, 2500), { w + 0.3, w + 2.2 });
                fecha (u, "SALVAR E ABRIR APARADO");

                // menu de faixas gravadas
                TesteLoop v; for (int i = 1; i <= 3; ++i) v.g->addTrack (i);
                auto r = v.g->carregaFaixa (2, pa, 0);
                v.confere ("faixa gravada sem loop: define o tamanho", r["nome"].toString() == "F1" && std::abs (v.dur() - 3.5) < 0.001 && v.estado (1) == "parada", r["nome"].toString() + " " + juce::String (v.dur(), 4));
                v.g->carregaFaixa (3, pa, 2); v.g->playAll(); v.ate (3.6);
                v.espera ("as duas juntas, no ponto (base)", v.ouve (0, 3.4, 500), { w, w + 1, w + 1.5, w + 2.5 });
                v.espera ("as duas juntas, no ponto (camada)", v.ouve (0, 3.4, 2500), { w + 0.3, w + 2.2 });
                v.confere ("faixa ocupada nao recebe outra", ! v.g->carregaFaixa (3, pa, 1).isObject());
                v.confere ("gravacao que nao existe", ! v.g->carregaFaixa (1, pa, 7).isObject() && ! v.g->carregaFaixa (1, pasta.getChildFile ("nao-existe"), 0).isObject());
                v.g->undo(); v.confere ("Desfazer tira a faixa trazida", v.estado (2) == "vazia" && v.estado (1) == "tocando");
                fecha (v, "FAIXAS GRAVADAS");

                TesteLoop x; for (int i = 1; i <= 2; ++i) x.g->addTrack (i);      // loop de 8 s: a gravação de 3,5 s se repete
                x.ate (1.2); x.g->pressRec (1); x.notas = { { 2.0, 1500 }, { 9.0, 1500 } }; x.ate (10.0); x.g->pressRec (1);
                x.confere ("loop de outro tamanho", x.g->carregaFaixa (2, pa, 2).isObject() && std::abs (x.dur() - 8.0) < 0.001, juce::String (x.dur(), 4));
                x.ate (18.0);
                x.espera ("repete ate preencher", x.ouve (10.0, 17.95, 2500), { 10.3, 12.2, 13.8, 15.7, 17.3 }, 0.015);
                x.g->pressRec (1); x.confere ("gravando: nao recebe", ! x.g->carregaFaixa (2, pa, 0).isObject());
                fecha (x, "FAIXA GRAVADA EM LOOP MAIOR");
            }
            t.confere ("Restaurar o trecho", t.g->setCorte (i01, t.zeroFim) && std::abs (t.dur() - 4.0) < 0.001);
            z = toca(); t.ate (z + 4.2);
            t.espera ("volta como era (base)", t.ouve (z - 0.1, z + 3.9, 500), { z, z + 1, z + 2, z + 3 });
            t.espera ("volta como era (camada)", t.ouve (z - 0.1, z + 3.9, 2500), { z + 0.3, z + 2.7 });
            t.g->setCorte (i01, t.zeroFim, regua ({ { 0.02, 3.98 } }));
            t.confere ("aparar quase tudo: nao aceita", std::abs (t.dur() - 4.0) < 0.001, juce::String (t.dur(), 4));
            t.g->clearTrack (3);

            // chiado da entrada: nem grava, nem aparece na onda
            {
                juce::Random rnd (7);
                t.continuo = [&rnd] (double) { return rnd.nextFloat() * 0.0072f - 0.0036f; };
                t.g->pressRec (4); t.ate (t.tempo() + 2.0);
                double maior = 0; for (auto& x : *t.ondas (4)["picosRec"].getArray()) maior = juce::jmax (maior, (double) x);
                t.confere ("so chiado: onda vazia", maior == 0.0, juce::String (maior, 4));
                t.g->pressRec (4); t.confere ("so chiado: faixa continua vazia", t.estado (3) == "vazia", t.estado (3));
                t.continuo = nullptr; t.ate (t.tempo() + 0.2);
            }

            // salvar e abrir
            juce::Array<juce::var> fx;
            for (int i = 1; i <= 2; ++i) { auto* f = new juce::DynamicObject(); f->setProperty ("id", i); f->setProperty ("nome", "F"); f->setProperty ("vol", 80); f->setProperty ("mudo", false); fx.add (juce::var (f)); }
            const auto proj = pasta.getChildFile ("loop-teste");
            t.confere ("salvou", t.g->saveProject (proj, fx, {}));
            {
                TesteLoop u;
                u.confere ("abriu", u.g->loadProject (proj, 10).isObject());
                u.confere ("mesmo tamanho", std::abs (u.dur() - 4.0) < 0.001, juce::String (u.dur(), 5));
                u.g->playAll(); u.ate (4.2);
                u.espera ("faixa 2 no mesmo ponto", u.ouve (0.0, 4.0, 1500), { 2.51 + folga });
                u.espera ("base no mesmo ponto", u.ouve (0.0, 4.0, 500), { 0.01 + folga, 1.01 + folga, 2.01 + folga, 3.01 + folga });
                fecha (u, "SALVAR E ABRIR");
            }

            // guardar a sessão aos poucos: o mesmo resultado de salvar, e para se o loop mudar no meio
            {
                TesteLoop u;
                const auto aos = pasta.getChildFile ("loop-sessao");
                int passos = 0, r = 0;
                u.confere ("comecou", t.g->comecaGuardar (aos, fx, {}));
                while ((r = t.g->guardaUmPouco (0.0)) == 0 && passos < 10000) ++passos;
                bool iguais = r == 1;
                for (auto& f : proj.findChildFiles (juce::File::findFiles, false))
                    if (! f.hasIdenticalContentTo (aos.getChildFile (f.getFileName()))) iguais = false;
                u.confere ("igual ao loop salvo, em varios passos", iguais && passos > 20, juce::String (passos) + " passos");
                t.g->comecaGuardar (aos, fx, {}); t.g->guardaUmPouco (0.0); t.g->clearTrack (2);
                u.confere ("o loop mudou: para e nao estraga o que ja estava guardado", t.g->guardaUmPouco (0.0) == -1 && proj.getChildFile ("faixa-2.wav").hasIdenticalContentTo (aos.getChildFile ("faixa-2.wav")));
                t.g->undo();
                u.confere ("sem pasta de sobra", ! pasta.getChildFile ("loop-sessao.guardando").exists());
                fecha (u, "GUARDAR A SESSAO");
            }

            // salvar por cima com um arquivo da pasta em uso (antivírus, backup, player): o loop antigo não pode se perder
            {
                TesteLoop u;
                auto inteiro = [&proj]
                {
                    TesteLoop v; v.g->loadProject (proj, 10);
                    return std::abs (v.dur() - 4.0) < 0.001 && v.estado (0) == "parada" && v.estado (1) == "parada";
                };
                auto sobras = [&pasta] { int n = -1; for (auto& d : pasta.findChildFiles (juce::File::findDirectories, false)) n += d.getFileName().startsWith ("loop-teste"); return n; };
                {
                    juce::FileOutputStream emUso (proj.getChildFile ("faixa-2.wav"));
                    u.confere ("arquivo em uso", emUso.openedOk());
                    u.confere ("salvar por cima avisa que nao deu", ! t.g->saveProject (proj, fx, {}));
                }
                u.confere ("o loop antigo continua inteiro", inteiro());
                u.confere ("sem pastas de sobra", sobras() == 0, juce::String (sobras()));
                u.confere ("arquivo liberado: salva por cima", t.g->saveProject (proj, fx, {}) && inteiro());
                u.confere ("sem pastas de sobra depois de salvar", sobras() == 0, juce::String (sobras()));
                fecha (u, "SALVAR POR CIMA");
            }

            // cortar: vale para todas
            const auto ondas = t.ondas (1);
            const double ini = ondas["ini"], fim = ondas["fim"], total = ondas["total"];
            t.confere ("Cortar", t.g->setCorte (ini + 1.0 / total, fim)); t.confere ("loop de 3 s", std::abs (t.dur() - 3.0) < 0.001, juce::String (t.dur(), 4));
            t.g->stopAll(); t.ate (t.tempo() + 0.2); t.g->playAll(); z = t.tempo() + saida / fs + folga; t.ate (t.tempo() + 6.0);
            t.espera ("depois do corte, as duas faixas seguem juntas", t.ouve (z, z + 5.9, 1500), { z + 1.5, z + 4.5 });
            t.g->autoCorte(); t.confere ("volta ao tamanho da gravacao", std::abs (t.dur() - 4.0) < 0.001);

            // tudo apagado: tamanho livre
            t.g->clearTrack (1); t.g->clearTrack (2);
            t.confere ("tudo apagado: sem loop", t.dur() == 0.0);
            t.notas.clear();
            double b0 = std::ceil (t.tempo()) + 1.0;
            t.g->pressRec (3); t.notas = { { b0, 500 }, { b0 + 1, 500 } }; t.ate (b0 + 2.0); t.g->pressRec (3);
            t.confere ("nova gravacao define outro tamanho", std::abs (t.dur() - 2.0) < 0.001, juce::String (t.dur(), 4));

            // Rec em outra faixa encerra a primeira gravação e segue nela
            t.g->clearTrack (3); b0 = std::ceil (t.tempo()) + 1.0;
            t.g->pressRec (1); t.notas = { { b0, 500 }, { b0 + 1, 500 }, { b0 + 2.7, 1500 } }; t.ate (b0 + 2.0); t.g->pressRec (2);
            t.confere ("Rec na faixa 2 durante a primeira", t.estado (0) == "tocando" && t.estado (1) == "gravando" && std::abs (t.dur() - 2.0) < 0.001);
            t.confere ("gravando: marcador e corte travados", ! t.g->setCorte (0.2, 0.8));
            t.ate (b0 + 3.0); t.g->pressRec (2); t.ate (b0 + 6.0);
            t.espera ("e grava no ponto certo", t.ouve (b0 + 3.0, b0 + 6.0, 1500), { b0 + 4.7 });

            // Desfazer durante a gravação cancela só ela
            t.g->pressRec (2); t.notas.push_back ({ t.tempo() + 0.5, 2500 }); t.ate (t.tempo() + 0.8); t.g->undo(); a0 = t.tempo() + 0.1; t.ate (a0 + 2.0);
            t.confere ("Desfazer gravando: cancela", t.estado (1) == "tocando" && t.ouve (a0, a0 + 2.0, 2500).isEmpty() && t.ouve (a0, a0 + 2.0, 1500).size() == 1);

            // Rec com o loop parado: começa a tocar do marcador
            t.g->stopAll(); t.ate (t.tempo() + 0.3); t.g->pressRec (4); z = t.tempo() + saida / fs; t.notas.push_back ({ z + 0.5, 2500 }); t.ate (t.tempo() + 1.0);
            t.confere ("Rec com o loop parado: toca e grava", t.estado (0) == "tocando" && t.estado (3) == "gravando");
            t.g->pressRec (4); t.ate (z + 4.0);
            t.espera ("no ponto certo", t.ouve (z + 1.0, z + 4.0, 2500), { z + 2.5 });
            fecha (t, "LOOP");
        }

        // exportar: o arquivo é a volta do loop que se ouve, com corte, aparo, volumes e mudo
        {
            TesteLoop t; for (int i = 1; i <= 4; ++i) t.g->addTrack (i);
            t.base (2.0); t.ate (8.0);
            t.continuo = [] (double x) { return x > 8.2 && x < 16.0 ? (float) (0.3 * std::sin (juce::MathConstants<double>::twoPi * 220.7 * x)) : 0.0f; };
            t.g->pressRec (2); t.ate (13.0); t.g->pressRec (2); t.ate (16.0);          // mais de uma volta: duas camadas
            t.notas.push_back ({ 17.3, 1500 }); t.g->pressRec (3); t.ate (18.0); t.g->pressRec (3); t.ate (20.0);
            const auto o = t.ondas (1); const double tot = o["total"], a = (double) o["ini"] + 1.3137 / tot;
            juce::Array<juce::var> um; um.add (juce::Array<juce::var> { a, a + 0.6 / tot });
            t.confere ("cortar e aparar", t.g->setCorte (o["ini"], (double) o["fim"] - 0.4 / tot, juce::var (um)) && std::abs (t.dur() - 3.0) < 0.002, juce::String (t.dur(), 4));
            t.g->setTrackVolume (1, 60); t.g->setTrackVolume (2, 90); t.g->setMuted (3, true); t.ate (21.0);

            const auto lugar = pasta.getChildFile ("exportados");
            lugar.deleteRecursively(); lugar.createDirectory();
            juce::AudioFormatManager fm; fm.registerBasicFormats();
            const int len = (int) std::round (t.dur() * fs);
            auto abrir = [&fm] (const juce::File& f, int& bits)
            {
                juce::AudioBuffer<float> b;
                if (std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); r != nullptr)
                {
                    bits = r->sampleRate == fs && r->numChannels == 2 ? (int) r->bitsPerSample : 0;
                    b.setSize (2, (int) r->lengthInSamples);
                    r->read (&b, 0, b.getNumSamples(), 0, true, true);
                }
                return b;
            };
            // a segunda volta do que toca, comparada com o arquivo ponto a ponto (vezes, quando o arquivo foi abaixado)
            auto igualAoQueToca = [&] (const juce::AudioBuffer<float>& b, double vezes)
            {
                t.g->stopAll(); t.ate (t.tempo() + 0.2); t.g->playAll();
                const auto z = (size_t) t.agora + (size_t) len; t.ate (t.tempo() + 2.0 * t.dur() + 0.1);
                double pior = b.getNumSamples() == len ? 0 : 9;
                for (int i = 0; i < len && pior < 9; ++i) pior = juce::jmax (pior, std::abs (b.getSample (0, i) * vezes - t.ouvido[z + (size_t) i]));
                return pior;
            };
            int bits = 0;
            const auto mix = lugar.getChildFile ("Meu loop.wav");
            t.confere ("exportou", t.g->exporta (mix));
            const auto m = abrir (mix, bits);
            t.confere ("WAV estereo de 24 bits, com uma volta", bits == 24 && m.getNumSamples() == len, juce::String (bits) + " bits, " + juce::String (m.getNumSamples()) + " de " + juce::String (len));
            double pior = igualAoQueToca (m, 1.0);
            t.confere ("o arquivo e igual ao que toca", pior < 0.0005 && m.getMagnitude (0, len) > 0.3f, juce::String (pior, 6));

            juce::Array<juce::var> fx; int n = 0;
            for (auto* nome : { "Base", "Solo: 1/2", "Muda", "Sem som" }) { auto* f = new juce::DynamicObject(); f->setProperty ("id", ++n); f->setProperty ("nome", nome); fx.add (juce::var (f)); }
            const auto sep = lugar.getChildFile ("Meu loop");
            t.confere ("faixas separadas: so as gravadas", t.g->exportaFaixas (sep, fx) == 3 && sep.getNumberOfChildFiles (juce::File::findFiles) == 3 && sep.getChildFile ("3 - Muda.wav").existsAsFile());
            const auto s1 = abrir (sep.getChildFile ("1 - Base.wav"), bits), s2 = abrir (sep.getChildFile ("2 - Solo 12.wav"), bits), s3 = abrir (sep.getChildFile ("3 - Muda.wav"), bits);
            pior = s1.getNumSamples() == len && s2.getNumSamples() == len ? 0 : 9;
            for (int i = 0; i < len && pior < 9; ++i) pior = juce::jmax (pior, (double) std::abs (s1.getSample (1, i) + s2.getSample (1, i) - m.getSample (1, i)));
            t.confere ("juntas, dao a mesma mistura", pior < 1.0e-5, juce::String (pior, 7));
            t.confere ("a faixa muda vai com som", s3.getNumSamples() == len && s3.getMagnitude (0, len) > 0.3f);

            // acima do nível máximo do arquivo: abaixa tudo por igual, sem cortar o pico
            t.g->setTrackVolume (1, 160); t.ate (t.tempo() + 0.5);
            t.confere ("exportou por cima", t.g->exporta (mix));
            const auto alto = abrir (mix, bits); const float topo = alto.getMagnitude (0, alto.getNumSamples());
            const auto z = (size_t) t.agora; t.ate (t.tempo() + t.dur() + 0.1); float ouvido = 0; for (size_t i = z; i < t.ouvido.size(); ++i) ouvido = juce::jmax (ouvido, std::abs (t.ouvido[i]));
            pior = igualAoQueToca (alto, ouvido / topo);
            t.confere ("pico alto: mesmo som, dentro do limite", topo < 0.9901f && ouvido > 1.2f && pior < 0.002, juce::String (topo, 4) + " de " + juce::String (ouvido, 4) + ", diferenca " + juce::String (pior, 5));

            // arquivo em uso por outro programa: avisa, sem estragar nem deixar sobras
            {
                juce::FileOutputStream emUso (mix);
                t.confere ("arquivo em uso: nao exporta", emUso.openedOk() && ! t.g->exporta (mix));
            }
            t.confere ("o arquivo antigo continua inteiro, sem sobras", abrir (mix, bits).getNumSamples() == len && lugar.getNumberOfChildFiles (juce::File::findFiles) == 1);
            t.g->pressRec (4); t.confere ("gravando: nao exporta", ! t.g->exporta (lugar.getChildFile ("x.wav")) && t.g->exportaFaixas (lugar.getChildFile ("x"), fx) == 0 && ! lugar.getChildFile ("x").exists());
            t.continuo = nullptr; t.g->undo(); t.g->reset(); t.confere ("sem loop: nao exporta", ! t.g->exporta (lugar.getChildFile ("x.wav")));
            fecha (t, "EXPORTAR");
        }

        // emenda: som sustentado (período cabe certo no loop) não pode estalar, nem com 2 voltas e Desfazer
        {
            TesteLoop t; t.g->addTrack (1); t.g->addTrack (2);
            auto pulo = [&t] (double t0, double t1) { float m = 0; for (size_t i = (size_t) (t0 * fs); i < (size_t) (t1 * fs) && i + 1 < t.ouvido.size(); ++i) m = juce::jmax (m, std::abs (t.ouvido[i + 1] - t.ouvido[i])); return m; };
            const float normal = (float) (0.4 * juce::MathConstants<double>::twoPi * 200 / fs);
            t.continuo = [] (double x) { return x < 1.0 ? 0.0f : (float) (0.4 * std::sin (juce::MathConstants<double>::twoPi * 200 * x)); };
            t.ate (0.5); t.g->pressRec (1); t.ate (3.0); t.g->pressRec (1); t.continuo = [] (double x) { return x < 3.05 ? (float) (0.4 * std::sin (juce::MathConstants<double>::twoPi * 200 * x)) : 0.0f; };
            t.ate (9.0);
            const float p1 = pulo (3.1, 8.9);
            t.confere ("emenda da primeira gravacao sem estalo", p1 < normal * 1.6f, "maior salto " + juce::String (p1 / normal, 2) + "x o do som normal");
            t.g->setMuted (1, true); t.ate (9.5);
            t.continuo = [] (double x) { return x < 15.2 ? (float) (0.4 * std::sin (juce::MathConstants<double>::twoPi * 200 * x) * juce::jlimit (0.0, 1.0, (x - 9.5) * 50)) : 0.0f; };
            t.g->pressRec (2); t.ate (14.4); t.g->pressRec (2); t.ate (16.0);
            const float p2 = pulo (14.6, 16.0); t.ate (20.0); t.g->undo(); t.ate (24.0);
            const float p3 = pulo (20.1, 23.9);
            t.confere ("camadas de 3 voltas sem estalo", p2 < normal * 3 * 1.6f, juce::String (p2 / normal, 2) + "x");
            t.confere ("depois do Desfazer sem estalo", p3 < normal * 2 * 1.6f, juce::String (p3 / normal, 2) + "x");

            // aparado num ponto qualquer da onda, com uma camada antiga e outra gravada depois, e com o trecho de volta
            const auto o = t.ondas (1); const double tot = o["total"], a = (double) o["ini"] + 0.7013 / tot, b = a + 0.3337 / tot;
            juce::Array<juce::var> um; um.add (juce::Array<juce::var> { a, b });
            t.g->setMuted (1, false); t.ate (24.5);
            t.g->setCorte (o["ini"], o["fim"], juce::var (um)); t.ate (25.0); t.ate (30.0);
            const float p4 = pulo (25.1, 29.9);
            t.confere ("loop aparado sem estalo", p4 < normal * 3 * 1.6f, juce::String (p4 / normal, 2) + "x");
            t.g->setMuted (1, true); t.g->clearTrack (2); t.ate (30.5);
            const double h = 1.0 / t.dur() * std::round (200 * t.dur());         // cabe certo no loop aparado
            t.continuo = [h] (double x) { return x < 36.2 ? (float) (0.4 * std::sin (juce::MathConstants<double>::twoPi * h * x) * juce::jlimit (0.0, 1.0, (x - 30.5) * 50)) : 0.0f; };
            t.g->pressRec (2); t.ate (30.5 + 1.0 + t.dur()); t.g->pressRec (2); t.ate (36.5); t.ate (41.0);
            const float p5 = pulo (36.6, 40.9);
            t.confere ("camada gravada no loop aparado sem estalo", p5 < normal * 2 * 1.6f, juce::String (p5 / normal, 2) + "x");
            t.g->setCorte (o["ini"], o["fim"]); t.ate (41.5); t.ate (46.0);
            const float p6 = pulo (41.6, 45.9);
            t.confere ("trecho restaurado sem estalo", p6 < normal * 2 * 1.6f, juce::String (p6 / normal, 2) + "x");
            fecha (t, "EMENDAS");
        }

        // placa que informa menos atraso do que tem (fone sem fio): sem ajuste, a camada entra atrasada; com ele, no ponto
        {
            auto gravar = [] (int ajuste)
            {
                TesteLoop t; t.g->addTrack (1); t.g->addTrack (2);
                t.g->prepare (fs, 600, 120);                             // na verdade são 960 no total, 480 na saída
                t.g->setLatency (600 + ajuste, 120 + ajuste);
                t.base (2.0); t.ate (8.0); t.g->pressRec (2);
                t.notas.push_back ({ 9.5, 1500 }); t.ate (10.0); t.g->pressRec (2); t.ate (16.0);
                const auto volta = t.ouve (10.5, 16.0, 1500);             // tocada em 9,5: em um loop de 4 s, volta em 13,5
                return volta.isEmpty() ? 99.0 : volta[0] - 13.5;
            };
            TesteLoop t;
            const double sem = gravar (0), com = gravar (360);
            t.confere ("sem ajuste: a camada atrasa 7,5 ms", std::abs (sem - 0.0075) < 0.0015, juce::String (sem, 4));
            t.confere ("com ajuste: no ponto", std::abs (com) < 0.0015, juce::String (com, 4));
            fecha (t, "SINCRONIA");
        }

        // bateria junto com o loop, duração em compassos e andamento do loop (120 bpm: compasso de 2 s)
        {
            auto bumbos = [] (const TesteLoop& t, double t0, double t1)
            {
                juce::Array<double> r; double quieto = -1;
                for (auto i = (int64_t) (t0 * fs) - saida; i < (int64_t) (t1 * fs) - saida && i < (int64_t) t.ouvido.size(); ++i)
                {
                    const double q = (double) (i + saida) / fs;
                    if (std::abs (t.ouvido[(size_t) i]) > 0.12f) { if (q - quieto > 0.25) r.add (q); quieto = q; }
                }
                return r;
            };
            for (double sobra : { 0.05, -0.05 })      // fechou o loop 50 ms depois e 50 ms antes do compasso
            {
                TesteLoop t; t.g->addTrack (1); t.g->setBpm (120); t.g->setPattern (0, 1); t.g->setMuted (1, true);
                t.ate (0.5); t.g->setDrums (true); t.g->pressRec (1);
                t.notas = { { 1.0, 1500 }, { 3.0, 1500 } };
                t.ate (5.0 + sobra); t.g->pressRec (1); t.ate (30.0);
                const double d = t.dur(); juce::Array<double> quer; int k = 0;
                while (0.988 + ++k * d < 22) {}
                for (; 0.988 + k * d < 29; ++k) { quer.add (0.988 + k * d); if (0.988 + k * d + 2 < 29.5) quer.add (0.988 + k * d + 2); }
                const auto tem = bumbos (t, quer[0] - 0.02, quer.getLast() + 0.02);
                bool ok = tem.size() == quer.size(); for (int i = 0; ok && i < quer.size(); ++i) ok = std::abs (tem[i] - quer[i]) < 0.004;
                juce::String s; for (auto x : tem) s << juce::String (x, 3) << " "; s << "/ "; for (auto x : quer) s << juce::String (x, 3) << " ";
                t.confere ("bateria no 1 de cada volta, sem 1 repetido", ok, s);
                const double b = t.g->andamentoDoLoop(); t.confere ("andamento do loop", std::abs (b - 2 * 4 * 60 / d) < 0.01, juce::String (b, 3));
                t.g->setBpm ((float) b); t.confere ("no andamento do loop, sem sobra", std::abs (t.g->andamentoDoLoop() - (float) b) < 0.01f);
                fecha (t, sobra > 0 ? "BATERIA E LOOP LONGO" : "BATERIA E LOOP CURTO");
            }
            TesteLoop t; t.g->addTrack (1); t.g->addTrack (2); t.g->setBpm (120); t.g->setCompassos (2);
            t.ate (0.5); t.g->pressRec (1); t.notas = { { 1.0, 1500 }, { 2.0, 1500 }, { 4.0, 1500 } };
            t.ate (4.7); t.confere ("antes do fim, grava", t.estado (0) == "gravando");
            t.ate (13.0); t.confere ("dois compassos: fecha sozinho com 4 s", std::abs (t.dur() - 4.0) < 0.0005 && t.estado (0) == "tocando", juce::String (t.dur(), 5) + " " + t.estado (0));
            t.espera ("a primeira volta ja comeca inteira", t.ouve (4.9, 12.5, 1500), { 5.0, 6.0, 8.0, 9.0, 10.0, 12.0 });
            t.g->pressRec (2); t.ate (22.0); t.confere ("as outras faixas nao param sozinhas", t.estado (1) == "gravando");
            fecha (t, "DURACAO");

            TesteLoop c; c.g->addTrack (1); c.g->setBpm (120); c.g->setCompassos (1); c.g->setCountIn (true);
            c.ate (1.0); c.g->pressRec (1); const double um = 3.0 + saida / fs; c.notas = { { um + 0.5, 1500 } };
            c.ate (um + 6.0); c.confere ("com contagem: um compasso", std::abs (c.dur() - 2.0) < 0.0005, juce::String (c.dur(), 5));
            c.espera ("no tempo", c.ouve (um + 2.1, um + 5.9, 1500), { um + 2.5, um + 4.5 });
            fecha (c, "DURACAO COM CONTAGEM");
        }

        // contagem e metrônomo (120 bpm)
        {
            TesteLoop t; t.g->addTrack (1); t.g->addTrack (2); t.g->setBpm (120); t.g->setCountIn (true);
            t.ate (1.0); t.g->pressRec (1); t.confere ("contagem", t.estado (0) == "contagem");
            const double um = 1.0 + 2.0 + saida / fs;                 // quando o 1 depois da contagem é ouvido
            t.notas = { { um + 0.5, 1500 }, { um + 1.5, 1500 } };     // pausa no primeiro tempo
            t.ate (um + 2.0);  t.g->pressRec (1);
            t.confere ("com contagem, a pausa do comeco conta: 2 s", std::abs (t.dur() - 2.0) < 0.001, juce::String (t.dur(), 5));
            t.ate (um + 8.0);
            t.espera ("no tempo", t.ouve (um + 2.1, um + 6.0, 1500), { um + 2.5, um + 3.5, um + 4.5, um + 5.5 });
            t.g->pressRec (2); t.confere ("loop tocando: grava sem contagem", t.estado (1) == "gravando");
            t.g->undo();
            fecha (t, "CONTAGEM");

            TesteLoop m; m.g->addTrack (1); m.g->setBpm (120); m.g->setMetronomo (true);
            m.ate (0.3); m.g->pressRec (1);
            m.notas = { { 1.3 + saida / fs, 200 } };                  // primeira nota em cima de um clique
            m.ate (1.4); auto d = m.g->describe();
            m.confere ("primeira nota = compasso 1, tempo 1", (int) d["compasso"] == 1 && (int) d["batida"] == 1, d["compasso"].toString() + "." + d["batida"].toString());
            m.ate (1.9); d = m.g->describe(); m.confere ("meio segundo depois = tempo 2", (int) d["batida"] == 2, d["batida"].toString());
            m.ate (3.31); m.g->pressRec (1);
            m.g->setMetronomo (false); m.ate (3.5); m.ate (7.5);
            float pico = 0; for (size_t i = (size_t) (3.6 * fs); i < (size_t) (5.2 * fs); ++i) pico = juce::jmax (pico, std::abs (m.ouvido[i]));
            m.confere ("o clique nao e gravado", pico < 0.01f, juce::String (pico, 4));
            m.g->setMetronomo (true); m.ate (11.6);
            // volume próprio: 0 silencia, 80 é o nível de sempre e não mexe na bateria
            auto maior = [&m] (double t0, double t1) { float x = 0; for (auto i = (size_t) (t0 * fs); i < (size_t) (t1 * fs) && i < m.ouvido.size(); ++i) x = juce::jmax (x, std::abs (m.ouvido[i])); return x; };
            m.g->setMuted (1, true); m.ate (13.0); m.ate (15.0); const float normal = maior (13.0, 14.9);
            m.g->setMetronomoVolume (0); m.ate (15.5); m.ate (17.5); const float zero = maior (15.6, 17.4);
            m.g->setMetronomoVolume (40); m.ate (18.0); m.ate (20.0); const float meio = maior (18.1, 19.9);
            m.g->setMetronomoVolume (80); m.ate (20.5); m.ate (22.5); const float volta = maior (20.6, 22.4);
            m.confere ("volume do metronomo", normal > 0.3f && zero < 1.0e-4f && std::abs (meio / normal - 0.25f) < 0.01f && std::abs (volta - normal) < 0.002f,
                       juce::String (normal, 4) + " " + juce::String (zero, 4) + " " + juce::String (meio, 4) + " " + juce::String (volta, 4));
            fecha (m, "METRONOMO");
        }

        tudo << (falhas == 0 ? "TUDO CERTO" : "FALHAS: " + juce::String (falhas)) << "\n";
        return tudo;
    }
};
