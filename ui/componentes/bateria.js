// Bateria: modo, estilo, passos, andamento e virada.
import { componente, ligarBotoes, ligarGrupos, tecla } from "./componente.js";
import { ler, mudar } from "../estado/estado.js";
import { PECAS_DA_BATERIA, MODOS_DA_BATERIA, ESTILOS } from "../estado/parametros.js";
import { escolherEstilo } from "../estado/salvos.js";
import { loop, noTransporte, tocarBateria, virada } from "../estado/loop.js";
import { tap } from "../estado/atalhos.js";
import { icone } from "./icones.js";
import { caixa, giratorio, botoes, pisar } from "./caixa.js";
import { T } from "../aparencia/textos.js";

const B = T.bateria;
const html = () => caixa({ classes: "drums", corpo: `
  <div class="dr-grid">
    <div class="dr-left">
      <div class="dr-head"><div><div class="p-title">${B.titulo}</div><div class="p-sub">${B.sub}</div></div>
        <div class="led-box dr-led" data-e="drLed"><span class="led"></span><span class="led-txt"></span></div></div>
      ${botoes("bateria.modo", MODOS_DA_BATERIA)}
      <div class="dr-bpm">
        <button class="btn" data-e="bpmDown" title="${B.maisDevagar}" aria-label="${B.maisDevagar}">${icone("tirar")}</button>
        <div class="lcd"><div><small>${B.andamento}</small><b data-e="bpm"></b></div><div><small>${B.compasso}</small><b>4/4</b></div></div>
        <button class="btn" data-e="bpmUp" title="${B.maisRapido}" aria-label="${B.maisRapido}">${icone("somar")}</button>
      </div>
      <button class="btn dr-tap" data-e="btnTap" title="${B.dicaTap}">${B.tap} ${tecla("tap")}</button>
    </div>
    <div>
      <div class="dr-styles" data-e="drStyles">${ESTILOS.map(e => `<span class="chip">${e.nome}</span>`).join("")}</div>
      <div class="steps" data-e="steps"></div>
      <div class="beats"><span></span>${Array.from({ length: 16 }, (_, i) => `<span>${i % 4 ? "" : i / 4 + 1}</span>`).join("")}</div>
    </div>
    <div class="dr-right">
      ${giratorio("bateria.volume", B.volume, "knob sm")}
      <button class="btn" data-e="btnFill" title="${B.dicaVirada}">${B.virada} ${tecla("virada")}</button>
      ${pisar({ e: "drPlay", rotulo: B.iniciar, atalho: "bateria" })}
    </div>
  </div>` });

export function bateria() {
  const c = componente(html()), passos = c.$("steps"), casas = [];
  PECAS_DA_BATERIA.forEach((nome, l) => {
    passos.insertAdjacentHTML("beforeend", `<div class="lane">${nome}</div>`);
    casas[l] = Array.from({ length: 16 }, (_, s) => {
      const casa = document.createElement("div");
      casa.className = "cell" + (Math.floor(s / 4) % 2 ? " q" : "");
      casa.addEventListener("click", () => mudar("bateria.padrao", ler("bateria.padrao").map((x, i) => i === l ? x.slice(0, s) + (x[s] === "1" ? "0" : "1") + x.slice(s + 1) : x)));
      passos.appendChild(casa);
      return casa;
    });
  });
  c.observar("bateria.padrao", () => ler("bateria.padrao").forEach((x, l) => casas[l].forEach((casa, s) => casa.classList.toggle("hit", x[s] === "1"))));

  ligarBotoes(c); ligarGrupos(c);
  const estilos = [...c.$("drStyles").children];
  estilos.forEach((e, i) => c.ouvir(e, "click", () => escolherEstilo(i)));
  c.observar("bateria.estilo", () => estilos.forEach((e, i) => e.classList.toggle("on", i === ler("bateria.estilo"))));

  c.observar("bateria.bpm", () => { c.$("bpm").textContent = ler("bateria.bpm"); });
  c.ouvir(c.$("bpmDown"), "click", () => mudar("bateria.bpm", ler("bateria.bpm") - 1));
  c.ouvir(c.$("bpmUp"), "click", () => mudar("bateria.bpm", ler("bateria.bpm") + 1));
  c.ouvir(c.$("btnTap"), "click", tap);
  c.ouvir(c.$("btnFill"), "click", virada);
  c.ouvir(c.$("drPlay"), "click", tocarBateria);

  let passo = -1;
  function andar() {
    const luz = c.$("drLed");
    luz.classList.toggle("on", loop.bateria);
    luz.querySelector(".led-txt").textContent = loop.bateria ? T.bateria.tocando : T.bateria.parada;
    c.el.classList.toggle("parada", !loop.bateria);
    const play = c.$("drPlay"), rotulo = loop.bateria ? B.parar : B.iniciar;
    play.setAttribute("aria-label", rotulo); play.nextElementSibling.firstElementChild.textContent = rotulo;
    c.$("btnFill").classList.toggle("on", loop.virada);
    if (loop.passo === passo) return;
    passo = loop.passo;
    casas.forEach(l => l.forEach((casa, s) => casa.classList.toggle("now", s === passo)));
  }
  c.quando(noTransporte, andar);
  andar();
  return c;
}
