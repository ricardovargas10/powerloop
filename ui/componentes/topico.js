// Título que abre e fecha um texto: os assuntos da Ajuda e as licenças.
import { componente } from "./componente.js";
import { icone } from "./icones.js";

export function topico(titulo, corpo, lado = "") {
  const c = componente(`<div class="topico"><button class="topico-nome" aria-expanded="false"><span class="t3">${titulo}</span>${lado ? `<span class="xs">${lado}</span>` : ""}${icone("descer")}</button><div class="topico-corpo" hidden>${corpo}</div></div>`);
  const [botao, texto] = c.el.children;
  c.abrir = on => { texto.hidden = !on; botao.setAttribute("aria-expanded", String(on)); c.el.classList.toggle("on", on); };
  c.ouvir(botao, "click", () => c.abrir(texto.hidden));
  return c;
}
