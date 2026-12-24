// Medidor de nível: de −60 a 0 dB, com queda suave. qual: "guitarra", "voz", "saida", "transmissao" ou uma função que escolhe uma delas
import { componente } from "./componente.js";
import { nosNiveis } from "../estado/aparelhos.js";

export function medidor(qual) {
  const c = componente(`<span class="nivel" aria-hidden="true"><i></i></span>`), barra = c.el.firstElementChild;
  let nivel = 0;
  c.quando(nosNiveis, d => {
    const v = d[typeof qual === "function" ? qual() : qual], db = v > 0 ? 20 * Math.log10(v) : -100;
    nivel = Math.max(Math.max(0, Math.min(100, (db + 60) / 60 * 100)), nivel - 4);
    barra.style.transform = `scaleX(${(nivel / 100).toFixed(3)})`;
    c.el.classList.toggle("alto", nivel > 85); c.el.classList.toggle("cheio", nivel > 97);
  });
  return c;
}
