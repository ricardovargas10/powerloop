// Menu das páginas: abre por cima, pelo botão da barra superior, ou, em janela estreita, fica embaixo (com o que não cabe dentro de Mais).
import { componente } from "./componente.js";
import { icone, marca } from "./icones.js";
import { nav, naNavegacao, noMenu, menu as estado, menuAberto, ir } from "../estado/navegacao.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const P = T.paginas;
export const EM_MAIS = ["voz", "presets", "plugins", "biblioteca", "estudio", "ajustes", "ajuda"];
export const nota = id => id === "estudio" ? `<small>${T.breve.selo}</small>` : "";
const item = (id, classe = "", ao_lado = "") => `<button class="${classe}" data-ir="${id}">${icone(id)}<span>${P[id]}</span>${ao_lado}</button>`;
const html = () => `
<div class="lateral"><div class="nav-veu" data-e="veu" hidden></div><nav class="nav" aria-label="${P.nome}">
  <div class="logo">${marca}<span>PowerLoop</span></div>
  ${["palco", "timbre", "loops", "ritmo"].map(id => item(id)).join("")}
  ${item("voz", "extra")}${item("presets", "extra")}${item("plugins", "extra")}${item("biblioteca", "extra")}${item("estudio", "extra", nota("estudio"))}${item("ajustes", "extra fim")}${item("ajuda", "extra")}
  <button class="extra" data-e="menuFeedback">${icone("feedback")}<span>${T.feedback.titulo}</span></button>
  ${item("mais", "so-telefone")}
</nav></div>`;

export function menu() {
  const c = componente(html()), itens = [...c.el.querySelectorAll("[data-ir]")];
  itens.forEach(b => c.ouvir(b, "click", () => ir(b.dataset.ir)));
  function mostrar() {
    itens.forEach(b => {
      const id = b.dataset.ir, on = id === nav.pagina || (id === "mais" && EM_MAIS.includes(nav.pagina));
      b.classList.toggle("on", on);
      if (id === nav.pagina) b.setAttribute("aria-current", "page"); else b.removeAttribute("aria-current");
    });
  }
  c.ouvir(c.$("menuFeedback"), "click", () => { menuAberto(false); abrir("feedback"); }); c.ouvir(c.$("veu"), "click", () => menuAberto(false));
  let origem = null;
  c.quando(noMenu, () => {
    const on = estado.aberto; c.el.classList.toggle("aberto", on); c.$("veu").hidden = !on;
    if (on) { origem = document.activeElement; (c.el.querySelector("[aria-current]") || itens[0]).focus(); }
    else if (origem && c.el.contains(document.activeElement)) origem === document.body ? document.activeElement.blur() : origem.focus();
  });
  c.quando(naNavegacao, mostrar);
  mostrar();
  return c;
}
