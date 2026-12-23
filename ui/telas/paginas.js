// As páginas do app: cada uma só diz quais componentes aparecem e em que lugar.
import { componente, elemento } from "../componentes/componente.js";
import { icone } from "../componentes/icones.js";
import { EM_MAIS } from "../componentes/menu.js";
import { loopStation } from "../componentes/loop-station.js";
import { pedal } from "../componentes/pedal.js";
import { amplificador } from "../componentes/amplificador.js";
import { voz } from "../componentes/voz.js";
import { bateria } from "../componentes/bateria.js";
import { presets } from "../componentes/presets.js";
import { biblioteca } from "../componentes/biblioteca.js";
import { ajustes } from "../componentes/ajustes.js";
import { PEDAIS } from "../estado/parametros.js";
import { ir } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

const P = T.paginas;
const lugar = (html, ...pecas) => { const el = elemento(html); el.append(...pecas.map(p => p.el || p)); return el; };
const titulo = (texto, n = 1) => elemento(`<h${n} class="t1">${texto}</h${n}>`);
const suporte = (...pecas) => lugar(`<div class="board"></div>`, ...pecas);

function mais() {
  const c = componente(`<div class="itens">${EM_MAIS.map(id => `<button class="campo" data-ir="${id}">${icone(id)}<span class="t3">${P[id]}</span></button>`).join("")}</div>`);
  c.el.querySelectorAll("[data-ir]").forEach(b => c.ouvir(b, "click", () => ir(b.dataset.ir)));
  return c;
}

export const PAGINAS = {
  timbre: () => [titulo(T.timbre.pedais), suporte(lugar(`<div class="pedals"></div>`, ...PEDAIS.map(pedal))), titulo(T.timbre.amplificador, 2), suporte(amplificador())],
  loops: () => [suporte(loopStation())],
  ritmo: () => [suporte(bateria())],
  voz: () => [suporte(voz())],
  presets: () => [titulo(P.presets), presets()],
  biblioteca: () => [titulo(P.biblioteca), biblioteca()],
  ajustes: () => [titulo(P.ajustes), ajustes()],
  mais: () => [titulo(P.mais), mais()]
};
