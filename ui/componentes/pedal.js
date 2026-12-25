// Pedal: um só componente, para todos os da lista PEDAIS. É a única peça com aparência de equipamento de verdade.
import { componente, ligarBotoes, ligarGrupos } from "./componente.js";
import { giratorio, opcoes } from "./controles.js";
import { ler, alternar } from "../estado/estado.js";
import { T } from "../aparencia/textos.js";

// pedal de plugin: as cores vêm com ele
export const cores = p => p.cores ? ` style="--c1:${p.cores[0]};--c2:${p.cores[1]};--accent:${p.cores[2]}"` : "";
const PARAFUSOS = ["tl", "tr", "bl", "br"].map(x => `<i class="screw ${x}"></i>`).join("");
const html = p => `
<article class="pedal p-${p.id}${p.controles.length > 3 ? " quatro" : ""}"${cores(p)} aria-label="${p.nome}">${PARAFUSOS}<i class="jaque j-e"></i><i class="jaque j-d"></i>
  <div class="botoes">${p.controles.map(([c, nome]) => giratorio(`${p.id}.${c}`, nome)).join("")}</div>
  ${p.modo ? opcoes(p.id + ".modo", p.modo.opcoes, { dica: p.modo.dica }) : p.segueBateria ? `<div class="sync num"></div>` : ""}
  <div class="p-nome"><h2 class="p-title">${p.nome}</h2><p class="p-sub">${p.sub}</p></div>
  <i class="led"></i>
  <button class="pisa"></button>
</article>`;

// liga a luz, o pedal de pisar e a classe on/off. O mesmo para o pedal grande e para as miniaturas
export function ligarPisar(c, p, pisa) {
  const id = p.id + ".on";
  c.ouvir(pisa, "click", () => alternar(id));
  c.observar(id, () => {
    const on = !!ler(id);
    c.el.classList.toggle("on", on); c.el.classList.toggle("off", !on);
    pisa.setAttribute("aria-pressed", String(on)); pisa.setAttribute("aria-label", (on ? T.timbre.desativar : T.timbre.ativar) + " " + p.nome);
  });
}

export function pedal(p) {
  const c = componente(html(p)), sync = c.el.querySelector(".sync");
  ligarBotoes(c); ligarGrupos(c); ligarPisar(c, p, c.el.querySelector(".pisa"));
  if (sync) c.observar("bateria.bpm", () => { sync.textContent = T.bateria.seguindo(ler("bateria.bpm")); });
  return c;
}
// desenho do pedal, sem controles: cartões de preset e prévias
export const peca = p => `<i class="peca p-${p.id}"${cores(p)}></i>`;
// miniatura: pisar liga e desliga; com escolher, o corpo abre o pedal
export function miniatura(p, escolher) {
  const c = componente(`<div class="mini p-${p.id}"${cores(p)}>${escolher ? `<button class="mini-corpo" aria-label="${T.timbre.abrir} ${p.nome}"></button>` : ""}<i class="screw tl"></i><i class="screw tr"></i><i class="led"></i><span class="mini-nome">${p.nome}</span><button class="pisa"></button></div>`);
  ligarPisar(c, p, c.el.querySelector(".pisa"));
  if (escolher) c.ouvir(c.el.querySelector(".mini-corpo"), "click", () => escolher(p.id));
  else c.ouvir(c.el, "click", e => { if (!e.target.closest(".pisa")) alternar(p.id + ".on"); });
  return c;
}
