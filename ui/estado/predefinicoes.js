// Presets: a lista salva, o que está em uso, favoritos e arquivos para levar a outro computador.
// Cada um: { id, nome, estado, criado, alterado, favorito }. Até a 0.4.3 só havia nome e estado.
import { som, aplicar } from "./som.js";
import { VERSAO, guardar, abrirTexto, salvarArquivo, abrirArquivos } from "./guardar.js";
import { INSTRUMENTOS, PEDAIS } from "./parametros.js";
import { avisar } from "./janelas.js";
import { ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

const P = T.presets, EXTENSAO = "powerpreset";
export const predefinicoes = { lista: [], emUso: -1 };
export const nasPredefinicoes = sinal();
function mudou() { guardar("predefinicoes", predefinicoes.lista); nasPredefinicoes.avisa(); }

const novo = (nome, estado) => ({ id: crypto.randomUUID(), nome, estado, criado: Date.now(), alterado: Date.now() });
function alterar(i, mudancas) { Object.assign(predefinicoes.lista[i], mudancas, { alterado: Date.now() }); mudou(); }
export const pedaisDo = p => PEDAIS.filter(x => p.estado && p.estado.pedais && p.estado.pedais[x.id + ".on"]);
export const instrumentoDo = p => { const i = p.estado && p.estado.grupos && p.estado.grupos.instrumento; return INSTRUMENTOS[i] ? i : 0; };

export function lerPresets(texto) {
  const lista = abrirTexto(texto);
  if (!Array.isArray(lista)) return;
  predefinicoes.lista = lista.filter(p => p && p.nome !== undefined);
  const semId = predefinicoes.lista.filter(p => !p.id);
  semId.forEach(p => { p.id = crypto.randomUUID(); });
  if (semId.length) guardar("predefinicoes", predefinicoes.lista);
}

export function usar(i) {
  if (!predefinicoes.lista[i]) return;
  aplicar(predefinicoes.lista[i].estado);
  predefinicoes.emUso = i;
  nasPredefinicoes.avisa();
}
// dois presets nunca têm o mesmo nome, nem mudando só as maiúsculas. menos: a posição do próprio, ao renomear
const jaTem = (nome, menos) => predefinicoes.lista.some((p, i) => i !== menos && String(p.nome).toLowerCase() === nome.toLowerCase());
function proximoSemNome() { let n = predefinicoes.lista.length + 1; while (jaTem(P.semNome(n))) n++; return P.semNome(n); }

// devolve se salvou
export function salvarSom(nome) {
  const p = predefinicoes;
  nome = (nome || "").trim() || proximoSemNome();
  if (jaTem(nome)) { avisar(P.jaExiste); return false; }
  p.lista.push(novo(nome, som()));
  p.emUso = p.lista.length - 1;
  mudou();
  avisar(P.salva(nome));
  return true;
}
export function atualizarSom(i) {
  predefinicoes.emUso = i;
  alterar(i, { estado: som() });
  avisar(P.atualizada(predefinicoes.lista[i].nome));
}
// o preset vizinho na lista, dando a volta; sem nenhum em uso, começa por uma das pontas
export function usarVizinho(passo) {
  const { lista, emUso } = predefinicoes, n = lista.length;
  if (n) usar(emUso < 0 ? (passo > 0 ? 0 : n - 1) : (emUso + passo + n) % n);
}
export function moverSom(i, d) {
  const p = predefinicoes, [x] = p.lista.splice(i, 1);
  p.lista.splice(i + d, 0, x);
  if (p.emUso === i) p.emUso = i + d; else if (p.emUso === i + d) p.emUso = i;
  mudou();
}
export const renomearSom = (i, nome) => jaTem(nome, i) ? avisar(P.jaExiste) : alterar(i, { nome });
export const favoritar = i => alterar(i, { favorito: !predefinicoes.lista[i].favorito });
export function excluirSom(i) {
  const p = predefinicoes, usava = p.emUso === i, [x] = p.lista.splice(i, 1);
  if (usava) p.emUso = -1; else if (p.emUso > i) p.emUso--;
  mudou();
  avisar(P.excluida(x.nome), () => {                           // Desfazer: no mesmo lugar e, se nenhum outro foi carregado, em uso
    const lugar = Math.min(i, p.lista.length);
    p.lista.splice(lugar, 0, x);
    if (p.emUso >= lugar) p.emUso++; else if (usava && p.emUso < 0) p.emUso = lugar;
    mudou();
  });
}

// ---------- arquivos ----------
// { powerloop: "presets", versao, presets: [{ nome, estado }] }
export function exportarSom(i) {
  const { nome, estado } = predefinicoes.lista[i];
  salvarArquivo(P.exportar, nome, EXTENSAO, JSON.stringify({ powerloop: "presets", versao: VERSAO, presets: [{ nome, estado }] }, null, 1));
}
ouvir("arquivoSalvo", nome => avisar(P.exportada(nome)));

const objeto = x => x && typeof x === "object" && !Array.isArray(x) ? x : null;
// só o que faz parte de um som. Os valores são conferidos um a um quando ele é carregado
function limpo(e) {
  if (!objeto(e) || !objeto(e.pedais)) return null;
  return { versao: VERSAO, knobs: objeto(e.knobs) || {}, grupos: objeto(e.grupos) || {}, pedais: e.pedais,
    ...(Array.isArray(e.padrao) ? { padrao: e.padrao } : {}), ...(+e.bpm ? { bpm: +e.bpm } : {}), ...(Array.isArray(e.cadeia) ? { cadeia: e.cadeia } : {}) };
}
function nomeLivre(nome) {
  let livre = nome;
  for (let n = 2; jaTem(livre); n++) livre = `${nome} ${n}`;
  return livre;
}
export const importarSons = () => abrirArquivos(P.importar, EXTENSAO, "presets", arquivos => {
  const novos = [];
  let recusado = "";
  for (const a of arquivos) {
    const d = abrirTexto(a.texto);
    if (objeto(d) && d.powerloop === "presets" && d.versao > VERSAO) { recusado = P.versaoNova(a.nome); continue; }
    const bons = objeto(d) && d.powerloop === "presets" && Array.isArray(d.presets) ? d.presets.map(p => objeto(p) && { nome: String(p.nome || "").trim().slice(0, 60) || P.semNome(1), estado: limpo(p.estado) }).filter(p => p && p.estado) : [];
    if (!bons.length) recusado = P.invalido(a.nome);
    for (const p of bons.slice(0, 500)) { const x = novo(nomeLivre(p.nome), p.estado); predefinicoes.lista.push(x); novos.push(x); }
  }
  if (novos.length) mudou();
  avisar(recusado || P.importados(novos.map(p => p.nome)));
});
