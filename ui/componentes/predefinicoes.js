// Barra de pré-definições: a lista, a que está em uso e o atalho para salvar.
import { componente, esc, tecla } from "./componente.js";
import { predefinicoes, nasPredefinicoes, usar } from "../estado/salvos.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

export function barraDePredefinicoes(base) {
  const c = componente(base), caixa = c.$("presetChips");
  function desenhar() {
    const { lista, emUso } = predefinicoes;
    caixa.innerHTML = lista.length ? lista.map((p, i) => `<span class="chip${i === emUso ? " on" : ""}">${esc(p.nome)}${i < 4 ? " " + tecla("som" + (i + 1)) : ""}</span>`).join("") : `<span class="vazio">${T.predefinicoes.nenhuma}</span>`;
    caixa.querySelectorAll(".chip").forEach((el, i) => el.addEventListener("click", () => usar(i)));
  }
  c.quando(nasPredefinicoes, desenhar);
  desenhar();
  c.ouvir(c.$("presetSave"), "click", () => abrir("menu", "sons", true));
  c.ouvir(c.$("presetManage"), "click", () => abrir("menu", "sons"));
  return c;
}
