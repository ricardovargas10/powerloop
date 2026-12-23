// Janela de sincronia: Calibrar e ajuste à mão.
import { janela } from "./janela.js";
import { sincronia, naSincronia, pedirSincronia, calibrar, pararDeCalibrar, ajustar } from "../estado/sincronia.js";
import { T } from "../aparencia/textos.js";

const S = T.sincronia, LINHAS = ["guitarra", "microfone"];
const linha = qual => `
<div class="m-row" data-linha="${qual}">
  <div class="m-name">${S[qual]}<small></small></div>
  <button class="btn" data-passo="-1" aria-label="${S.menos}">−</button><b class="sc-valor"></b><button class="btn" data-passo="1" aria-label="${S.mais}">+</button>
</div>`;
const html = () => `
<div class="af-topo"><b>${S.titulo}</b><button class="af-fechar" data-e="fechar" aria-label="${T.geral.fechar}">✕</button></div>
<p class="modal-hint sc-dica">${S.dica}</p>
<button class="btn on sc-calibrar" data-e="calibrar"></button>
<div class="m-list">${LINHAS.map(linha).join("")}</div>
<div class="m-new"><span class="modal-hint" data-e="recado"></span><button class="btn" data-e="zerar">${S.zerar}</button></div>`;

export function janelaSincronia() {
  const c = janela({ nome: "sincronia", rotulo: S.titulo, classes: "sc-box", html: html() });
  function mostrar() {
    const { medindo } = sincronia;
    c.$("calibrar").textContent = medindo ? S.medindo : S.calibrar; c.$("calibrar").disabled = medindo;
    LINHAS.forEach(qual => {
      const s = sincronia[qual], el = c.el.querySelector(`[data-linha="${qual}"]`), ms = Math.round(s.ajuste);
      el.querySelector(".sc-valor").textContent = (ms > 0 ? "+" : ms < 0 ? "−" : "") + Math.abs(ms) + " ms";
      el.querySelector("small").textContent = !s.aparelho ? S.semAparelho : S.total(Math.round(s.total)) + (s.medido > 0 ? S.calibrado : s.medido < 0 ? S.naoCaptado : "");
      el.querySelectorAll("button").forEach(b => { b.disabled = medindo || !s.aparelho; });
    });
    c.$("recado").textContent = !medindo && LINHAS.some(q => sincronia[q].medido) && !LINHAS.some(q => sincronia[q].medido > 0) ? S.semSinal : "";
  }
  c.quando(naSincronia, mostrar);
  c.aoMostrar((aberta, estava) => { if (aberta && !estava) { pedirSincronia(); mostrar(); c.$("calibrar").focus(); } else if (!aberta && estava) pararDeCalibrar(); });
  c.ouvir(c.$("calibrar"), "click", calibrar);
  c.ouvir(c.$("zerar"), "click", () => LINHAS.forEach(q => ajustar(q, 0)));
  c.el.querySelectorAll("[data-passo]").forEach(b => c.ouvir(b, "click", () => { const q = b.closest("[data-linha]").dataset.linha; ajustar(q, sincronia[q].ajuste + +b.dataset.passo); }));
  return c;
}
