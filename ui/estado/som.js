// O som atual: o que é guardado para a próxima abertura e o que entra em um preset.
// Formato (o mesmo desde a 0.1, para qualquer versão abrir o que outra salvou):
//   { versao, knobs: { "gate.limite": 45, … }, grupos: { "wah.modo": 0, bateriaModo, bateriaEstilo, instrumento, … }, padrao: [3 linhas], bpm, pedais: { "gate.on": true, … },
//     cadeia: os pedais da pedaleira (desde a 0.4.2; sem ela, ficam os ligados) }
// Um campo novo entra sem mudar os que existem. Se um dia o sentido de um campo mudar, sobe a VERSAO e converte em atualizar().
// Preset (desde a 0.4.13): só os pedais, o amplificador e o instrumento. A voz, a bateria e o andamento de um preset antigo não são usados.
import { PARAMETROS, ESTILOS, PEDAIS } from "./parametros.js";
import { ler, mudar } from "./estado.js";
import { VERSAO, casa } from "./guardar.js";
import { pedalAtivo } from "./colecao.js";

// lidos na hora: um plugin põe e tira valores
const FORA = /^(voz\.|bateria)/, salvos = fora => Object.values(PARAMETROS).filter(p => p.salvo && FORA.test(p.id) === fora), doInstrumento = () => salvos(false), daVozEBateria = () => salvos(true);
const juntar = (st, quais) => quais.forEach(({ id, salvo }) => { st[salvo][id] = salvo === "knobs" ? casa(ler(id)) : salvo === "pedais" ? !!ler(id) : ler(id); });

export const somDaBateria = () => ({
  knobs: { "bateria.volume": casa(ler("bateria.volume")) }, grupos: { bateriaModo: ler("bateria.modo"), bateriaEstilo: ler("bateria.estilo") },
  padrao: [...ler("bateria.padrao")], bpm: ler("bateria.bpm")
});
export function somDoInstrumento() {
  const st = { versao: VERSAO, knobs: {}, grupos: {}, pedais: {} };
  juntar(st, doInstrumento());
  st.grupos.instrumento = ler("instrumento");
  st.cadeia = [...ler("cadeia")];
  return st;
}
export function som() {
  const st = somDoInstrumento(), b = somDaBateria();
  juntar(st, daVozEBateria());
  Object.assign(st.grupos, b.grupos);
  return { ...st, padrao: b.padrao, bpm: b.bpm };
}
// de um preset de qualquer versão, só o que é do instrumento
export function soDoInstrumento(st) {
  const limpa = x => Object.fromEntries(Object.entries(x || {}).filter(([id]) => !FORA.test(id)));
  return { versao: VERSAO, knobs: limpa(st.knobs), grupos: limpa(st.grupos), pedais: limpa(st.pedais), ...(Array.isArray(st.cadeia) ? { cadeia: [...st.cadeia] } : {}) };
}

const atualizar = st => st;      // só existe a versão 1 (e a de antes, sem número, que é igual)
const valido = st => st && typeof st === "object";
const cadeiaDe = st => PEDAIS.map(p => p.id).filter(pedalAtivo).filter(id => (Array.isArray(st.cadeia) && st.cadeia.includes(id)) || st.pedais[id + ".on"]);      // os ligados estão sempre na cadeia
// o valor guardado; sem ele, um pedal que ainda não existia fica desligado, e o resto fica como está (undefined). Um pedal desativado nunca liga
const guardadoEm = (st, { id, salvo, pedal }) => { if (pedal && st.pedais && !pedalAtivo(id.slice(0, -3))) return 0; const v = st[salvo] ? st[salvo][id] : undefined; return v === undefined && pedal && st.pedais ? 0 : v; };
const por = (st, quais) => quais.forEach(p => { const v = guardadoEm(st, p); if (v !== undefined) mudar(p.id, v); });

export function aplicarInstrumento(guardado) {
  if (!valido(guardado)) return;
  const st = atualizar(guardado), i = (st.grupos || {}).instrumento;
  if (st.pedais) mudar("cadeia", cadeiaDe(st));
  por(st, doInstrumento());
  if (i >= 0 && i <= 2) mudar("instrumento", i);
}
export function aplicar(guardado) {
  if (!valido(guardado)) return;
  aplicarInstrumento(guardado);
  const st = atualizar(guardado), g = st.grupos || {};
  por(st, daVozEBateria());
  if (g.bateriaModo !== undefined) mudar("bateria.modo", g.bateriaModo);
  if (g.bateriaEstilo !== undefined) escolherEstilo(g.bateriaEstilo);
  if (st.padrao) mudar("bateria.padrao", st.padrao);
  if (st.bpm) mudar("bateria.bpm", st.bpm);
}
// o som de agora é o deste preset?
export function igualAo(guardado) {
  if (!valido(guardado)) return true;
  const st = atualizar(guardado), i = (st.grupos || {}).instrumento;
  const igual = (id, v) => { const quer = PARAMETROS[id].ajusta(v), tem = ler(id); return typeof quer !== "number" ? JSON.stringify(quer) === JSON.stringify(tem) : Number.isNaN(quer) || Math.abs(quer - tem) < .06; };      // salvo com uma casa
  return doInstrumento().every(p => { const v = guardadoEm(st, p); return v === undefined || igual(p.id, v); }) && !(i >= 0 && i <= 2 && i !== ler("instrumento")) && (!st.pedais || igual("cadeia", cadeiaDe(st)));
}
export const deFabrica = () => [...doInstrumento().map(p => p.id), "cadeia", "instrumento"].every(id => JSON.stringify(ler(id)) === JSON.stringify(PARAMETROS[id].fabrica));

export function escolherEstilo(i) {
  mudar("bateria.estilo", i);
  mudar("bateria.padrao", ESTILOS[ler("bateria.estilo")].padrao);
}
