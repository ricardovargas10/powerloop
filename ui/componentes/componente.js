// A base de todos os componentes. Cada um é uma função que devolve { el, remover } e pode existir em vários lugares
// ao mesmo tempo: nada de id fixo, os elementos são achados dentro dele por data-e="nome".
import { observar, mudar, ler, valorDe } from "../estado/estado.js";
import { teclaDe, nosAtalhos } from "../estado/atalhos.js";
import { botaoGiratorio } from "./botao-giratorio.js";

export const esc = t => String(t).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
export function elemento(html) {
  const t = document.createElement("template");
  t.innerHTML = html.trim();
  return t.content.firstElementChild;
}

// base: o HTML do componente ou um elemento que já está na página
export function componente(base) {
  const el = typeof base === "string" ? elemento(base) : base, fins = [];
  return {
    el,
    $: nome => el.querySelector(`[data-e="${nome}"]`),
    observar: (ids, f) => { fins.push(observar(ids, f)); },                      // valores do estado
    quando: (sinal, f) => { fins.push(sinal.ouvir(f)); },                        // outros avisos
    ouvir: (alvo, evento, f, op) => { alvo.addEventListener(evento, f, op); fins.push(() => alvo.removeEventListener(evento, f, op)); },
    usar: filho => { fins.push(filho.remover); return filho.el; },               // componente dentro de componente
    aoRemover: f => { fins.push(f); },
    remover() { fins.splice(0).forEach(f => f()); el.remove(); }
  };
}

// troca cada <div class="knob" data-p="gate.limite" data-label="Limite"> por um botão giratório ligado a esse valor
export function ligarBotoes(c) {
  c.el.querySelectorAll(".knob[data-p]").forEach(k => k.replaceWith(c.usar(botaoGiratorio({ rotulo: k.dataset.label, valor: valorDe(k.dataset.p), classes: k.className }))));
}
// liga cada <div data-grupo="wah.modo"> (botões ou etiquetas, uma opção por vez) a esse valor
export function ligarGrupos(c) {
  c.el.querySelectorAll("[data-grupo]").forEach(g => {
    const id = g.dataset.grupo, itens = [...g.querySelectorAll("button, .chip")];
    itens.forEach((b, i) => c.ouvir(b, "click", () => mudar(id, i)));
    c.observar(id, () => itens.forEach((b, i) => b.classList.toggle("on", i === ler(id))));
  });
}
// liga e desliga: a classe on/off e a luz com ON / OFF
export function ligarLuz(c, id, raiz = c.el) {
  const txt = raiz.querySelector(".led-txt");
  c.observar(id, () => { const on = !!ler(id); raiz.classList.toggle("on", on); raiz.classList.toggle("off", !on); if (txt) txt.textContent = on ? "ON" : "OFF"; });
}

// a tecla de uma ação, ao lado do nome do botão. Todas são atualizadas juntas quando um atalho muda
export const tecla = acao => `<span class="key" data-atalho="${acao}"${teclaDe(acao) ? "" : " hidden"}>${esc(teclaDe(acao))}</span>`;
export const atualizarTeclas = () => document.querySelectorAll("[data-atalho]").forEach(el => { const t = teclaDe(el.dataset.atalho); el.textContent = t; el.hidden = !t; });
nosAtalhos.ouvir(atualizarTeclas);
