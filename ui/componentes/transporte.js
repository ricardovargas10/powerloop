// Barra de transporte, em todas as páginas: gravar, reproduzir, desfazer, posição, andamento, contagem, metrônomo, bateria e Master.
import { componente } from "./componente.js";
import { icone, trocarIcone } from "./icones.js";
import { tempo } from "./faixa.js";
import { pressionado, ligarBotao } from "./controles.js";
import { ler, mudar, alternar } from "../estado/estado.js";
import { loop, armada, naLista, naFaixa, noTransporte, gravarOuEncerrar, tocarOuParar, desfazer, tocarBateria } from "../estado/loop.js";
import { T } from "../aparencia/textos.js";

const X = T.transporte;
const html = () => `
<footer class="trans" aria-label="${X.nome}">
  <button class="grava" data-e="tGravar"></button>
  <button class="bt" data-e="tTocar">${icone("tocar", "tIcone")}<span class="so-tablet" data-e="tTocarTxt"></span></button>
  <button class="bt q so-tablet" data-e="tDesfazer" aria-label="${X.desfazer}" title="${X.desfazer}">${icone("desfazer")}</button>
  <span class="num t3 posicao" data-e="tPosicao" title="${X.posicao}"></span>
  <span class="trilho so-tablet" aria-hidden="true"><i data-e="tAndou"></i></span>
  <span class="batidas so-tablet" data-e="tBatidas" title="${X.compasso}"><b class="num"></b><i></i><i></i><i></i><i></i></span>
  <div class="andamento">
    <button class="bt q liso so-tablet" data-e="tMenos" aria-label="${X.diminuir}">${icone("tirar")}</button>
    <span class="num t3" data-e="tBpm"></span>
    <button class="bt q liso so-tablet" data-e="tMais" aria-label="${X.aumentar}">${icone("somar")}</button>
  </div>
  <button class="bt so-medio" data-e="tContagem" aria-label="${X.contagem}" title="${T.loop.botoes.contagem[1]}">${icone("contagem")}<span>${X.contagem}</span></button>
  <button class="bt so-medio" data-e="tMetro" aria-label="${X.metronomo}" title="${X.metronomo}">${icone("metronomo")}<span>${X.metronomo}</span></button>
  <button class="bt so-medio" data-e="tBateria" aria-label="${X.bateria}" title="${X.bateria}">${icone("ritmo")}<span>${X.bateria}</span></button>
  <label class="master so-largo"><span class="s">${X.master}</span><input type="range" data-e="volGeral" min="0" max="100" aria-label="${X.master}"><span class="num s"></span></label>
</footer>`;

// Master: o mesmo valor aqui e nos Ajustes, com o número ao lado
export function ligarMaster(c, campo) {
  c.observar("geral.volume", () => { if (+campo.value !== ler("geral.volume")) campo.value = ler("geral.volume"); campo.nextElementSibling.textContent = Math.round(ler("geral.volume")); });
  c.ouvir(campo, "input", () => mudar("geral.volume", +campo.value));
}

export function transporte() {
  const c = componente(html()), rec = c.$("tGravar");
  c.ouvir(rec, "pointerdown", e => { if (e.button === 0) gravarOuEncerrar(e); });          // no toque: é o tempo do loop
  c.ouvir(rec, "keydown", e => { if (e.key === "Enter") gravarOuEncerrar(e); });
  c.ouvir(c.$("tTocar"), "click", tocarOuParar);
  c.ouvir(c.$("tDesfazer"), "click", desfazer);
  c.ouvir(c.$("tMenos"), "click", () => mudar("bateria.bpm", Math.round(ler("bateria.bpm")) - 1));
  c.ouvir(c.$("tMais"), "click", () => mudar("bateria.bpm", Math.round(ler("bateria.bpm")) + 1));
  ligarBotao(c, c.$("tContagem"), "loop.contagem");
  c.ouvir(c.$("tMetro"), "click", () => alternar("loop.metronomo"));
  c.ouvir(c.$("tBateria"), "click", tocarBateria);
  c.observar("bateria.bpm", () => { c.$("tBpm").textContent = X.bpm(ler("bateria.bpm")); });
  c.observar("loop.metronomo", () => pressionado(c.$("tMetro"), !!ler("loop.metronomo")));
  ligarMaster(c, c.$("volGeral"));

  const [compasso, ...tempos] = c.$("tBatidas").children;
  let antes = "", gravou = false;                            // até a primeira gravação, só o Gravar e o ritmo ficam à vista
  function mostrar() {
    const ativa = loop.faixas.find(armada), posicao = ativa && ativa.estado === "contagem" ? String(ativa.contagem)
      : loop.existe ? tempo(loop.seg) + " / " + tempo(loop.dur) : tempo(ativa ? ativa.gravado : 0);
    c.$("tPosicao").textContent = posicao;
    c.$("tAndou").style.transform = `scaleX(${loop.existe ? loop.pos.toFixed(4) : 0})`;
    // compasso e tempo: gravando, tocando ou com o metrônomo ligado
    const marcando = !!(loop.compasso && (ativa ? ativa.estado !== "contagem" : loop.faixas.some(f => f.estado === "tocando") || ler("loop.metronomo")));
    compasso.textContent = marcando ? loop.compasso : "–"; tempos.forEach((p, i) => p.classList.toggle("on", marcando && loop.batida === i + 1));
    gravou = gravou || loop.existe || !!ativa;
    c.el.classList.toggle("sem-loop", !gravou); c.$("tBatidas").classList.toggle("marca", marcando);
    const agora = [!!ativa, loop.tocando, loop.bateria].join();
    if (agora === antes) return;
    antes = agora;
    pressionado(rec, !!ativa); rec.setAttribute("aria-label", ativa ? X.encerrar : X.gravar); rec.title = ativa ? X.encerrar : X.gravar;
    const rotulo = loop.tocando ? X.parar : X.reproduzir;
    trocarIcone(c.$("tIcone"), loop.tocando ? "pausar" : "tocar"); c.$("tTocarTxt").textContent = rotulo; c.$("tTocar").setAttribute("aria-label", rotulo);
    pressionado(c.$("tBateria"), loop.bateria);
  }
  c.quando(noTransporte, mostrar); c.quando(naLista, mostrar); c.quando(naFaixa, mostrar);
  mostrar();
  return c;
}
