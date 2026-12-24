// Menu das páginas: na lateral ou, em janela estreita, embaixo (com o que não cabe dentro de Mais).
import { componente } from "./componente.js";
import { icone, marca } from "./icones.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

const P = T.paginas;
export const EM_MAIS = ["voz", "presets", "biblioteca", "estudio", "ajustes", "ajuda"];
export const nota = id => id === "estudio" ? `<small>${T.breve.selo}</small>` : "";
const item = (id, classe = "", ao_lado = "") => `<button class="${classe}" data-ir="${id}">${icone(id)}<span>${P[id]}</span>${ao_lado}</button>`;
const html = () => `
<nav class="nav" aria-label="${P.nome}">
  <div class="logo">${marca}<span>PowerLoop</span></div>
  ${["palco", "timbre", "loops", "ritmo"].map(id => item(id)).join("")}
  ${item("voz", "extra")}${item("presets", "extra")}${item("biblioteca", "extra")}${item("estudio", "extra", nota("estudio"))}${item("ajustes", "extra fim")}${item("ajuda", "extra")}
  ${item("mais", "so-telefone")}
</nav>`;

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
  c.quando(naNavegacao, mostrar);
  mostrar();
  return c;
}
