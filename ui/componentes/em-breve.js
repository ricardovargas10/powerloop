// O lugar do que ainda vem: o que é e, quando ajuda, uma prévia que não responde a cliques.
import { componente } from "./componente.js";
import { peca } from "./pedal.js";
import { desenharOnda } from "./onda.js";
import { pedalDe } from "../estado/cadeia.js";
import { T } from "../aparencia/textos.js";

const B = T.breve, selo = `<span class="selo">${B.selo}</span>`;
const onda = (n, k) => Array.from({ length: n }, (_, i) => .12 + .8 * Math.abs(Math.sin(i / 5 + k) * Math.cos(i * 1.4 + k)));
const comOndas = c => { c.el.querySelectorAll("[data-onda]").forEach((el, i) => desenharOnda(el, onda(+el.dataset.onda, i))); return c; };

// sem prévia: só o nome, a descrição e o selo
export const emBreve = (titulo, texto) => componente(`<div class="caixa breve-vazio"><h2 class="t1">${titulo}</h2><p class="s">${texto}</p>${selo}</div>`);
const cabeca = (titulo, texto, n) => `<div class="caixa cheia linha entre quebra"><div><h${n} class="t${n}">${titulo}</h${n}><p class="s">${texto}</p></div>${selo}</div>`;

export const setupsEmBreve = () => comOndas(componente(`
<div class="pilha">${cabeca(B.setups, B.textoSetups, 2)}
  <div class="previa montagem" aria-hidden="true">
    <div class="m7"><p class="t3">${T.palco.pedais}</p><div class="linha pecas">${["comp", "chorus", "delay", "rev"].map(id => peca(pedalDe(id))).join("")}</div></div>
    <div class="m5"><p class="t3">${T.bateria.andamento}</p><p class="num grande">92</p></div>
    <div class="m8"><p class="t3">${T.loop.atual}</p><div class="onda-previa" data-onda="80"></div></div>
    <div class="m4"><p class="t3">${T.afinador.titulo}</p><p class="num grande">E2</p></div>
  </div>
</div>`));

// faixas da prévia: nome, cor e blocos [nome, começo e largura em %]
const FAIXAS = [["bateria", 1, [["verso", 0, 50], ["refrao", 50.5, 49.5]]], ["baixo", 2, [["linha", 0, 99.5]]], ["base", 3, [["base", 12.5, 37], ["base", 50.5, 49]]], ["solo", 4, [["solo", 62.5, 25]]], ["voz", 5, [["verso", 12.5, 36], ["refrao", 50.5, 37]]]];
export const estudio = () => {
  const N = B.previa;
  return comOndas(componente(`
<div class="pilha">${cabeca(T.paginas.estudio, B.textoEstudio, 1)}
  <div class="previa pilha" aria-hidden="true">
    <div class="linha-tempo">
      <div class="lt"><span class="lt-nome xs">${N.faixas}</span><div class="via regua-previa num">${[1, 2, 3, 4, 5, 6, 7, 8].map(n => `<span class="xs">${n}</span>`).join("")}</div></div>
      ${FAIXAS.map(([nome, cor, blocos]) => `<div class="lt"><span class="lt-nome t3 corta">${N[nome]}</span><div class="via">${blocos.map(([b, x, w]) => `<div class="trecho cor-${cor}" style="left:${x}%;width:${w}%"><span class="corta">${N[b]}</span><div class="onda-previa" data-onda="${Math.round(w * .6)}"></div></div>`).join("")}<i class="agulha-previa"></i></div></div>`).join("")}
    </div>
    <div class="mesa">${[...FAIXAS.map(f => N[f[0]]), T.transporte.master].map((nome, i) => `<div class="canal"><div class="fader"><i style="top:${[28, 34, 40, 22, 30, 18][i]}px"></i></div><span class="s corta">${nome}</span></div>`).join("")}</div>
  </div>
</div>`));
};
