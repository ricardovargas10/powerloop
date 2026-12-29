// Página Loops: nome e tamanho do loop, se falta salvar, comandos e as faixas. Com o loop fechado, os salvos para abrir e o Novo loop.
import { componente } from "./componente.js";
import { icone } from "./icones.js";
import { faixa } from "./faixa.js";
import { lista, campoLista } from "./lista.js";
import { ligarBotao } from "./controles.js";
import { vazio } from "./linha.js";
import { loopSalvo } from "./loop-salvo.js";
import { loop, naLista, naFaixa, noTransporte, noMarcador, novaFaixa, novaFaixaDeVoz, desfazer, temSom } from "../estado/loop.js";
import { loops, nosLoops, comecarLoop, fecharLoop, exportarLoop, porSalvar } from "../estado/salvos.js";
import { abrir } from "../estado/janelas.js";
import { ir } from "../estado/navegacao.js";
import { ler, mudar, observar } from "../estado/estado.js";
import { DURACOES } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

const L = T.loop, B = L.botoes;
const html = () => `
<div class="loops">
  <div class="linha entre quebra cabeca">
    <div><h1 class="t1 corta" data-e="loopNome"></h1><p class="s num"><span data-e="loopResumo"></span><span class="por-salvar" data-e="loopPorSalvar">${L.porSalvar}</span></p></div>
    <div class="linha quebra" data-e="loopAcoes">${campoLista({ e: "loopDuracao", rotulo: B.duracao, classes: "lista-da-duracao com-loop-aberto", botao: "bt" })}<button class="bt q so-compacto com-loop-aberto" data-e="btnCount" title="${B.contagem[0]}" aria-label="${B.contagem[0]}">${icone("contagem")}</button><button class="bt q so-compacto com-loop-aberto" data-e="btnMetro" title="${B.metronomo[0]}" aria-label="${B.metronomo[0]}">${icone("metronomo")}</button><button class="bt q so-telefone com-loop-aberto" data-e="btnUndo" title="${B.desfazer[0]}" aria-label="${B.desfazer[0]}">${icone("desfazer")}</button>${campoLista({ e: "loopExportar", rotulo: B.exportar, classes: "dd-acoes dd-right com-loop-aberto", botao: "bt", simbolo: "exportar" })}<button class="bt com-loop-aberto" data-e="btnFechar">${B.fechar}</button><button class="bt" data-e="btnNovo">${B.novo}</button><button class="bt forte com-loop-aberto" data-e="btnSaveLoop">${T.loops.salvar}</button></div>
  </div>
  <div class="tracks com-loop-aberto" data-e="tracks"></div>
  <div class="linha quebra com-loop-aberto"><button class="bt" data-e="addTrack">${icone("somar")}${B.adicionar}</button><button class="bt" data-e="addVoz">${icone("voz")}${B.adicionarVoz}</button><button class="bt liso" data-e="btnGravadas">${icone("importar")}${B.gravadas}</button></div>
  <section class="caixa cheia" data-e="salvos" hidden><h2 class="t2">${T.loops.salvos}</h2><div class="m-list" data-e="salvosList"></div></section>
</div>`;

