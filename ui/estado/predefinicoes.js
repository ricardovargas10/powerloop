// Presets: a lista salva, o que está em uso, se o som mudou desde então, favoritos, os de fábrica e arquivos para levar a outro computador.
// Cada um: { id, nome, estado, criado, alterado, favorito }. Até a 0.4.3 só havia nome e estado. O estado é só o som do instrumento (veja som.js).
import { somDoInstrumento, aplicarInstrumento, soDoInstrumento, igualAo, deFabrica } from "./som.js";
import { ler, mudar, aoMudar } from "./estado.js";
import { PRESETS_DE_FABRICA } from "./presets-de-fabrica.js";
import { VERSAO, guardar, abrirTexto, salvarArquivo, abrirArquivos } from "./guardar.js";
import { INSTRUMENTOS, PEDAIS, PARAMETROS } from "./parametros.js";
import { pedalAtivo } from "./colecao.js";
import { ir } from "./navegacao.js";
import { avisar } from "./janelas.js";
import { ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

const P = T.presets, EXTENSAO = "powerpreset";
export const predefinicoes = { lista: [], emUso: -1, alterado: false };      // alterado: o som de agora não é mais o do preset em uso
export const nasPredefinicoes = sinal(), naAlteracao = sinal();
const atual = () => predefinicoes.lista[predefinicoes.emUso];
// o som logo depois de carregar ou salvar: um preset antigo não tem o valor de todos os controles, e a mudança neles também conta
let base = "";
const foto = () => JSON.stringify(somDoInstrumento());
function conferir() {
  const agora = !!atual() && (!igualAo(atual().estado) || (!!base && base !== foto()));
  if (agora === predefinicoes.alterado) return;
  predefinicoes.alterado = agora;
  naAlteracao.avisa();
}
let trocando = false;                                        // carregando um preset, confere uma vez só, no fim
aoMudar.ouvir(() => { if (!trocando) conferir(); });
function trocarSom(estado) { trocando = true; aplicarInstrumento(estado); trocando = false; }
function emUsoAgora(i) { predefinicoes.emUso = i; mudar("geral.preset", atual() ? atual().id : ""); conferir(); }

function mudou() { guardar("predefinicoes", predefinicoes.lista); emUsoAgora(predefinicoes.emUso); nasPredefinicoes.avisa(); }

const novo = (nome, estado) => ({ id: crypto.randomUUID(), nome, estado, criado: Date.now(), alterado: Date.now() });
function alterar(i, mudancas) { Object.assign(predefinicoes.lista[i], mudancas, { alterado: Date.now() }); mudou(); }
export const pedaisDo = p => PEDAIS.filter(x => p.estado && p.estado.pedais && p.estado.pedais[x.id + ".on"]);
export const instrumentoDo = p => { const i = p.estado && p.estado.grupos && p.estado.grupos.instrumento; return INSTRUMENTOS[i] ? i : 0; };

// recebidos: os de fábrica que já entraram na lista deste computador. O que a pessoa excluiu não volta sozinho
export function lerPresets(texto, recebidos) {
  const lista = abrirTexto(texto);
  if (texto && !Array.isArray(lista)) return;                // arquivo estragado: nada é gravado por cima
  predefinicoes.lista = (lista || []).filter(p => p && p.nome !== undefined);
  const semId = predefinicoes.lista.filter(p => !p.id), ja = abrirTexto(recebidos) || [], novos = PRESETS_DE_FABRICA.filter(p => !ja.includes(p.id) && !temId(p.id));
  semId.forEach(p => { p.id = crypto.randomUUID(); });
  // o som de fábrica melhorou: quem nunca mexeu no preset recebe o novo
  const velhos = predefinicoes.lista.filter(p => p.alterado - p.criado < 1000).map(p => [p, PRESETS_DE_FABRICA.find(x => x.id === p.id)]).filter(([p, x]) => x && JSON.stringify(p.estado) !== JSON.stringify(estadoDeFabrica(x)));
  velhos.forEach(([p, x]) => { p.estado = estadoDeFabrica(x); });
  novos.forEach(incluirDeFabrica);
  if (novos.length) marcarRecebidos();
  if (semId.length || novos.length || velhos.length) guardar("predefinicoes", predefinicoes.lista);
}
// ao abrir, depois de o som e os ajustes voltarem: qual preset estava em uso
export function retomarPreset() {
  const i = predefinicoes.lista.findIndex(p => p.id === ler("geral.preset"));
  base = i >= 0 && igualAo(predefinicoes.lista[i].estado) ? foto() : "";
  emUsoAgora(i);
}

// um pedal foi ativado ou desativado: o preset em uso toca de novo, com o que está ativo
export function reaplicarPreset() { if (!atual()) return; trocarSom(atual().estado); base = foto(); emUsoAgora(predefinicoes.emUso); }

// ---------- de fábrica ----------
const temId = id => predefinicoes.lista.some(p => p.id === id);
export function marcarRecebidos() { const ids = PRESETS_DE_FABRICA.map(p => p.id); guardar("fabrica", ids); return JSON.stringify(ids); }
// o estado inteiro, no formato de um preset salvo
function estadoDeFabrica({ instrumento, pedais, valores }) {
  const st = { versao: VERSAO, knobs: {}, grupos: { instrumento }, pedais: { "amp.on": true }, cadeia: pedais };
  for (const { id, salvo, pedal, fabrica } of Object.values(PARAMETROS)) if (pedal) st.pedais[id] = pedais.includes(id.slice(0, -3)); else if ((salvo === "knobs" || salvo === "grupos") && !/^(voz|bateria)/.test(id)) st[salvo][id] = valores[id] ?? fabrica;
  return st;
}
const incluirDeFabrica = p => { predefinicoes.lista.push({ ...novo(nomeLivre(p.nome), estadoDeFabrica(p)), id: p.id }); };
export const faltamDeFabrica = () => PRESETS_DE_FABRICA.filter(p => !temId(p.id));
export function adicionarDeFabrica() {
  const novos = faltamDeFabrica(), antes = predefinicoes.lista.length;
  novos.forEach(incluirDeFabrica);
  mudou();
  avisar(P.adicionados(predefinicoes.lista.slice(antes).map(p => p.nome)));
}

// presets que vêm com um plugin. Ao remover, saem só os que a pessoa não mudou; voltam pelo Desfazer
export function incluirPresets(l) {
  const novos = l.filter(p => !temId(p.id));
  novos.forEach(p => predefinicoes.lista.push(p.estado ? p : { ...novo(nomeLivre(p.nome), estadoDeFabrica(p)), id: p.id }));
  if (novos.length) mudou();
}
export function retirarPresets(l) {
  const saem = predefinicoes.lista.filter(p => l.some(x => x.id === p.id) && p.alterado - p.criado < 1000), usando = atual();
  if (!saem.length) return saem;
  predefinicoes.lista = predefinicoes.lista.filter(p => !saem.includes(p)); predefinicoes.emUso = predefinicoes.lista.indexOf(usando);
  mudou();
  return saem;
}

// ---------- usar e salvar ----------
// o som que sai e não está em nenhum preset pode voltar pelo Desfazer
export function usar(i) {
  const p = predefinicoes, novoEmUso = p.lista[i];
  if (!novoEmUso) return;
  const saindo = atual(), perde = saindo ? p.alterado : !deFabrica() && !p.lista.some(x => igualAo(x.estado)), antes = perde && somDoInstrumento(), baseAntes = base;
  trocarSom(novoEmUso.estado); base = foto();
  emUsoAgora(i);
  nasPredefinicoes.avisa();
  const faltam = pedaisDo(novoEmUso).filter(x => !pedalAtivo(x.id)).map(x => x.nome);
  if (faltam.length && !perde) avisar(P.comDesativados(faltam), () => ir("pedais", "meus"), null, T.paginas.pedais);
  if (perde) avisar(saindo ? P.descartadas(saindo.nome) : P.somDescartado, () => { trocarSom(antes); base = baseAntes; emUsoAgora(p.lista.indexOf(saindo)); nasPredefinicoes.avisa(); });
}
// dois presets nunca têm o mesmo nome, nem mudando só as maiúsculas. menos: a posição do próprio, ao renomear
const jaTem = (nome, menos) => predefinicoes.lista.some((p, i) => i !== menos && String(p.nome).toLowerCase() === nome.toLowerCase());

// devolve se salvou
export function salvarSom(nome) {
  const p = predefinicoes;
  nome = (nome || "").trim();
  if (!nome) return false;
  if (jaTem(nome)) { avisar(P.jaExiste); return false; }
  p.lista.push(novo(nome, somDoInstrumento()));
  p.emUso = p.lista.length - 1; base = foto();
  mudou();
  avisar(P.salva(nome));
  return true;
}
export function atualizarSom(i) {
  const p = predefinicoes.lista[i], { estado } = p, saindo = atual(), baseAntes = base;
  predefinicoes.emUso = i; base = foto();
  alterar(i, { estado: somDoInstrumento() });
  avisar(P.atualizada(p.nome), () => {                       // Desfazer: o preset volta ao que era; o som de agora continua
    const lugar = predefinicoes.lista.indexOf(p);
    if (lugar < 0) return;
    predefinicoes.emUso = predefinicoes.lista.indexOf(saindo); base = baseAntes;
    alterar(lugar, { estado });
  });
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
  const nome = predefinicoes.lista[i].nome, estado = soDoInstrumento(predefinicoes.lista[i].estado || {});
  salvarArquivo(P.exportar, nome, EXTENSAO, JSON.stringify({ powerloop: "presets", versao: VERSAO, presets: [{ nome, estado }] }, null, 1));
}
ouvir("arquivoSalvo", nome => avisar(P.exportada(nome)));

const objeto = x => x && typeof x === "object" && !Array.isArray(x) ? x : null;
// só o que faz parte de um som. Os valores são conferidos um a um quando ele é carregado
function limpo(e) {
  if (!objeto(e) || !objeto(e.pedais)) return null;
  return soDoInstrumento({ ...e, knobs: objeto(e.knobs), grupos: objeto(e.grupos) });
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
