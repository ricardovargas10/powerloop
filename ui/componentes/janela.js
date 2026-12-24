// Janela flutuante, sempre no centro da tela. Fecha com Esc, no ✕ ou clicando fora.
// fixa: um clique fora não fecha. nome: o que janelas.aberta guarda; aoMostrar(aberta, estavaAberta) roda a cada mudança
import { componente } from "./componente.js";
import { icone } from "./icones.js";
import { T } from "../aparencia/textos.js";
import { janelas, nasJanelas, fechar } from "../estado/janelas.js";

export const topoDaJanela = titulo => `<div class="j-topo"><h2 class="t2">${titulo}</h2><button class="bt q liso" data-e="fechar" aria-label="${T.geral.fechar}">${icone("fechar")}</button></div>`;

export function janela({ nome, rotulo, classes = "", html, fixa }) {
  const c = componente(`<div class="modal janela-${nome}" data-e="${nome}" role="dialog" aria-modal="true" aria-label="${rotulo}" hidden><div class="modal-box${classes ? " " + classes : ""}">${html}</div></div>`);
  c.aoMostrar = f => c.quando(nasJanelas, () => {
    const aberta = janelas.aberta === nome, estava = !c.el.hidden;
    c.el.hidden = !aberta;
    f(aberta, estava);
  });
  c.ouvir(c.$("fechar"), "click", fechar);
  c.ouvir(c.el, "mousedown", e => { if (e.target === c.el && !fixa) fechar(); });
  return c;
}
