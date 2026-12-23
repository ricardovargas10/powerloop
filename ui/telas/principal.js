// Tela principal: só diz quais componentes aparecem e em que lugar.
import { elemento } from "../componentes/componente.js";
import { barra } from "../componentes/barra.js";
import { barraDePredefinicoes } from "../componentes/predefinicoes.js";
import { loopStation } from "../componentes/loop-station.js";
import { pedal } from "../componentes/pedal.js";
import { amplificador } from "../componentes/amplificador.js";
import { voz } from "../componentes/voz.js";
import { bateria } from "../componentes/bateria.js";
import { PEDAIS } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

const lugar = (html, ...pecas) => { const el = elemento(html); el.append(...pecas.map(p => p.el || p)); return el; };
const secao = ([titulo, dica], ...pecas) => lugar(`<section class="secao"><div class="section-title">${titulo} <small>${dica}</small></div></section>`, lugar(`<div class="board"></div>`, ...pecas));

export function telaPrincipal() {
  const S = T.secoes;
  return lugar(`<div class="wrap"></div>`,
    barra(),
    barraDePredefinicoes(),
    secao(S.loop, loopStation()),
    secao(S.pedais, lugar(`<div class="pedals"></div>`, ...PEDAIS.map(pedal))),
    lugar(`<div class="row2"></div>`, secao(S.amplificador, amplificador()), secao(S.voz, voz())),
    secao(S.bateria, bateria()));
}
