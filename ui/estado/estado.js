// O valor de tudo, em um lugar só. A tela não guarda valor nenhum: mostra o que está aqui e pede as mudanças aqui.
//   ler(id)            o valor de agora
//   mudar(id, v)       a pessoa mudou: guarda, manda para o motor e avisa todos os componentes que mostram esse valor
//   receber(id, v)     o motor mudou: guarda e avisa, sem mandar de volta
//   observar(ids, f)   chama f agora e a cada mudança; devolve a função para parar
import { PARAMETROS } from "./parametros.js";
import { cmd } from "./ponte.js";
import { sinal } from "./sinal.js";

const valores = Object.fromEntries(Object.values(PARAMETROS).map(p => [p.id, p.fabrica]));
const ouvintes = new Map(), esperando = new Map();
export const aoMudar = sinal();                    // qualquer valor (para o que é salvo sozinho)

export const ler = id => valores[id];

function guarda(id, v) {
  const p = PARAMETROS[id];
  if (!p) return false;
  v = p.ajusta(v);
  if (Number.isNaN(v) || JSON.stringify(v) === JSON.stringify(valores[id])) return false;
  valores[id] = v;
  (ouvintes.get(id) || []).forEach(f => f());
  aoMudar.avisa(id);
  return true;
}

function manda(id) {
  const p = PARAMETROS[id];
  if (p.comando) cmd(...p.comando(valores[id]));
  else if (p.comando === undefined) cmd("param", { id, v: valores[id] });
}

export function mudar(id, v) {
  if (!guarda(id, v)) return;
  if (!PARAMETROS[id].continuo) return manda(id);
  if (!esperando.has(id)) esperando.set(id, setTimeout(() => { esperando.delete(id); manda(id); }, 15));   // arrastando um botão: um envio a cada 15 ms
}
export const receber = (id, v) => { guarda(id, v); };
export const alternar = id => mudar(id, valores[id] ? 0 : 1);
// volta aos valores de fábrica; devolve a função que desfaz
export function restaurarFabrica(ids) {
  const antes = ids.map(id => [id, valores[id]]);
  ids.forEach(id => mudar(id, PARAMETROS[id].fabrica));
  return () => antes.forEach(([id, v]) => mudar(id, v));
}

export function observar(ids, f) {
  [ids].flat().forEach(id => { if (!ouvintes.has(id)) ouvintes.set(id, new Set()); ouvintes.get(id).add(f); });
  f();
  return () => [ids].flat().forEach(id => ouvintes.get(id).delete(f));
}

// valores de um pedal que acabou de entrar: começam de fábrica e vão para o motor
export function nascer(ids) { ids.forEach(id => { valores[id] = PARAMETROS[id].fabrica; manda(id); }); }
// ao abrir: o motor recebe todos os valores
export const mandarTudo = () => Object.keys(PARAMETROS).forEach(manda);

// o que um botão giratório precisa saber de um valor
export const valorDe = id => { const { texto, doTexto, passos, fabrica } = PARAMETROS[id]; return { id, texto, doTexto, passos, fabrica, ler: () => ler(id), mudar: v => mudar(id, v), observar: f => observar(id, f) }; };
