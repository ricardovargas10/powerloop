// Abre o app: monta as páginas e as janelas, liga o teclado e pede ao programa o que está salvo.
import { telaPrincipal } from "./telas/principal.js";
import { afinador } from "./componentes/afinador.js";
import { janelaSincronia } from "./componentes/janela-sincronia.js";
import { janelaInicio } from "./componentes/janela-inicio.js";
import { janelaLicencas } from "./componentes/janela-licencas.js";
import { janelaSalvar } from "./componentes/janela-salvar.js";
import { aviso } from "./componentes/aviso.js";
import { mandarTudo } from "./estado/estado.js";
import { comecar } from "./estado/loop.js";
import { lerSalvos } from "./estado/salvos.js";
import { lerAtalhos, ligarTeclado } from "./estado/atalhos.js";
import { cmd, ouvir } from "./estado/ponte.js";
import { semNavegador } from "./estado/navegador.js";

comecar();
document.body.append(telaPrincipal(), afinador().el, janelaSincronia().el, janelaInicio().el, janelaLicencas().el, janelaSalvar().el, aviso().el);
semNavegador(); ligarTeclado();

ouvir("dados", d => { lerAtalhos(d); lerSalvos(d); });
mandarTudo();
cmd("pronto");                                               // o programa responde com os aparelhos, os arquivos salvos e os loops
