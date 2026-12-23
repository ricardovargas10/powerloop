// A caixa de um equipamento (pedal, amplificador, voz, bateria, Loop Station): parafusos, faixa de cima, título e luz.
import { tecla } from "./componente.js";

const PARAFUSOS = ["tl", "tr", "bl", "br"].map(x => `<span class="screw ${x}"></span>`).join("");
export const LUZ = `<div class="led-box"><span class="led"></span><span class="led-txt"></span></div>`;

export const caixa = ({ classes, topo, titulo, sub, direita = LUZ, corpo = "" }) => `
<div class="pedal ${classes}">${PARAFUSOS}
  <div class="p-top">${topo.map(t => `<span>${t}</span>`).join("")}</div>
  ${titulo ? `<div class="p-head"><div><div class="p-title">${titulo}</div><div class="p-sub">${sub}</div></div>${direita}</div>` : ""}
  ${corpo}
</div>`;

// lugar de um botão giratório (ligarBotoes põe o de verdade) e fileira deles
export const giratorio = (id, rotulo, classes = "knob") => `<div class="${classes}" data-p="${id}" data-label="${rotulo}"></div>`;
export const giratorios = (prefixo, controles, colunas, classes) => `<div class="knobs c${colunas}">${controles.map(([c, nome]) => giratorio(prefixo + c, nome, classes)).join("")}</div>`;
// opções, uma por vez (ligarGrupos liga ao valor): botões ou etiquetas
export const botoes = (id, nomes, classes, dica) => `<div class="seg${classes ? " " + classes : ""}" data-grupo="${id}"${dica ? ` title="${dica}"` : ""}>${nomes.map(n => `<button>${n}</button>`).join("")}</div>`;
export const etiquetas = (id, nomes) => `<div class="v-row" data-grupo="${id}">${nomes.map(n => `<span class="chip">${n}</span>`).join("")}</div>`;
// pedal de pisar
export const pisar = ({ e, rotulo, atalho, classes = "fs", dica }) => `<div class="fs-box"><div class="${classes}"${e ? ` data-e="${e}"` : ""}${dica ? ` title="${dica}"` : ""}><i></i></div><div class="fs-label">${rotulo}${atalho ? " " + tecla(atalho) : ""}</div></div>`;
