// Página Ritmo: modo, estilos, sequenciador, andamento e volume.
import { componente, ligarGrupos } from "./componente.js";
import { opcoes, regua, chave, ligarReguas, ligarChaves, pressionado } from "./controles.js";
import { icone, trocarIcone } from "./icones.js";
import { ler, mudar } from "../estado/estado.js";
import { PECAS_DA_BATERIA, MODOS_DA_BATERIA, ESTILOS } from "../estado/parametros.js";
import { escolherEstilo } from "../estado/som.js";
import { loop, noTransporte, tocarBateria, virada, andamentoDoLoop } from "../estado/loop.js";
import { tap } from "../estado/atalhos.js";
import { T } from "../aparencia/textos.js";

const B = T.bateria, MODOS = [2, 1, 0];                      // a ordem na tela: Bateria, Metrônomo e Desativada
const html = () => `
<div class="ritmo">
  <div class="linha entre quebra cabeca">
    <h1 class="t1">${T.paginas.ritmo}</h1>${opcoes("bateria.modo", MODOS.map(i => MODOS_DA_BATERIA[i]), { valores: MODOS })}
    <div class="linha quebra fim-da-linha"><button class="bt" data-e="btnFill" title="${B.dicaVirada}">${B.virada}</button><button class="bt" data-e="drPlay">${icone("tocar")}<span></span></button></div>
  </div>
  <div class="estilos" data-e="drStyles">${ESTILOS.map(e => `<button class="estilo">${e.nome}</button>`).join("")}</div>
  <section class="caixa cheia" aria-label="${B.sequenciador}">
    <div class="linha entre"><h2 class="t2">${B.sequenciador}</h2><button class="bt liso" data-e="passosPadrao">${B.restaurar}</button></div>
    <div class="steps" data-e="steps"></div>
  </section>
  <div class="colunas">
    <section class="caixa cheia" aria-label="${B.andamento}"><h2 class="t2">${B.andamento}</h2>
      <div class="linha entre andar"><button class="bt q" data-e="bpmDown" aria-label="${B.maisDevagar}">${icone("tirar")}</button><p class="num"><b data-e="bpm"></b><span class="s">BPM</span></p><button class="bt q" data-e="bpmUp" aria-label="${B.maisRapido}">${icone("somar")}</button></div>
      <div class="linha entre quebra"><span class="s">${B.compasso} 4/4</span><span class="linha quebra"><button class="bt" data-e="btnDoLoop" title="${B.dicaDoLoop}">${B.doLoop}</button><button class="bt" data-e="btnTap" title="${B.dicaTap}">${B.tap}</button></span></div>
    </section>
    <section class="caixa cheia" aria-label="${B.mixagem}"><h2 class="t2">${B.mixagem}</h2>${regua("bateria.volume", T.transporte.bateria)}${regua("metronomo.volume", T.transporte.metronomo)}
      <div class="ajuste curto"><div><p>${B.metronomo}</p><p class="xs">${B.dicaMetronomo}</p></div>${chave("loop.metronomo", B.metronomo)}</div>
    </section>
  </div>
</div>`;

export function bateria() {
  const c = componente(html()), passos = c.$("steps"), casas = [];
  PECAS_DA_BATERIA.forEach((nome, l) => {
    passos.insertAdjacentHTML("beforeend", `<span class="lane s">${nome}</span>`);
    casas[l] = Array.from({ length: 16 }, (_, s) => {
      const casa = document.createElement("button");
      casa.className = "cell" + (Math.floor(s / 4) % 2 ? " q" : ""); casa.setAttribute("aria-label", B.passo(nome, s + 1));
      casa.addEventListener("click", () => mudar("bateria.padrao", ler("bateria.padrao").map((x, i) => i === l ? x.slice(0, s) + (x[s] === "1" ? "0" : "1") + x.slice(s + 1) : x)));
      passos.appendChild(casa);
      return casa;
    });
  });
  c.observar("bateria.padrao", () => ler("bateria.padrao").forEach((x, l) => casas[l].forEach((casa, s) => { casa.classList.toggle("hit", x[s] === "1"); casa.setAttribute("aria-pressed", String(x[s] === "1")); })));
  c.ouvir(c.$("passosPadrao"), "click", () => escolherEstilo(ler("bateria.estilo")));

  ligarGrupos(c); ligarReguas(c); ligarChaves(c);
  const estilos = [...c.$("drStyles").children];
  estilos.forEach((e, i) => c.ouvir(e, "click", () => escolherEstilo(i)));
  c.observar("bateria.estilo", () => estilos.forEach((e, i) => pressionado(e, i === ler("bateria.estilo"))));

  c.observar("bateria.bpm", () => { c.$("bpm").textContent = Math.round(ler("bateria.bpm")); });
  c.ouvir(c.$("bpmDown"), "click", () => mudar("bateria.bpm", Math.round(ler("bateria.bpm")) - 1));
  c.ouvir(c.$("bpmUp"), "click", () => mudar("bateria.bpm", Math.round(ler("bateria.bpm")) + 1));
  c.ouvir(c.$("btnTap"), "click", tap); c.ouvir(c.$("btnDoLoop"), "click", andamentoDoLoop);
  c.ouvir(c.$("btnFill"), "click", virada);
  c.ouvir(c.$("drPlay"), "click", tocarBateria);

  let passo = -1, tocando = null;
  function andar() {
    if (loop.bateria !== tocando) {
      tocando = loop.bateria;
      const b = c.$("drPlay");
      b.lastElementChild.textContent = tocando ? B.parar : B.iniciar; trocarIcone(b.firstElementChild, tocando ? "pausar" : "tocar"); b.classList.toggle("on", tocando); b.classList.toggle("forte", !tocando);
    }
    c.$("btnFill").classList.toggle("on", loop.virada); c.$("btnDoLoop").disabled = !loop.existe;
    if (loop.passo === passo) return;
    passo = loop.passo;
    casas.forEach(l => l.forEach((casa, s) => casa.classList.toggle("now", s === passo)));
  }
  c.quando(noTransporte, andar);
  andar();
  return c;
}
