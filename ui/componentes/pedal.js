// Pedal: um só, para todos os da lista PEDAIS.
import { componente, ligarBotoes, ligarGrupos, ligarLuz } from "./componente.js";
import { ler, alternar } from "../estado/estado.js";
import { T } from "../aparencia/textos.js";

export function pedal(p, base) {
  const c = componente(base), id = p.id + ".on", seguindo = c.el.querySelector(".sync");
  ligarBotoes(c); ligarGrupos(c); ligarLuz(c, id);
  c.ouvir(c.el.querySelector(".fs"), "click", () => alternar(id));
  if (seguindo) c.observar("bateria.bpm", () => { seguindo.lastChild.textContent = T.bateria.seguindo(ler("bateria.bpm")); });
  return c;
}
