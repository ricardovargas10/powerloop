// Qual página está na tela e, na Biblioteca e nos Ajustes, qual seção. digitar: a página abre com o campo do nome pronto.
import { sinal } from "./sinal.js";

export const nav = { pagina: "timbre", secoes: { biblioteca: "loops", ajustes: "audio" }, digitar: false };
export const naNavegacao = sinal();

export function ir(pagina, secao, digitar) {
  nav.pagina = pagina; nav.digitar = !!digitar;
  if (secao) nav.secoes[pagina] = secao;
  naNavegacao.avisa();
}
