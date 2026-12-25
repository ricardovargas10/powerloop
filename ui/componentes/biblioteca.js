// Página Biblioteca: só o que a pessoa salvou com nome. Loops salvos, as gravações de cada um e o lugar das músicas.
import { componente } from "./componente.js";
import { linha, vazio, quando, segundos, filtros, ligarBusca, marcarAbas } from "./linha.js";
import { emBreve } from "./em-breve.js";
import { loops, nosLoops, pedirLoops, salvarLoop, abrirLoop, renomearLoop, excluirLoop, antesDeFechar, porSalvar } from "../estado/salvos.js";
import { adicionarGravada, naFaixa, naLista } from "../estado/loop.js";
import { abrir } from "../estado/janelas.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

const B = T.biblioteca, L = T.loops, G = T.geral;
const html = () => `
<div class="pilha">
  <div class="linha entre quebra cabeca"><h1 class="t1">${T.paginas.biblioteca}</h1><button class="bt forte" data-e="loopNovo">${L.salvar}</button></div>
  ${filtros(B.abas, "bibliotecaBusca", B.buscar)}
  <div class="m-list" data-e="loopList"></div>
  <div class="m-list" data-e="gravadasList"></div>
  <p class="xs pasta" data-e="loopsPath"></p>
</div>`;

const CAPAS = ["capa-guitarra", "capa-baixo", "capa-violao", "capa-voz"];

export function biblioteca() {
  const c = componente(html()), listas = { loops: c.$("loopList"), gravadas: c.$("gravadasList") }, busca = ligarBusca(c, "bibliotecaBusca", () => desenhar());
  const breve = emBreve(B.musicas, B.textoMusicas);
  c.el.append(c.usar(breve));
  let linhas = [];

  const montar = {
    loops: () => loops.lista.filter(x => busca.acha(x.nome)).map(x => {
      const aberto = x.nome === loops.aberto;
      return linha({
        nome: x.nome, detalhe: [L.faixas(x.faixas), segundos(x.seg)].filter(Boolean).join(", "), lado: aberto ? L.abertoAgora : quando(x.data), capa: "capa-loop", marcada: aberto,
        acao: ["abrir", L.botaoAbrir, () => antesDeFechar(() => abrirLoop(x.nome))],
        acoes: l => [
          { titulo: G.substituir, sub: L.dicaPorCima, valor: () => l.confirmar(L.trocar(x.nome), G.substituir, () => salvarLoop(x.nome, true)) },
          { titulo: G.renomear, valor: () => l.renomear(x.nome, v => renomearLoop(x.nome, v)) },
          { titulo: G.excluir, perigo: true, valor: () => l.confirmar(L.excluir(x.nome), G.excluir, () => excluirLoop(x.nome)) }]
      });
    }),
    gravadas: () => loops.lista.flatMap(x => (x.gravadas || []).filter(f => busca.acha(f.nome, x.nome, INSTRUMENTOS[f.instrumento] || "")).map(f => linha({
      nome: f.nome, detalhe: [INSTRUMENTOS[f.instrumento] || INSTRUMENTOS[0], segundos(x.seg)].filter(Boolean).join(", "), lado: x.nome, capa: CAPAS[f.instrumento] || CAPAS[0],
      acao: ["adicionar", T.gravadas.adicionar, () => adicionarGravada(x.nome, f.indice), T.gravadas.dicaAdicionar]
    })))
  };
  const VAZIO = { loops: L.vazio, gravadas: T.gravadas.vazio };
  const salvar = () => { c.$("loopNovo").hidden = !porSalvar(); };
  const naTela = () => nav.pagina === "biblioteca" ? nav.secoes.biblioteca : null;
  function desenhar() {
    const aba = nav.secoes.biblioteca, musicas = aba === "musicas";
    marcarAbas(c, aba);
    breve.el.hidden = !musicas; busca.lugar.hidden = musicas;
    Object.entries(listas).forEach(([id, el]) => { el.hidden = id !== aba; });
    c.$("loopsPath").textContent = aba === "loops" && loops.pasta ? L.pasta + ": " + loops.pasta : "";
    linhas.splice(0).forEach(x => x.remover());
    Object.values(listas).forEach(el => { el.innerHTML = ""; });
    if (musicas) return;
    linhas = montar[aba]();
    listas[aba].append(...linhas.map(x => x.el));
    if (linhas.length) return;
    listas[aba].innerHTML = busca.vazia() ? vazio(VAZIO[aba], "", L.comoSalvar) : vazio(B.nada, B.limpar);
    const limpar = listas[aba].querySelector('[data-a="limpar"]');
    if (limpar) limpar.addEventListener("click", busca.limpar);
  }
  c.aoRemover(() => linhas.forEach(x => x.remover()));
  let antes = null;
  c.quando(naNavegacao, () => {
    const agora = naTela();
    if (agora && agora !== antes) { desenhar(); pedirLoops(); }
    antes = agora;
  });
  c.quando(nosLoops, () => { salvar(); if (naTela()) desenhar(); });
  c.quando(naLista, salvar); c.quando(naFaixa, (f, qual) => { if (qual === "estado") salvar(); });
  c.ouvir(c.$("loopNovo"), "click", () => abrir("salvarLoop"));
  c.el.querySelectorAll("[data-aba]").forEach(b => c.ouvir(b, "click", () => ir("biblioteca", b.dataset.aba)));
  desenhar(); salvar();
  return c;
}
