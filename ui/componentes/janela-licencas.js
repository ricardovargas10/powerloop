// Licenças dos componentes de terceiros. A lista (assets/licencas.json) só é lida quando a janela abre.
import { janela, topoDaJanela } from "./janela.js";
import { esc } from "./componente.js";
import { topico } from "./topico.js";
import { T } from "../aparencia/textos.js";

const L = T.licencas;
export function janelaLicencas() {
  const c = janela({ nome: "licencas", rotulo: L.nome, classes: "li-box", html: `${topoDaJanela(L.nome)}<div data-e="licencasLista"></div>` });
  let lidas = null;
  c.aoMostrar(async (aberta, estava) => {
    if (!aberta || estava) return;
    c.$("fechar").focus();
    lidas = lidas || fetch("licencas.json").then(r => r.json()).then(l => c.$("licencasLista").append(...l.map(x => c.usar(topico(esc(x.nome), `<pre>${esc(x.texto)}</pre>`, esc(x.licenca))))));
    await lidas;
  });
  return c;
}
