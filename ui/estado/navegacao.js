// Qual página está na tela e, nos Presets, na Biblioteca e nos Ajustes, qual seção. digitar: a Biblioteca abre com o campo do nome pronto.
import { sinal } from "./sinal.js";

export const nav = { pagina: "palco", secoes: { presets: "todos", biblioteca: "loops", ajustes: "audio" }, digitar: false };
export const naNavegacao = sinal(), noMenu = sinal();

// o caminho feito, uma entrada por página, com a seção em que ela ficou
let caminho = [{ pagina: nav.pagina }], onde = 0;
export const podeVoltar = () => onde > 0, podeAvancar = () => onde < caminho.length - 1;
function mostrar() { menuAberto(false); naNavegacao.avisa(); }

export function ir(pagina, secao, digitar) {
  if (pagina !== nav.pagina) { caminho = [...caminho.slice(0, onde + 1), { pagina }].slice(-50); onde = caminho.length - 1; }
  nav.pagina = pagina; nav.digitar = !!digitar;
  if (secao) nav.secoes[pagina] = secao;
  caminho[onde].secao = nav.secoes[pagina];
  mostrar();
}
function andar(n) {
  const ate = caminho[onde + n];
  if (!ate) return;
  onde += n;
  nav.pagina = ate.pagina; nav.digitar = false;
  if (ate.secao) nav.secoes[ate.pagina] = ate.secao;
  mostrar();
}
export const voltar = () => andar(-1), avancar = () => andar(1);
export function comecarEm(pagina) { ir(pagina); caminho = [caminho[onde]]; onde = 0; mostrar(); }

// o menu, que abre por cima da página
export const menu = { aberto: false };
export function menuAberto(v) { if (menu.aberto === v) return; menu.aberto = v; noMenu.avisa(); }
