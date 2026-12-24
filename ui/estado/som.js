// O som atual: o que entra em um preset, e como ele volta.
// Formato (o mesmo desde a 0.1, para qualquer versão abrir o que outra salvou):
//   { versao, knobs: { "gate.limite": 45, … }, grupos: { "wah.modo": 0, bateriaModo, bateriaEstilo, instrumento, … }, padrao: [3 linhas], bpm, pedais: { "gate.on": true, … },
//     cadeia: os pedais da pedaleira (desde a 0.4.2; sem ela, ficam os ligados) }
// Um campo novo entra sem mudar os que existem. Se um dia o sentido de um campo mudar, sobe a VERSAO e converte em atualizar().
import { PARAMETROS, ESTILOS, PEDAIS } from "./parametros.js";
import { ler, mudar } from "./estado.js";
import { VERSAO, casa } from "./guardar.js";

export const somDaBateria = () => ({
  knobs: { "bateria.volume": casa(ler("bateria.volume")) }, grupos: { bateriaModo: ler("bateria.modo"), bateriaEstilo: ler("bateria.estilo") },
  padrao: [...ler("bateria.padrao")], bpm: ler("bateria.bpm")
});
export function som() {
  const st = { versao: VERSAO, ...somDaBateria(), pedais: {} };
  for (const { id, salvo } of Object.values(PARAMETROS)) if (salvo) st[salvo][id] = salvo === "knobs" ? casa(ler(id)) : salvo === "pedais" ? !!ler(id) : ler(id);
  st.grupos.instrumento = ler("instrumento");
  st.cadeia = [...ler("cadeia")];
  return st;
}
const atualizar = st => st;      // só existe a versão 1 (e a de antes, sem número, que é igual)

export function aplicar(guardado) {
  if (!guardado || typeof guardado !== "object") return;
  const st = atualizar(guardado), g = st.grupos || {};
  if (st.pedais) mudar("cadeia", PEDAIS.map(p => p.id).filter(id => (Array.isArray(st.cadeia) && st.cadeia.includes(id)) || st.pedais[id + ".on"]));      // os ligados estão sempre na cadeia
  for (const { id, salvo, pedal } of Object.values(PARAMETROS)) {
    const v = salvo && st[salvo] ? st[salvo][id] : undefined;
    if (v !== undefined) mudar(id, v);
    else if (pedal && st.pedais) mudar(id, 0);               // salvo antes de o pedal existir: ele fica desligado
  }
  if (g.bateriaModo !== undefined) mudar("bateria.modo", g.bateriaModo);
  if (g.bateriaEstilo !== undefined) escolherEstilo(g.bateriaEstilo);
  if (g.instrumento >= 0 && g.instrumento <= 2) mudar("instrumento", g.instrumento);
  if (st.padrao) mudar("bateria.padrao", st.padrao);
  if (st.bpm) mudar("bateria.bpm", st.bpm);
}
export function escolherEstilo(i) {
  mudar("bateria.estilo", i);
  mudar("bateria.padrao", ESTILOS[ler("bateria.estilo")].padrao);
}
