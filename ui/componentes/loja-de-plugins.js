// Página Plugins: pacotes de pedais e pedais avulsos, para baixar, atualizar e remover.
import { componente, esc } from "./componente.js";
import { peca } from "./pedal.js";
import { icone } from "./icones.js";
import { vazio } from "./linha.js";
import { plugins as P, nosPlugins, pedirCatalogo, instalar, instalado, desinstalar } from "../estado/plugins.js";
import { nav, naNavegacao } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

const X = T.plugins;
const html = () => `
<div class="pilha">
  <div class="cabeca"><h1 class="t1">${T.paginas.plugins}</h1><p class="s">${X.sub}</p></div>
  <div data-e="pluginsAviso"></div>
  ${["pacotes", "avulsos"].map(g => `<section class="pilha" data-grupo-de-plugins="${g}" hidden><h2 class="t2">${X[g]}</h2><div class="cartoes"></div></section>`).join("")}
</div>`;

function cartao(p) {
  const tem = instalado(p.id), novo = tem && tem.versao < p.versao, baixando = P.baixando === p.id;
  const c = componente(`
<article class="cartao" data-plugin="${p.id}" aria-label="${esc(p.nome)}">
  <div class="palquinho${p.pedais.length > 5 ? " muitos" : ""}" aria-hidden="true">${p.pedais.map(peca).join("")}</div>
  <div class="corpinho">
    <div><h3 class="t2 corta">${esc(p.nome)}</h3><p class="xs">${X.conteudo(p.pedais.length, p.presets)}</p><p class="s plugin-texto">${esc(p.texto)}</p><p class="xs">${p.pedais.map(x => esc(x.nome)).join(", ")}</p></div>
    <div class="linha entre">${tem && !novo ? `<span class="s linha tem-plugin">${icone("certo")}${X.tem}</span><button class="bt liso" data-a="remover">${X.remover}</button>` : `<button class="bt forte" data-a="baixar"${P.baixando ? " disabled" : ""}>${baixando ? X.baixando : novo ? X.atualizar : X.baixar}</button>`}</div>
  </div>
</article>`), q = a => c.el.querySelector(`[data-a="${a}"]`);
  if (q("baixar")) c.ouvir(q("baixar"), "click", () => instalar(p.id)); else c.ouvir(q("remover"), "click", () => desinstalar(p.id));
  return c;
}

export function lojaDePlugins() {
  const c = componente(html()), grupos = [...c.el.querySelectorAll("[data-grupo-de-plugins]")], aviso = c.$("pluginsAviso");
  let cartoes = [];
  function desenhar() {
    cartoes.splice(0).forEach(x => x.remover());
    grupos.forEach((g, i) => {
      const l = (P.catalogo || []).filter(p => p.avulso === (i === 1)).map(cartao);
      g.hidden = !l.length; g.lastElementChild.append(...l.map(x => x.el)); cartoes.push(...l);
    });
    aviso.innerHTML = P.situacao === "carregando" ? vazio(X.carregando) : P.situacao === "erro" ? vazio(X.semCatalogo, X.tentar) : "";
    const b = aviso.querySelector("button");
    if (b) b.addEventListener("click", pedirCatalogo);
  }
  c.aoRemover(() => cartoes.forEach(x => x.remover()));
  let antes = nav.pagina;
  c.quando(naNavegacao, () => { if (nav.pagina === "plugins" && antes !== "plugins") pedirCatalogo(); antes = nav.pagina; });
  c.quando(nosPlugins, desenhar);
  desenhar();
  return c;
}
