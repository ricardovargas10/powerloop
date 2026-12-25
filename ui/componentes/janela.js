// Janela flutuante, sempre no centro da tela. Fecha com Esc, no ✕ ou clicando fora. O Tab fica dentro dela e, ao fechar, o teclado volta ao botão que a abriu.
// fixa: um clique fora não fecha. nome: o que janelas.aberta guarda; aoMostrar(aberta, estavaAberta) roda a cada mudança
import { componente } from "./componente.js";
import { icone } from "./icones.js";
import { T } from "../aparencia/textos.js";
import { janelas, nasJanelas, fechar } from "../estado/janelas.js";

export const topoDaJanela = titulo => `<div class="j-topo"><h2 class="t2">${titulo}</h2><button class="bt q liso" data-e="fechar" aria-label="${T.geral.fechar}">${icone("fechar")}</button></div>`;

export function janela({ nome, rotulo, classes = "", html, fixa }) {
  const c = componente(`<div class="modal janela-${nome}" data-e="${nome}" role="dialog" aria-modal="true" aria-label="${rotulo}" hidden><div class="modal-box${classes ? " " + classes : ""}">${html}</div></div>`);
  const focaveis = () => [...c.el.querySelectorAll('button:not(:disabled), input:not(:disabled), textarea, [tabindex="0"]')].filter(e => e.offsetParent);
  let origem = null;
  c.aoMostrar = f => c.quando(nasJanelas, () => {
    const aberta = janelas.aberta === nome, estava = !c.el.hidden;
    if (aberta && !estava) origem = document.activeElement;
    c.el.hidden = !aberta;
    f(aberta, estava);
    if (aberta || !estava) return;
    if (origem && origem !== document.body && origem.offsetParent) origem.focus(); else if (c.el.contains(document.activeElement)) document.activeElement.blur();
  });
  c.ouvir(document, "keydown", e => {
    if (e.key !== "Tab" || c.el.hidden) return;
    const l = focaveis(), i = l.indexOf(document.activeElement), vai = e.shiftKey ? (i <= 0 ? l[l.length - 1] : null) : i < 0 || i === l.length - 1 ? l[0] : null;
    if (vai) { e.preventDefault(); vai.focus(); }
  });
  c.ouvir(c.$("fechar"), "click", fechar);
  c.ouvir(c.el, "mousedown", e => { if (e.target !== c.el) return; e.preventDefault(); if (!fixa) fechar(); });      // sem o preventDefault, o clique tira o teclado de onde ele voltou
  return c;
}
