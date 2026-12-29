// Um loop salvo: nome, faixas, duração, data e Abrir. A mesma linha na Biblioteca e na página Loops.
import { linha, quando, segundos } from "./linha.js";
import { loops, abrirLoop, antesDeFechar } from "../estado/salvos.js";
import { T } from "../aparencia/textos.js";

const L = T.loops;

// acoes(linha): as do menu, quando houver
export function loopSalvo(x, acoes) {
  const aberto = x.nome === loops.aberto;
  return linha({
    nome: x.nome, detalhe: [L.faixas(x.faixas), segundos(x.seg)].filter(Boolean).join(", "), lado: aberto ? L.abertoAgora : quando(x.data), capa: "capa-loop", marcada: aberto,
    acao: ["abrir", L.botaoAbrir, () => antesDeFechar(() => abrirLoop(x.nome))], acoes
  });
}
