// O próprio programa: a versão e a tela cheia.
import { cmd, ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";

export const programa = { cheia: false, versao: "" };
export const noPrograma = sinal();
export const trocarTelaCheia = () => cmd("telaCheia");
ouvir("janela", d => { programa.cheia = d.telaCheia; programa.versao = d.versao; noPrograma.avisa(); });
