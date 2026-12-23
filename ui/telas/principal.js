// Estrutura do app: menu, barra superior, a página escolhida e o transporte.
import { elemento } from "../componentes/componente.js";
import { menu } from "../componentes/menu.js";
import { barra } from "../componentes/barra.js";
import { transporte } from "../componentes/transporte.js";
import { PAGINAS } from "./paginas.js";
import { nav, naNavegacao } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

export function telaPrincipal() {
  const el = elemento(`<div class="app"><div class="casca"></div></div>`), corpo = elemento(`<main class="corpo"></main>`), altura = {};
  naNavegacao.ouvir(() => mostrar());                        // antes das peças: quando elas forem avisadas, a página já está à vista
  const paginas = Object.entries(PAGINAS).map(([id, montar]) => {
    const p = elemento(`<section class="pagina" data-pagina="${id}" aria-label="${T.paginas[id]}" hidden></section>`);
    p.append(...montar().map(x => x.el || x));
    return p;
  });
  corpo.append(...paginas);
  el.firstElementChild.append(menu().el, barra().el, corpo, transporte().el);

  let atual = null;
  function mostrar() {
    if (nav.pagina === atual) return;
    if (atual) altura[atual] = corpo.scrollTop;
    atual = nav.pagina;
    paginas.forEach(p => { p.hidden = p.dataset.pagina !== atual; });
    corpo.scrollTop = altura[atual] || 0;                    // cada página volta onde estava
  }
  mostrar();
  return el;
}
