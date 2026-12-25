// Qual página está na tela e, nos Presets, nos Pedais, na Biblioteca e nos Ajustes, qual seção.
import { sinal } from "./sinal.js";

export const nav = { pagina: "palco", secoes: { presets: "todos", pedais: "meus", biblioteca: "loops", ajustes: "audio" } };
export const naNavegacao = sinal();

// o caminho feito, uma entrada por página, com a seção em que ela ficou
let caminho = [{ pagina: nav.pagina }], onde = 0;
export const podeVoltar = () => onde > 0, podeAvancar = () => onde < caminho.length - 1;

export function ir(pagina, secao) {
  if (pagina !== nav.pagina) { caminho = [...caminho.slice(0, onde + 1), { pagina }].slice(-50); onde = caminho.length - 1; }
  nav.pagina = pagina;
  if (secao) nav.secoes[pagina] = secao;
  caminho[onde].secao = nav.secoes[pagina];
  naNavegacao.avisa();
}
function andar(n) {
  const ate = caminho[onde + n];
  if (!ate) return;
  onde += n;
  nav.pagina = ate.pagina;
  if (ate.secao) nav.secoes[ate.pagina] = ate.secao;
  naNavegacao.avisa();
}
export const voltar = () => andar(-1), avancar = () => andar(1);
export function comecarEm(pagina) { ir(pagina); caminho = [caminho[onde]]; onde = 0; naNavegacao.avisa(); }