export function loopStation() {
  const c = componente(html()), caixa = c.$("tracks"), minhas = new Map();
  c.ouvir(c.$("addTrack"), "click", () => novaFaixa()); c.ouvir(c.$("addVoz"), "click", novaFaixaDeVoz);
  c.ouvir(c.$("btnUndo"), "click", desfazer);
  c.ouvir(c.$("btnSaveLoop"), "click", () => abrir("salvarLoop"));
  c.ouvir(c.$("btnGravadas"), "click", () => ir("biblioteca", "gravadas"));
  ligarBotao(c, c.$("btnCount"), "loop.contagem"); ligarBotao(c, c.$("btnMetro"), "loop.metronomo");

  const X = L.exportar, exportar = c.$("loopExportar").querySelector(".dd-btn");
  c.aoRemover(lista(c.$("loopExportar"), { rotulo: () => B.exportar, opcoes: () => [{ valor: false, titulo: X.completo, sub: X.umArquivo }, { valor: true, titulo: X.separadas, sub: X.porFaixa }], escolher: o => exportarLoop(o.valor) }).remover);

  // duração da primeira gravação: com um loop gravado, ela já está definida
  const duracao = c.$("loopDuracao").querySelector(".dd-btn");
  c.aoRemover(lista(c.$("loopDuracao"), { sinais: [{ ouvir: f => observar("loop.duracao", f) }], rotulo: () => `${B.duracao}: ${L.duracoes(ler("loop.duracao"))}`, escolher: o => mudar("loop.duracao", o.valor),
    opcoes: () => DURACOES.map(n => ({ valor: n, titulo: L.duracoes(n), sub: n ? "" : L.livre, escolhida: n === ler("loop.duracao") })) }).remover);

  c.ouvir(c.$("btnNovo"), "click", comecarLoop); c.ouvir(c.$("btnFechar"), "click", fecharLoop);

  // com o loop fechado: os salvos, prontos para abrir
  let salvos = [];
  function listarSalvos() {
    salvos.splice(0).forEach(x => x.remover());
    c.$("salvos").hidden = !loops.fechado;
    if (!loops.fechado) return;
    salvos = loops.lista.map(x => loopSalvo(x));
    c.$("salvosList").innerHTML = salvos.length ? "" : vazio(T.loops.vazio, "", T.loops.comoSalvar);
    c.$("salvosList").append(...salvos.map(x => x.el));
  }
  c.aoRemover(() => salvos.forEach(x => x.remover()));

  // as faixas da lista, na ordem dela
  function montar() {
    for (const [f, comp] of minhas) if (!loop.faixas.includes(f)) { comp.remover(); minhas.delete(f); }
    loop.faixas.forEach((f, i) => {
      if (!minhas.has(f)) minhas.set(f, faixa(f));
      const el = minhas.get(f).el;
      if (caixa.children[i] !== el) caixa.insertBefore(el, caixa.children[i] || null);
    });
    cabeca();
  }
  c.aoRemover(() => minhas.forEach(x => x.remover()));
  function cabeca() {
    const gravadas = loop.faixas.filter(f => f.estado !== "vazia").length;
    c.el.classList.toggle("fechado", loops.fechado); c.$("btnNovo").classList.toggle("forte", loops.fechado); c.$("btnFechar").hidden = !temSom() && !loops.aberto;
    c.$("loopNome").textContent = loops.fechado ? T.paginas.loops : loops.aberto || L.atual;
    c.$("loopResumo").textContent = loops.fechado ? L.nenhumAberto : loop.existe ? L.resumo(loop.dur, gravadas) : L.semGravacao;
    const falta = porSalvar(), salvar = c.$("btnSaveLoop");
    c.$("loopPorSalvar").hidden = !falta; salvar.disabled = !temSom(); salvar.classList.toggle("forte", falta || !temSom());
    exportar.disabled = !loop.existe; duracao.disabled = loop.existe; duracao.title = loop.existe ? L.duracaoDefinida : "";
  }
  function marcar() {
    caixa.classList.toggle("com-loop", loop.existe); caixa.classList.toggle("gravando", loop.gravando);
    caixa.style.setProperty("--pos", loop.pos);
  }
  let dur = null;
  c.quando(noTransporte, () => { if (loop.dur !== dur) { dur = loop.dur; cabeca(); } });
  c.quando(naLista, montar); c.quando(noMarcador, marcar); c.quando(nosLoops, () => { listarSalvos(); cabeca(); }); c.quando(naFaixa, (f, qual) => { if (qual === "estado") cabeca(); });
  listarSalvos(); montar(); marcar();
  return c;
}
