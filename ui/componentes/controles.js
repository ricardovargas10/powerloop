// Controles ligados a um valor do estado: botão giratório, régua, opções e chave.
import { ler, mudar, alternar, valorDe } from "../estado/estado.js";

// lugar de um botão giratório (ligarBotoes põe o de verdade). classes: "knob" (o do pedal) ou "knob arco"
export const giratorio = (id, rotulo, classes = "knob") => `<div class="${classes}" data-p="${id}" data-label="${rotulo}"></div>`;
// opções, uma por vez (ligarGrupos liga ao valor). valores: a ordem de cada botão, quando não é 0, 1, 2…
export const opcoes = (id, nomes, { dica, valores } = {}) => `<div class="seg" data-grupo="${id}"${dica ? ` title="${dica}"` : ""}>${nomes.map((n, i) => `<button data-v="${valores ? valores[i] : i}">${n}</button>`).join("")}</div>`;
// chave de liga e desliga (ligarChaves liga todas ao valor)
export const chave = (id, rotulo) => `<button class="chave" role="switch" data-chave="${id}" aria-label="${rotulo}"></button>`;
export const regua = (id, rotulo) => `<label class="regua"><span>${rotulo}</span><input type="range" min="0" max="100" step="0.1" data-regua="${id}" aria-label="${rotulo}"><span class="num s"></span></label>`;

export function ligarReguas(c) {
  c.el.querySelectorAll("[data-regua]").forEach(campo => {
    const v = valorDe(campo.dataset.regua), leitura = campo.nextElementSibling;
    c.ouvir(campo, "input", () => v.mudar(+campo.value));
    c.observar(v.id, () => { if (Math.abs(campo.value - v.ler()) > .05) campo.value = v.ler(); leitura.textContent = v.texto(v.ler()); });
  });
}
export const pressionado = (b, on) => { b.classList.toggle("on", on); b.setAttribute("aria-pressed", String(on)); };
// botão que liga e desliga um valor; chave: o mesmo, com a aparência de chave
export function ligarBotao(c, b, id) { c.ouvir(b, "click", () => alternar(id)); c.observar(id, () => pressionado(b, !!ler(id))); }
export function ligarChaves(c) { c.el.querySelectorAll("[data-chave]").forEach(b => ligarChave(c, b, b.dataset.chave)); }
export function ligarChave(c, b, id) { c.ouvir(b, "click", () => alternar(id)); c.observar(id, () => { b.classList.toggle("on", !!ler(id)); b.setAttribute("aria-checked", String(!!ler(id))); }); }
