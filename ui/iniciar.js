// Abre o app: monta as páginas e as janelas, liga o teclado e pede ao programa o que está salvo.
import { telaPrincipal } from "./telas/principal.js";
import { afinador } from "./componentes/afinador.js";
import { janelaSincronia } from "./componentes/janela-sincronia.js";
import { janelaInicio } from "./componentes/janela-inicio.js";
import { janelaLicencas } from "./componentes/janela-licencas.js";
import { janelaSalvar, janelaSalvarLoop } from "./componentes/janela-salvar.js";
import { janelaFeedback } from "./componentes/janela-feedback.js";
import { aviso } from "./componentes/aviso.js";
import { mandarTudo } from "./estado/estado.js";
import { comecar } from "./estado/loop.js";
import { mandarReceitas } from "./estado/cadeia.js";
import { lerPlugins } from "./estado/plugins.js";
import { ligarReverbDaVoz } from "./estado/voz-reverb.js";
import { lerSalvos } from "./estado/salvos.js";
import { lerAtalhos, ligarTeclado } from "./estado/atalhos.js";
import { cmd, ouvir } from "./estado/ponte.js";
import { semNavegador } from "./estado/navegador.js";

comecar();
document.body.append(telaPrincipal(), afinador().el, janelaSincronia().el, janelaInicio().el, janelaLicencas().el, janelaSalvar().el, janelaSalvarLoop().el, janelaFeedback().el, aviso().el);
semNavegador(); ligarTeclado();

ouvir("dados", d => { lerPlugins(d.plugins, !Object.keys(d).length); lerAtalhos(d); lerSalvos(d); });
mandarReceitas(); mandarTudo(); ligarReverbDaVoz();
cmd("pronto");                                               // o programa responde com os aparelhos, os arquivos salvos e os loops
