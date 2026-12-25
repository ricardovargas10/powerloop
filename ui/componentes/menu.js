// Menu das páginas, na lateral. O botão da barra superior abre e fecha; aberto, ele fica aberto e a página ocupa o resto da janela.
// A ordem é a de uso: tocar, o som, a música e, por último, os arquivos. Em janela de celular, fica embaixo (com o que não cabe dentro de Mais).
import { componente } from "./componente.js";
import { icone } from "./icones.js";
import { ler } from "../estado/estado.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const P = T.paginas;
export const EM_MAIS = ["pedais", "presets", "voz", "estudio", "biblioteca", "ajustes", "ajuda"];
export const nota = id => id === "estudio" ? `<small>${T.breve.selo}</small>` : "";
const item = (id, classe = "", ao_lado = "") => `<button class="${classe}" data-ir="${id}">${icone(id)}<span>${P[id]}</span>${ao_lado}</button>`;
const html = () => `
<nav class="nav" aria-label="${P.nome}">
  ${item("palco")}
  ${item("timbre", "abre-grupo")}${item("pedais", "extra")}${item("presets", "extra")}
  ${item("loops", "abre-grupo")}${item("ritmo")}${item("voz", "extra")}
  ${item("estudio", "extra abre-grupo", nota("estudio"))}${item("biblioteca", "extra")}
  ${item("ajustes", "extra fim")}${item("ajuda", "extra")}
  <button class="extra" data-e="menuFeedback">${icone("feedback")}<span>${T.feedback.titulo}</span></button>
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
  c.ouvir(c.$("menuFeedback"), "click", () => abrir("feedback"));
  c.observar("interface.menu", () => c.el.classList.toggle("aberto", !!ler("interface.menu")));
  c.quando(naNavegacao, mostrar);
  mostrar();
  return c;
}
