// Qual janela flutuante está aberta ("menu" ou "afinador", uma por vez) e os avisos do rodapé.
import { sinal } from "./sinal.js";
import { cmd, ouvir } from "./ponte.js";
import { T } from "../aparencia/textos.js";

export const janelas = { aberta: null, aba: "sons", digitar: false };
export const nasJanelas = sinal(), nosAvisos = sinal();

export function abrir(qual, aba, digitar) {
  if (janelas.aberta === "afinador" && qual !== "afinador") cmd("afinador", false);
  if (qual === "afinador" && janelas.aberta !== "afinador") cmd("afinador", true);      // o instrumento fica mudo
  Object.assign(janelas, { aberta: qual, aba: aba || janelas.aba, digitar: !!digitar });
  nasJanelas.avisa();
}
export function fechar() {
  if (!janelas.aberta) return;
  if (janelas.aberta === "afinador") cmd("afinador", false);
  janelas.aberta = null;
  nasJanelas.avisa();
}
window.addEventListener("beforeunload", () => cmd("afinador", false));

// aviso com ou sem Desfazer; aoSumir roda se a pessoa não desfizer
export const avisar = (texto, desfazer, aoSumir) => nosAvisos.avisa(texto, desfazer, aoSumir);
ouvir("aviso", codigo => avisar(T.programa[codigo] || codigo));
