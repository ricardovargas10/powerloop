// Pedal: um só, para todos os da lista PEDAIS.
import { componente, ligarBotoes, ligarGrupos, ligarLuz } from "./componente.js";
import { ler, alternar } from "../estado/estado.js";
import { caixa, giratorios, botoes, pisar } from "./caixa.js";
import { T } from "../aparencia/textos.js";

const html = p => caixa({
  classes: "p-" + p.id, topo: T.pedal.topo, titulo: p.nome, sub: p.sub,
  corpo: (p.modo ? botoes(p.id + ".modo", p.modo.opcoes, "p-seg", p.modo.dica) : "") + (p.segueBateria ? `<div class="sync"><span class="led sm lit"></span> </div>` : "") +
    giratorios(p.id + ".", p.controles, Math.min(3, p.controles.length)) + pisar({ rotulo: T.pedal.pisar })
});

export function pedal(p) {
  const c = componente(html(p)), id = p.id + ".on", seguindo = c.el.querySelector(".sync");
  ligarBotoes(c); ligarGrupos(c); ligarLuz(c, id);
  c.ouvir(c.el.querySelector(".fs"), "click", () => alternar(id));
  if (seguindo) c.observar("bateria.bpm", () => { seguindo.lastChild.textContent = T.bateria.seguindo(ler("bateria.bpm")); });
  return c;
}
