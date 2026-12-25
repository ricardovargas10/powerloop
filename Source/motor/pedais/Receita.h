#pragma once

#include "../Base.h"
#include "Phaser.h"
#include "Flanger.h"
#include "Chorus.h"
#include "Tremolo.h"
#include "Eco.h"

namespace efx
{
    // Pedal de receita: o som vem descrito em um texto (JSON) da tela ou de um plugin, sem código novo no programa.
    //   { "tipo": "drive", ... }                              antes do amplificador
    //   { "tipo": "chorus" | "phaser" | "flanger" | "tremolo" | "eco", "faixas": { "vel": [10, 60], ... } }   depois dele
    // Tudo passa por limites: uma receita errada soa diferente, mas nunca trava nem estoura o volume.

    // Boost, overdrive, distorção e fuzz: filtro de entrada, realce antes do corte, um ou dois cortes, mistura com o som limpo e equalização.
    struct Drive
    {
        struct Ajuste
        {
            float grave = 100;                                   // corta abaixo disso antes da distorção (Hz)
            float preF = 800, preQ = 0.7f, preDb = 0;            // realce antes: o que distorce primeiro
            float ganhoMin = 0, ganhoMax = 30;                   // dB
            float bias = 0, limpo = 0;                           // assimetria do corte; quanto do som direto fica junto (0 a 1)
            float posF = 700, posQ = 0.7f, posDb = 0;            // realce depois
            float corpoDb = 0, brilhoDb = 0;                     // graves e agudos, depois
            float tomMin = 2000, tomMax = 8000;                  // onde o Tom corta os agudos (Hz)
            float saida = 0;                                     // dB fixos no fim: distorção forte soa mais alta que o som limpo
            float desconto = 4;                                  // dB a menos com o ganho no máximo: mais ganho soa mais alto
            int curva = 0, estagios = 1;                         // 0 válvula, 1 diodo, 2 aberta, 3 fuzz, 4 sem corte
        };

        Ajuste r;
        Biquad hp, pre, dc, entre, pos, corpo, brilho, lp, lp2;
        float g = 1, norma = 1, vol = 1;

        void limpar() { for (auto* b : { &hp, &pre, &dc, &entre, &pos, &corpo, &brilho, &lp, &lp2 }) b->reset(); }

        float corta (float x) const noexcept
        {
            switch (r.curva)
            {
                case 0:  return softClip (x, r.bias);
                case 1:  return x > 0 ? std::tanh (x) : std::tanh (x * 0.82f) / 0.82f;
                case 2:  { const float a = std::abs (x); return x / std::cbrt (1.0f + a * a * a); }
                case 3:  return juce::jlimit (-1.0f, 0.86f, x * 1.4f + r.bias);
                default: return x;
            }
        }

        void ajustar (double fs, float ganho, float tom, float nivel, float medios)
        {
            const float q = ganho / 100.0f;
            hp.highPass (fs, r.grave); pre.peak (fs, r.preF, r.preQ, r.preDb); dc.highPass (fs, 25); entre.highPass (fs, 160);
            pos.peak (fs, r.posF, r.posQ, r.posDb + (medios - 50) * 0.24); corpo.shelf (fs, 170, r.corpoDb, false); brilho.shelf (fs, 3200, r.brilhoDb, true);
            const double corte = r.tomMin * std::pow ((double) r.tomMax / r.tomMin, tom / 100.0);
            lp.lowPass (fs, corte); lp2.lowPass (fs, corte * 1.6);
            g = dbToGain (r.ganhoMin + (r.ganhoMax - r.ganhoMin) * q);
            vol = dbToGain ((nivel - 50.0f) * 0.24f);
            if (r.curva == 4) { norma = g; return; }             // boost: o ganho é o volume
            constexpr float ref = 0.12f;                         // palhetada firme: sai no mesmo volume com qualquer ganho
            float s = std::abs (corta (ref * g) - corta (0.0f));
            if (r.estagios > 1) s = std::abs (corta (s * 2.2f) - corta (0.0f));
            norma = ref / juce::jmax (0.001f, s) * dbToGain (r.saida - r.desconto * q);
        }

        float process (float s) noexcept
        {
            const float x = hp.process (s);
            if (r.curva == 4) return lp2.process (lp.process (brilho.process (corpo.process (pos.process (pre.process (x)))))) * norma * vol;
            float w = dc.process (corta (pre.process (x) * g));
            if (r.estagios > 1) w = corta (entre.process (w) * 2.2f);
            w = w * norma * (1.0f - r.limpo) + x * r.limpo;
            return lp2.process (lp.process (brilho.process (corpo.process (pos.process (w))))) * vol;
        }
    };

    struct Receita
    {
        enum Tipo { drive, chorus, phaser, flanger, tremolo, eco };
        static constexpr int maxControles = 4;

        juce::String id;
        Tipo tipo = drive;
        juce::StringArray nomes;                                 // "ganho", "tom"… na ordem dos valores
        float de[maxControles] { 0, 0, 0, 0 }, ate[maxControles] { 100, 100, 100, 100 };
        std::atomic<float> ligado { 0.0f }, modo { 0.0f }, pedido[maxControles];

        // thread de áudio
        float agora[maxControles] {};
        float modoAgora = -1;
        Fade fade;
        bool soando = false;
        Drive d;
        std::unique_ptr<Chorus> ch; std::unique_ptr<Phaser> ph; std::unique_ptr<Flanger> fl; std::unique_ptr<Tremolo> tr; std::unique_ptr<Eco> ec;

