// O que fica guardado: som atual, pré-definições, loops e ajustes do app.
// Formato do som (o mesmo desde a 0.1, para qualquer versão abrir o que outra salvou):
//   { versao, knobs: { "gate.limite": 45, … }, grupos: { "wah.modo": 0, bateriaModo, bateriaEstilo, instrumento, … }, padrao: [3 linhas], bpm, pedais: { "gate.on": true, … } }
// Um campo novo entra sem mudar os que existem. Se um dia o sentido de um campo mudar, sobe a VERSAO e converte em atualizar().
import { cmd, ouvir } from "./ponte.js";
import { PARAMETROS, ESTILOS } from "./parametros.js";
import { ler, mudar, aoMudar } from "./estado.js";
import { loop, trocarFaixas, primeiroIdLivre } from "./loop.js";
import { avisar, fechar } from "./janelas.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

const VERSAO = 1;
const guardar = (chave, dado) => cmd("dados.salvar", { chave, valor: JSON.stringify(dado) });
const abrirTexto = t => { try { return t ? JSON.parse(t) : undefined; } catch (e) { return undefined; } };
const casa = v => Math.round(v * 10) / 10;

// ---------- som ----------
export const somDaBateria = () => ({
  knobs: { "bateria.volume": casa(ler("bateria.volume")) }, grupos: { bateriaModo: ler("bateria.modo"), bateriaEstilo: ler("bateria.estilo") },
  padrao: [...ler("bateria.padrao")], bpm: ler("bateria.bpm")
});
export function som() {
  const st = { versao: VERSAO, ...somDaBateria(), pedais: {} };
  for (const { id, salvo } of Object.values(PARAMETROS)) if (salvo) st[salvo][id] = salvo === "knobs" ? casa(ler(id)) : salvo === "pedais" ? !!ler(id) : ler(id);
  st.grupos.instrumento = ler("instrumento");
  return st;
}
const atualizar = st => st;      // só existe a versão 1 (e a de antes, sem número, que é igual)

export function aplicar(guardado) {
  if (!guardado || typeof guardado !== "object") return;
  const st = atualizar(guardado), g = st.grupos || {};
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

// ---------- pré-definições ----------
export const predefinicoes = { lista: [], emUso: -1 };
export const nasPredefinicoes = sinal();
function mudou() { guardar("predefinicoes", predefinicoes.lista); nasPredefinicoes.avisa(); }

export function usar(i) {
  if (!predefinicoes.lista[i]) return;
  aplicar(predefinicoes.lista[i].estado);
  predefinicoes.emUso = i;
  nasPredefinicoes.avisa();
}
export function salvarSom(nome) {
  const p = predefinicoes;
  nome = (nome || "").trim() || T.predefinicoes.semNome(p.lista.length + 1);
  p.lista.push({ nome, estado: som() });
  p.emUso = p.lista.length - 1;
  mudou();
  avisar(T.predefinicoes.salva(nome));
}
export function atualizarSom(i) {
  predefinicoes.lista[i].estado = som();
  predefinicoes.emUso = i;
  mudou();
  avisar(T.predefinicoes.atualizada(predefinicoes.lista[i].nome));
}
export function moverSom(i, d) {
  const p = predefinicoes, [x] = p.lista.splice(i, 1);
  p.lista.splice(i + d, 0, x);
  if (p.emUso === i) p.emUso = i + d; else if (p.emUso === i + d) p.emUso = i;
  mudou();
}
export const renomearSom = (i, nome) => { predefinicoes.lista[i].nome = nome; mudou(); };
export function excluirSom(i) {
  const p = predefinicoes, [x] = p.lista.splice(i, 1);
  if (p.emUso === i) p.emUso = -1; else if (p.emUso > i) p.emUso--;
  mudou();
  avisar(T.predefinicoes.excluida(x.nome));
}

// ---------- loops ----------
export const loops = { lista: [], pasta: "", aberto: "" };
export const nosLoops = sinal();
export const pedirLoops = () => cmd("loop.lista");
export function salvarLoop(nome, sobrescrever) {
  nome = (nome || "").trim();
  if (!nome) return avisar(T.loop.semNome);
  cmd("loop.salvar", { nome, faixas: loop.faixas.map(f => ({ id: f.id, nome: f.nome, vol: casa(f.vol), mudo: f.mudo })), extra: { bateria: somDaBateria() }, sobrescrever: !!sobrescrever });
}
export const abrirLoop = nome => cmd("loop.abrir", { nome, primeiroId: primeiroIdLivre() });
export const excluirLoop = nome => cmd("loop.excluir", { nome });
export function renomearLoop(de, para) {
  cmd("loop.renomear", { de, para });
  if (loops.aberto === de) loops.aberto = para;
}
ouvir("loops", d => { loops.lista = (d.lista || []).sort((a, b) => b.data - a.data); loops.pasta = d.pasta || ""; nosLoops.avisa(); });
ouvir("loopSalvo", d => { loops.aberto = d.nome; nosLoops.avisa("salvo"); avisar(T.loop.salvo(d.nome)); });
ouvir("loopAberto", d => {
  trocarFaixas(d.faixas || []);
  if (d.extra && d.extra.bateria) aplicar(d.extra.bateria);
  loops.aberto = d.nome;
  fechar();
  avisar(T.loop.aberto(d.nome));
});

// ---------- o que volta sozinho ao abrir ----------
// "atual" é o som; "app" são os ajustes que não fazem parte de uma pré-definição
let lido = false, relogio = null;
const guardado = {};
function guardarSeMudou(chave, dado) {
  const texto = JSON.stringify(dado);
  if (guardado[chave] === texto) return;
  guardado[chave] = texto;
  guardar(chave, dado);
}
const ajustes = () => ({ versao: VERSAO, volume: casa(ler("geral.volume")) });
aoMudar.ouvir(() => {
  if (!lido || relogio) return;
  relogio = setTimeout(() => { relogio = null; guardarSeMudou("atual", som()); guardarSeMudou("app", ajustes()); }, 1000);
});

export function lerSalvos(d) {
  const lista = abrirTexto(d.predefinicoes), app = abrirTexto(d.app);
  if (Array.isArray(lista)) predefinicoes.lista = lista.filter(p => p && p.nome !== undefined);
  aplicar(abrirTexto(d.atual));
  if (app && app.volume !== undefined) mudar("geral.volume", app.volume);
  guardado.atual = JSON.stringify(som());
  guardado.app = JSON.stringify(ajustes());
  lido = true;
  nasPredefinicoes.avisa();
}
export { abrirTexto, guardar };
