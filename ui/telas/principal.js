// Tela principal: diz quais componentes aparecem. Os valores ficam no estado; o som, no motor.
import { barra } from "../componentes/barra.js";
import { barraDePredefinicoes } from "../componentes/predefinicoes.js";
import { loopStation } from "../componentes/loop-station.js";
import { pedal } from "../componentes/pedal.js";
import { amplificador } from "../componentes/amplificador.js";
import { voz } from "../componentes/voz.js";
import { bateria } from "../componentes/bateria.js";
import { afinador } from "../componentes/afinador.js";
import { janelaMenu } from "../componentes/janela-menu.js";
import { aviso } from "../componentes/aviso.js";
import { atualizarTeclas } from "../componentes/componente.js";
import { PEDAIS } from "../estado/parametros.js";
import { mandarTudo } from "../estado/estado.js";
import { comecar } from "../estado/loop.js";
import { lerSalvos } from "../estado/salvos.js";
import { lerAtalhos, ligarTeclado } from "../estado/atalhos.js";
import { cmd, ouvir } from "../estado/ponte.js";

const $ = s => document.querySelector(s);
comecar();
barra($(".topbar"));
barraDePredefinicoes($(".scenes"));
loopStation($(".looper"));
const por = (lugar, ...pecas) => $(`[data-lugar="${lugar}"]`).append(...pecas.map(p => p.el));
por("pedais", ...PEDAIS.map(pedal));
por("amplificador", amplificador());
por("voz", voz());
por("bateria", bateria());
document.body.appendChild(afinador().el);
janelaMenu($('[data-e="modal"]'));
aviso($('[data-e="toast"]'));
atualizarTeclas();
ligarTeclado();

ouvir("dados", d => { lerAtalhos(d); lerSalvos(d); });
mandarTudo();
cmd("pronto");                                               // o programa responde com os aparelhos, os arquivos salvos e os loops
