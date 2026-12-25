// Qual janela flutuante está aberta ("afinador", "sincronia", "inicio", "licencas", "salvar", "salvarLoop" ou "feedback", uma por vez) e os avisos do rodapé.
import { sinal } from "./sinal.js";
import { cmd, ouvir } from "./ponte.js";
import { T } from "../aparencia/textos.js";

export const janelas = { aberta: null };
export const nasJanelas = sinal(), nosAvisos = sinal();

export function abrir(qual) {
  if (janelas.aberta === qual) return;
  if (janelas.aberta === "afinador") cmd("afinador", false);
  if (qual === "afinador") cmd("afinador", true);                 // o instrumento fica mudo
  janelas.aberta = qual;
  nasJanelas.avisa();
}
export function fechar() {
  if (!janelas.aberta) return;
  if (janelas.aberta === "afinador") cmd("afinador", false);
  janelas.aberta = null;
  nasJanelas.avisa();
}
window.addEventListener("beforeunload", () => cmd("afinador", false));

// aviso com ou sem Desfazer; aoSumir roda se a pessoa não desfizer. botao: outro nome para o botão, quando ele não desfaz
export const avisar = (texto, desfazer, aoSumir, botao) => nosAvisos.avisa(texto, desfazer, aoSumir, botao);
ouvir("aviso", codigo => avisar(T.programa[codigo] || codigo));
