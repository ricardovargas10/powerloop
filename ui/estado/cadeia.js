// A pedaleira: só os pedais que o som usa, na ordem em que o som passa por eles. Ligar um pedal (na página Timbre, no Palco ou
// por atalho) o coloca na cadeia; tirar da cadeia também desliga.
import { PEDAIS, AMPLIFICADOR } from "./parametros.js";
import { ler, mudar, observar, restaurarFabrica } from "./estado.js";
import { sinal } from "./sinal.js";

export const selecao = { id: ler("cadeia")[0] };                // o pedal (ou o amplificador) aberto na página Timbre
export const naSelecao = sinal();
export const pedalDe = id => PEDAIS.find(p => p.id === id);
export const temPedal = id => ler("cadeia").includes(id);

export function selecionar(id) { selecao.id = id; naSelecao.avisa(); }
export function adicionar(id) { mudar(id + ".on", 1); selecionar(id); }
export function tirar(id) {
  const lista = ler("cadeia"), i = lista.indexOf(id);
  mudar(id + ".on", 0);
  mudar("cadeia", lista.filter(x => x !== id));
  if (selecao.id === id) selecionar(ler("cadeia")[Math.min(i, lista.length - 2)] || "amp");
}
export function restaurar(id) {
  const p = id === "amp" ? { controles: AMPLIFICADOR } : pedalDe(id);
  restaurarFabrica([...p.controles.map(([c]) => `${id}.${c}`), ...(p.modo ? [id + ".modo"] : [])]);
}

PEDAIS.forEach(({ id }) => observar(id + ".on", () => { if (ler(id + ".on") && !temPedal(id)) mudar("cadeia", [...ler("cadeia"), id]); }));
// o que está aberto na página sai da cadeia (outro preset, por exemplo): abre o primeiro
observar("cadeia", () => queueMicrotask(() => { if (selecao.id !== "amp" && !temPedal(selecao.id)) selecionar(ler("cadeia")[0] || "amp"); }));
