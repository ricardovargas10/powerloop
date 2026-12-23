// Bateria: modo, estilo, passos, andamento e virada.
import { componente, ligarBotoes, ligarGrupos } from "./componente.js";
import { ler, mudar } from "../estado/estado.js";
import { PECAS_DA_BATERIA } from "../estado/parametros.js";
import { escolherEstilo } from "../estado/salvos.js";
import { loop, noTransporte, tocarBateria, virada } from "../estado/loop.js";
import { tap } from "../estado/atalhos.js";
import { T } from "../aparencia/textos.js";

export function bateria(base) {
  const c = componente(base), passos = c.$("steps"), casas = [];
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
    c.$("btnFill").classList.toggle("on", loop.virada);
    if (loop.passo === passo) return;
    passo = loop.passo;
    casas.forEach(l => l.forEach((casa, s) => casa.classList.toggle("now", s === passo)));
  }
  c.quando(noTransporte, andar);
  andar();
  return c;
}
