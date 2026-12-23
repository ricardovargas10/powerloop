// Loop Station: visor, comandos e as faixas.
import { componente, tecla } from "./componente.js";
import { caixa as equipamento } from "./caixa.js";
import { faixa, tempo } from "./faixa.js";
import { ler, alternar } from "../estado/estado.js";
import { loop, naLista, noTransporte, noMarcador, numeroDa, faixaPorId, novaFaixa, desfazer, tocarOuParar } from "../estado/loop.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const L = T.loop, B = L.botoes;
const botao = (e, texto, dica, acao) => `<button class="btn" data-e="${e}"${dica ? ` title="${dica}"` : ""}>${texto}${acao ? " " + tecla(acao) : ""}</button>`;
const html = () => equipamento({ classes: "looper on", topo: L.topo, titulo: L.titulo, sub: L.sub,
  direita: `
  <div class="lp-master">
    <div class="lcd">
      <div><small>${L.visor.faixa}</small><b data-e="lcdTrack">—</b></div>
      <div><small>${L.visor.tempo}</small><b data-e="clock">0:00</b></div>
      <div><small>${L.visor.compasso}<span class="lcd-tempos" data-e="lcdTempos"><i></i><i></i><i></i><i></i></span></small><b data-e="lcdCompasso">—</b></div>
    </div>
    ${botao("btnCount", ...B.contagem)}${botao("btnMetro", ...B.metronomo)}${botao("btnUndo", ...B.desfazer, "desfazer")}
    ${botao("btnStopAll", `<span data-e="stopAllTxt">${L.tocar}</span>`, "", "pararTudo")}
    ${botao("btnGravadas", ...B.gravadas)}${botao("btnSaveLoop", ...B.salvar)}
  </div>`,
  corpo: `<div class="tracks" data-e="tracks"></div><div class="add-track" data-e="addTrack">${B.adicionar}</div>` });

export function loopStation() {
  const c = componente(html()), caixa = c.$("tracks"), minhas = new Map();
  c.ouvir(c.$("addTrack"), "click", novaFaixa);
  c.ouvir(c.$("btnUndo"), "click", desfazer);
  c.ouvir(c.$("btnStopAll"), "click", tocarOuParar);
  c.ouvir(c.$("btnSaveLoop"), "click", () => abrir("menu", "loops", true));
  c.ouvir(c.$("btnGravadas"), "click", () => abrir("menu", "gravadas"));
  [["btnCount", "loop.contagem"], ["btnMetro", "loop.metronomo"]].forEach(([e, id]) => {
    c.ouvir(c.$(e), "click", () => alternar(id));
    c.observar(id, () => c.$(e).classList.toggle("on", !!ler(id)));
  });

  // as faixas da lista, na ordem dela
  function montar() {
    for (const [f, comp] of minhas) if (!loop.faixas.includes(f)) { comp.remover(); minhas.delete(f); }
    loop.faixas.forEach((f, i) => {
      if (!minhas.has(f)) minhas.set(f, faixa(f));
      const el = minhas.get(f).el;
      if (caixa.children[i] !== el) caixa.insertBefore(el, caixa.children[i] || null);
    });
    medir();
  }
  // onde a onda começa e a largura dela dentro da faixa (igual em todas): o marcador é uma linha só, que cada faixa desenha em parte
  function medir() {
    const w = caixa.querySelector(".track:not(.cortando) .wave");
    if (!w) return;
    caixa.style.setProperty("--onda-x", w.offsetLeft + w.clientLeft + "px"); caixa.style.setProperty("--onda-l", w.clientWidth + "px"); caixa.style.setProperty("--onda-y", w.offsetTop + "px");
  }
  const tamanho = new ResizeObserver(medir);
  tamanho.observe(caixa);
  c.aoRemover(() => { tamanho.disconnect(); minhas.forEach(x => x.remover()); });
  c.ouvir(caixa, "medir", medir);

  function marcar() {
    caixa.classList.toggle("com-loop", loop.existe); caixa.classList.toggle("gravando", loop.gravando);
    caixa.style.setProperty("--pos", loop.pos);
  }
  const pontos = [...c.$("lcdTempos").children];
  function visor() {
    c.$("stopAllTxt").textContent = loop.tocando ? T.loop.parar : T.loop.tocar;
    const f = faixaPorId(loop.ultima) || loop.faixas.find(x => x.estado === "gravando" || x.estado === "tocando");
    c.$("lcdTrack").textContent = f ? numeroDa(f) : "—";
    c.$("clock").textContent = f && f.estado === "contagem" ? String(f.contagem) : loop.existe ? tempo(loop.seg) : f ? tempo(f.gravado) : "0:00";
    // compasso: gravando, tocando ou com o metrônomo ligado (na contagem, o Tempo já mostra o número)
    const marcando = (loop.faixas.some(x => x.estado === "gravando" || x.estado === "tocando") || ler("loop.metronomo")) && !loop.faixas.some(x => x.estado === "contagem");
    c.$("lcdCompasso").textContent = marcando && loop.compasso ? loop.compasso : "—";
    pontos.forEach((p, i) => p.classList.toggle("on", !!marcando && loop.batida === i + 1));
  }
  c.quando(naLista, montar); c.quando(noMarcador, marcar); c.quando(noTransporte, visor);
  montar(); marcar(); visor();
  return c;
}
