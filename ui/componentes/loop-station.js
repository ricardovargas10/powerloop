// Página Loops: nome e tamanho do loop, comandos e as faixas.
import { componente } from "./componente.js";
import { icone } from "./icones.js";
import { faixa } from "./faixa.js";
import { lista, campoLista } from "./lista.js";
import { ligarBotao } from "./controles.js";
import { loop, naLista, naFaixa, noTransporte, noMarcador, novaFaixa, novoLoop, desfazer, temSom } from "../estado/loop.js";
import { loops, nosLoops, fecharLoop, exportarLoop } from "../estado/salvos.js";
import { ir } from "../estado/navegacao.js";
import { ler, mudar, observar } from "../estado/estado.js";
import { DURACOES } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

const L = T.loop, B = L.botoes;
const html = () => `
<div class="loops">
  <div class="linha entre quebra cabeca">
    <div><h1 class="t1 corta" data-e="loopNome"></h1><p class="s num" data-e="loopResumo"></p></div>
    <div class="linha quebra" data-e="loopAcoes">${campoLista({ e: "loopDuracao", rotulo: B.duracao, classes: "lista-da-duracao", botao: "bt" })}<button class="bt q so-compacto" data-e="btnCount" title="${B.contagem[0]}" aria-label="${B.contagem[0]}">${icone("contagem")}</button><button class="bt q so-compacto" data-e="btnMetro" title="${B.metronomo[0]}" aria-label="${B.metronomo[0]}">${icone("metronomo")}</button><button class="bt q so-telefone" data-e="btnUndo" title="${B.desfazer[0]}" aria-label="${B.desfazer[0]}">${icone("desfazer")}</button>${campoLista({ e: "loopExportar", rotulo: B.exportar, classes: "dd-acoes dd-right", botao: "bt", simbolo: "exportar" })}<button class="bt" data-e="btnNovo">${B.novo}</button><button class="bt forte" data-e="btnSaveLoop">${T.loops.salvar}</button></div>
    <div class="linha quebra" data-e="loopConfirma" hidden><span class="t3">${L.descartar}</span><button class="bt forte" data-e="novoSim">${B.novo}</button><button class="bt" data-e="novoNao">${T.geral.cancelar}</button></div>
  </div>
  <div class="tracks" data-e="tracks"></div>
  <div class="linha quebra"><button class="bt" data-e="addTrack">${icone("somar")}${B.adicionar}</button><button class="bt liso" data-e="btnGravadas">${icone("importar")}${B.gravadas}</button></div>
</div>`;

export function loopStation() {
  const c = componente(html()), caixa = c.$("tracks"), minhas = new Map();
  c.ouvir(c.$("addTrack"), "click", novaFaixa);
  c.ouvir(c.$("btnUndo"), "click", desfazer);
  c.ouvir(c.$("btnSaveLoop"), "click", () => ir("biblioteca", "loops", true));
  c.ouvir(c.$("btnGravadas"), "click", () => ir("biblioteca", "gravadas"));
  ligarBotao(c, c.$("btnCount"), "loop.contagem"); ligarBotao(c, c.$("btnMetro"), "loop.metronomo");

  const X = L.exportar, exportar = c.$("loopExportar").querySelector(".dd-btn");
  c.aoRemover(lista(c.$("loopExportar"), { rotulo: () => B.exportar, opcoes: () => [{ valor: false, titulo: X.completo, sub: X.umArquivo }, { valor: true, titulo: X.separadas, sub: X.porFaixa }], escolher: o => exportarLoop(o.valor) }).remover);

  // duração da primeira gravação: com um loop gravado, ela já está definida
  const duracao = c.$("loopDuracao").querySelector(".dd-btn");
  c.aoRemover(lista(c.$("loopDuracao"), { sinais: [{ ouvir: f => observar("loop.duracao", f) }], rotulo: () => `${B.duracao}: ${L.duracoes(ler("loop.duracao"))}`, escolher: o => mudar("loop.duracao", o.valor),
    opcoes: () => DURACOES.map(n => ({ valor: n, titulo: L.duracoes(n), sub: n ? "" : L.livre, escolhida: n === ler("loop.duracao") })) }).remover);

  // loop novo: com algo gravado, confirma no próprio lugar dos botões
  const perguntar = sim => { c.$("loopAcoes").hidden = sim; c.$("loopConfirma").hidden = !sim; if (sim) c.$("novoNao").focus(); };
  const comecarOutro = () => { perguntar(false); novoLoop(); fecharLoop(); };
  c.ouvir(c.$("btnNovo"), "click", () => temSom() ? perguntar(true) : comecarOutro());
  c.ouvir(c.$("novoSim"), "click", comecarOutro); c.ouvir(c.$("novoNao"), "click", () => perguntar(false));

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
    c.$("loopNome").textContent = loops.aberto || L.atual;
    c.$("loopResumo").textContent = loop.existe ? L.resumo(loop.dur, gravadas) : L.semGravacao;
    exportar.disabled = !loop.existe; duracao.disabled = loop.existe; duracao.title = loop.existe ? L.duracaoDefinida : "";
  }
  function marcar() {
    caixa.classList.toggle("com-loop", loop.existe); caixa.classList.toggle("gravando", loop.gravando);
    caixa.style.setProperty("--pos", loop.pos);
  }
  let dur = null;
  c.quando(noTransporte, () => { if (loop.dur !== dur) { dur = loop.dur; cabeca(); } });
  c.quando(naLista, montar); c.quando(noMarcador, marcar); c.quando(nosLoops, cabeca); c.quando(naFaixa, (f, qual) => { if (qual === "estado") cabeca(); });
  montar(); marcar();
  return c;
}
