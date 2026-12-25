// As páginas do app: cada uma só diz quais componentes aparecem e em que lugar.
import { componente, elemento } from "../componentes/componente.js";
import { icone } from "../componentes/icones.js";
import { EM_MAIS, nota } from "../componentes/menu.js";
import { loopStation } from "../componentes/loop-station.js";
import { pedaleira } from "../componentes/pedaleira.js";
import { presetsDoPalco, pedaisDoPalco, pistasDoPalco } from "../componentes/pistas.js";
import { voz } from "../componentes/voz.js";
import { bateria } from "../componentes/bateria.js";
import { presets } from "../componentes/presets.js";
import { lojaDePlugins } from "../componentes/loja-de-plugins.js";
import { biblioteca } from "../componentes/biblioteca.js";
import { estudio } from "../componentes/em-breve.js";
import { ajustes } from "../componentes/ajustes.js";
import { ajuda } from "../componentes/ajuda.js";
import { ir } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

const P = T.paginas;
const lugar = (html, ...pecas) => { const el = elemento(html); el.append(...pecas.map(p => p.el || p)); return el; };
const titulo = texto => elemento(`<div class="cabeca linha"><h1 class="t1">${texto}</h1></div>`);

function mais() {
  const c = componente(`<div class="itens">${EM_MAIS.map(id => `<button class="campo" data-ir="${id}">${icone(id)}<span class="t3">${P[id]}</span>${nota(id)}</button>`).join("")}</div>`);
  c.el.querySelectorAll("[data-ir]").forEach(b => c.ouvir(b, "click", () => ir(b.dataset.ir)));
  return c;
}

export const PAGINAS = {
  palco: () => [lugar(`<div class="palco"></div>`, lugar(`<div></div>`, presetsDoPalco(), pedaisDoPalco()), lugar(`<div></div>`, pistasDoPalco()))],
  timbre: () => [pedaleira()],
  loops: () => [loopStation()],
  ritmo: () => [bateria()],
  voz: () => [voz()],
  presets: () => [presets()],
  plugins: () => [lojaDePlugins()],
  biblioteca: () => [biblioteca()],
  estudio: () => [estudio()],
  ajustes: () => [titulo(P.ajustes), ajustes()],
  ajuda: () => [titulo(P.ajuda), ajuda()],
  mais: () => [titulo(P.mais), mais()]
};
