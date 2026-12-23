// Abre o app: monta a tela e as janelas, liga o teclado e pede ao programa o que está salvo.
import { telaPrincipal } from "./telas/principal.js";
import { janelaMenu } from "./componentes/janela-menu.js";
import { afinador } from "./componentes/afinador.js";
import { janelaSincronia } from "./componentes/janela-sincronia.js";
import { aviso } from "./componentes/aviso.js";
import { mandarTudo } from "./estado/estado.js";
import { comecar } from "./estado/loop.js";
import { lerSalvos } from "./estado/salvos.js";
import { lerAtalhos, ligarTeclado } from "./estado/atalhos.js";
import { cmd, ouvir } from "./estado/ponte.js";

comecar();
document.body.append(telaPrincipal(), afinador().el, janelaMenu().el, janelaSincronia().el, aviso().el);
ligarTeclado();

ouvir("dados", d => { lerAtalhos(d); lerSalvos(d); });
mandarTudo();
cmd("pronto");                                               // o programa responde com os aparelhos, os arquivos salvos e os loops