        // os nomes de cada tipo, na ordem em que o som usa
        static juce::StringArray nomesDe (Tipo t)
        {
            switch (t)
            {
                case drive:   return { "ganho", "tom", "nivel", "medios" };
                case chorus:  return { "vel", "prof", "nivel" };
                case phaser:  return { "vel", "prof", "res" };
                case flanger: return { "vel", "prof", "intens" };
                case tremolo: return { "vel", "prof", "nivel" };
                case eco:     return { "tempo", "rep", "mix" };
            }
            return {};
        }

        // nada quando o texto não descreve um pedal
        static std::unique_ptr<Receita> ler (const juce::var& v)
        {
            const auto id = v["id"].toString();
            const auto rec = v["receita"];
            const int t = juce::StringArray { "drive", "chorus", "phaser", "flanger", "tremolo", "eco" }.indexOf (rec["tipo"].toString());
            if (id.isEmpty() || t < 0) return nullptr;
            auto r = std::make_unique<Receita>();
            r->id = id; r->tipo = (Tipo) t; r->nomes = nomesDe (r->tipo);
            for (auto& p : r->pedido) p = 50.0f;

            auto num = [] (const juce::var& x, float padrao, float menor, float maior)
            {
                const double y = x.isVoid() ? (double) padrao : (double) x;
                return std::isfinite (y) ? juce::jlimit (menor, maior, (float) y) : padrao;
            };
            for (int i = 0; i < r->nomes.size(); ++i)
            {
                const auto f = rec["faixas"][juce::Identifier (r->nomes[i])];
                if (f.isArray() && f.size() == 2) { r->de[i] = num (f[0], 0, 0, 100); r->ate[i] = num (f[1], 100, 0, 100); }
            }
            r->modo = num (rec["modo"], 0, 0, 2);
            auto& a = r->d.r;
            a.grave = num (rec["grave"], 100, 20, 900);
            a.preF = num (rec["preF"], 800, 60, 6000);       a.preQ = num (rec["preQ"], 0.7f, 0.2f, 6);  a.preDb = num (rec["preDb"], 0, -18, 18);
            a.ganhoMin = num (rec["ganhoMin"], 0, -12, 60);  a.ganhoMax = num (rec["ganhoMax"], 30, -12, 66);
            a.bias = num (rec["bias"], 0, -0.6f, 0.6f);      a.limpo = num (rec["limpo"], 0, 0, 1);
            a.posF = num (rec["posF"], 700, 60, 8000);       a.posQ = num (rec["posQ"], 0.7f, 0.2f, 6);  a.posDb = num (rec["posDb"], 0, -18, 18);
            a.corpoDb = num (rec["corpoDb"], 0, -15, 15);    a.brilhoDb = num (rec["brilhoDb"], 0, -15, 15);
            a.tomMin = num (rec["tomMin"], 2000, 300, 9000); a.tomMax = num (rec["tomMax"], 8000, 600, 12000);
            a.saida = num (rec["saida"], 0, -24, 6);
            a.desconto = num (rec["desconto"], 4, 0, 12);
            a.curva = (int) num (rec["curva"], 0, 0, 4);     a.estagios = (int) num (rec["estagios"], 1, 1, 2);
            if (a.curva == 4) { a.ganhoMin = juce::jmin (a.ganhoMin, 20.0f); a.ganhoMax = juce::jmin (a.ganhoMax, 20.0f); }
            return r;
        }

        void prepare (double fs, double osFs)
        {
            fade.prepare (fs); fade.value = ligado > 0.5f; modoAgora = -1;
            for (int i = 0; i < maxControles; ++i) agora[i] = pedido[i];
            switch (tipo)
            {
                case drive:   d.limpar(); break;
                case chorus:  if (ch == nullptr) ch = std::make_unique<Chorus>();  ajustar (fs, osFs); ch->prepare (fs); break;
                case phaser:  if (ph == nullptr) ph = std::make_unique<Phaser>();  ajustar (fs, osFs); ph->prepare (fs); break;
                case flanger: if (fl == nullptr) fl = std::make_unique<Flanger>(); ajustar (fs, osFs); fl->prepare (fs); break;
                case tremolo: if (tr == nullptr) tr = std::make_unique<Tremolo>(); ajustar (fs, osFs); tr->prepare (fs); break;
                case eco:     if (ec == nullptr) ec = std::make_unique<Eco>();     ajustar (fs, osFs); ec->prepare (fs); break;
            }
            ajustar (fs, osFs);
        }

        // no começo de cada bloco: os botões deslizam até o valor pedido
        void andar (double fs, double osFs) noexcept
        {
            bool mudou = modoAgora != modo;
            for (int i = 0; i < maxControles; ++i)
                if (const float alvo = pedido[i]; std::abs (alvo - agora[i]) > 0.01f) { agora[i] += (alvo - agora[i]) * 0.35f; if (std::abs (alvo - agora[i]) < 0.05f) agora[i] = alvo; mudou = true; }
            if (mudou) ajustar (fs, osFs);
        }

        bool quer() const noexcept { return ligado.load (std::memory_order_relaxed) > 0.5f; }

    private:
        float v (int i) const noexcept { return de[i] + (ate[i] - de[i]) * agora[i] / 100.0f; }

        void ajustar (double fs, double osFs) noexcept
        {
            modoAgora = modo;
            switch (tipo)
            {
                case drive:   d.ajustar (osFs, v (0), v (1), v (2), v (3)); break;
                case chorus:  if (ch) ch->ajustar (modoAgora, v (0), v (1), v (2)); break;
                case phaser:  if (ph) ph->ajustar (modoAgora, v (0), v (1), v (2)); break;
                case flanger: if (fl) fl->ajustar (v (0), v (1), v (2)); break;
                case tremolo: if (tr) tr->ajustar (modoAgora, v (0), v (1), v (2)); break;
                case eco:     if (ec) ec->ajustar (modoAgora, v (0), v (1), v (2)); break;
            }
            juce::ignoreUnused (fs);
        }
    };
}
