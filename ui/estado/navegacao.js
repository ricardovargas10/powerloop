// Qual página está na tela e, nos Presets, na Biblioteca e nos Ajustes, qual seção. digitar: a Biblioteca abre com o campo do nome pronto.
import { sinal } from "./sinal.js";

export const nav = { pagina: "palco", secoes: { presets: "todos", biblioteca: "loops", ajustes: "audio" }, digitar: false };
export const naNavegacao = sinal();

export function ir(pagina, secao, digitar) {
  nav.pagina = pagina; nav.digitar = !!digitar;
  if (secao) nav.secoes[pagina] = secao;
  naNavegacao.avisa();
}
