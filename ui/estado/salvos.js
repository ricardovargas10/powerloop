// O que fica guardado: loops, a sessão em andamento e o que volta sozinho ao abrir (som atual, presets e ajustes).
import { cmd, ouvir } from "./ponte.js";
import { ler, mudar, aoMudar } from "./estado.js";
import { loop, armada, trocarFaixas, primeiroIdLivre, temSom, naLista, naFaixa } from "./loop.js";
import { som, somDaBateria, aplicar } from "./som.js";
import { VERSAO, guardar, abrirTexto, casa } from "./guardar.js";
import { predefinicoes, lerPresets, retomarPreset, usar, nasPredefinicoes } from "./predefinicoes.js";
import { janelas, avisar, abrir, fechar } from "./janelas.js";
import { ir, nav, comecarEm } from "./navegacao.js";
import { PARAMETROS } from "./parametros.js";
import { sinal } from "./sinal.js";
import { vozDaVersaoAnterior } from "./voz-reverb.js";
import { T } from "../aparencia/textos.js";

// ---------- loops ----------
// lista: só o que a pessoa salvou com nome. sessoes: as cópias que o programa guarda sozinho, para recuperar uma gravação
export const loops = { lista: [], sessoes: [], pasta: "", aberto: "", alterado: false, daSessao: false };
export const nosLoops = sinal();
const SESSOES = [T.loops.sessao, T.loops.sessaoAnterior];
function agoraAberto(nome) { loops.daSessao = nome === T.loops.sessao; loops.alterado = SESSOES.includes(nome); loops.aberto = loops.alterado ? "" : nome; }
export function fecharLoop() { agoraAberto(""); nosLoops.avisa(); pedirLoops(); }
export const porSalvar = () => temSom() && (!loops.aberto || loops.alterado || mudouDesdeSalvo());
// começar outro loop ou abrir um salvo: com gravação por salvar, pergunta antes
let fechando = null;
export const fechandoLoop = () => !!fechando;
export const desistirDeFechar = () => { fechando = null; };
export function antesDeFechar(acao) { if (!porSalvar()) return acao(); fechando = acao; clearTimeout(esperaSessao); talvezGuardar(); abrir("salvarLoop"); }      // a cópia fica pronta antes da resposta
export function seguirSemSalvar() { const acao = fechando; fechando = null; if (janelas.aberta === "salvarLoop") fechar(); if (acao) acao(); }
export const pedirLoops = () => cmd("loop.lista");
const faixasParaSalvar = () => loop.faixas.map(f => ({ id: f.id, nome: f.nome, vol: casa(f.vol), mudo: f.mudo }));
export function salvarLoop(nome, sobrescrever) {
  nome = (nome || "").trim();
  if (!nome) return avisar(T.loop.semNome);
  if (SESSOES.some(x => x.toLowerCase() === nome.toLowerCase())) return avisar(T.programa["loop-ja-existe"]);
  cmd("loop.salvar", { nome, faixas: faixasParaSalvar(), extra: { bateria: somDaBateria() }, sobrescrever: !!sobrescrever });
}
// em WAV: o loop em um arquivo ou, separadas, um arquivo por faixa. O lugar é escolhido na janela do Windows
export const exportarLoop = separadas => cmd("loop.exportar", { nome: loops.aberto || T.loop.atual, titulo: separadas ? T.loop.exportar.pasta : T.loop.exportar.arquivo, separadas, faixas: loop.faixas.map(f => ({ id: f.id, nome: f.nome })) });
ouvir("loopExportado", nome => avisar(T.loop.exportar.pronto(nome)));
export const abrirLoop = nome => cmd("loop.abrir", { nome, primeiroId: primeiroIdLivre() });
let excluindo = "";                                          // o aviso sai quando o loop já não está na lista
export const excluirLoop = nome => { excluindo = nome; cmd("loop.excluir", { nome }); };
ouvir("aviso", codigo => { if (codigo === "loop-nao-excluiu") excluindo = ""; });
export function renomearLoop(de, para) {
  cmd("loop.renomear", { de, para });
  if (loops.aberto === de) loops.aberto = para;
}
ouvir("loops", d => {
  const todos = (d.lista || []).sort((a, b) => b.data - a.data);
  loops.lista = todos.filter(x => !SESSOES.includes(x.nome)); loops.sessoes = todos.filter(x => SESSOES.includes(x.nome)); loops.pasta = d.pasta || ""; nosLoops.avisa();
  if (excluindo && !loops.lista.some(x => x.nome === excluindo)) { avisar(T.loops.excluido(excluindo)); excluindo = ""; }
});
ouvir("loopSalvo", d => { agoraAberto(d.nome); comoEstaSalvo(); nosLoops.avisa(); avisar(T.loop.salvo(d.nome)); seguirSemSalvar(); });
ouvir("loopAberto", d => {
  trocarFaixas(d.faixas || []);
  if (d.extra && d.extra.bateria) aplicar(d.extra.bateria);
  agoraAberto(d.nome);
  comoEstaSalvo(true);
  ir("loops");
  avisar(loops.aberto ? T.loop.aberto(d.nome) : T.loops.recuperada);
});

// ---------- a gravação em andamento, guardada sozinha ----------
// Dois segundos depois da última mudança, sem nada gravando, as faixas vão para o loop "Última sessão". O que já está salvo
// com nome e não mudou não é guardado de novo.
const salvo = { pessoa: "", som: new Map() };                // como estava na última vez em que foi salvo ou aberto
let esperaSessao = null, chegando = new Set();
const daPessoa = () => JSON.stringify(loop.faixas.map(f => [f.id, f.nome, casa(f.vol), f.mudo, f.inst]));
const doSom = f => JSON.stringify([f.onda && f.onda.picos ? f.onda.picos.reduce((s, x) => s + x, 0).toFixed(3) : "0.000", f.corte.ini, f.corte.fim, f.corte.aparos]);
function comoEstaSalvo(abriu) {
  salvo.pessoa = daPessoa();
  salvo.som = new Map(loop.faixas.map(f => [f.id, doSom(f)]));
  chegando = new Set(abriu ? loop.faixas.map(f => f.id) : []);       // a primeira onda de um loop aberto não é uma mudança
}
const mudouDesdeSalvo = () => daPessoa() !== salvo.pessoa || loop.faixas.some(f => doSom(f) !== salvo.som.get(f.id));
function talvezGuardar() {
  esperaSessao = null;
  if (loop.faixas.some(f => armada(f))) return agendarSessao();
  if (!temSom() || !mudouDesdeSalvo()) return;
  comoEstaSalvo();
  if (!loops.alterado) { loops.alterado = true; nosLoops.avisa(); }
  cmd("loop.guardar", { nome: T.loops.sessao, anterior: T.loops.sessaoAnterior, continua: loops.daSessao, faixas: faixasParaSalvar(), extra: { bateria: somDaBateria() } });
}
function agendarSessao() { clearTimeout(esperaSessao); esperaSessao = setTimeout(talvezGuardar, 2000); }
naLista.ouvir(agendarSessao);
naFaixa.ouvir((f, qual) => { if (qual === "onda" && chegando.delete(f.id)) salvo.som.set(f.id, doSom(f)); agendarSessao(); });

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
const AJUSTES = Object.values(PARAMETROS).filter(p => p.ajuste);
const ajustes = () => ({ versao: VERSAO, ...Object.fromEntries(AJUSTES.map(({ id, ajuste }) => [ajuste, typeof ler(id) === "number" ? casa(ler(id)) : ler(id)])) });
aoMudar.ouvir(() => {
  if (!lido || relogio) return;
  relogio = setTimeout(guardarAgora, 1000);
});
export function guardarAgora() {
  clearTimeout(relogio); relogio = null;
  guardarSeMudou("atual", som()); guardarSeMudou("app", ajustes());
}

export function lerSalvos(d) {
  const app = abrirTexto(d.app) || {}, novo = !Object.keys(d).length;       // novo: a primeira vez neste computador
  mudar("pedais.inativos", app.pedaisInativos || []);         // antes do som: um pedal desativado não entra na cadeia
  lerPresets(d.predefinicoes, d.fabrica);
  aplicar(abrirTexto(d.atual)); vozDaVersaoAnterior(abrirTexto(d.atual));
  AJUSTES.forEach(({ id, ajuste }) => { if (app[ajuste] !== undefined && !(ajuste === "volume" && app.volumeAoIniciar === 0)) mudar(id, app[ajuste]); });
  if (app.preset === undefined) mudar("geral.preset", "");
  retomarPreset();
  if (novo && predefinicoes.lista.length) usar(0);           // quem acabou de instalar já começa com um som pronto
  if (!novo && app.configurado === undefined) mudar("geral.configurado", 1);      // quem já usava uma versão anterior
  if (!lido) comecarEm(ler("interface.inicio"));
  if (!lido && !ler("geral.configurado")) abrir("inicio");
  if (novo) guardarAgora(); else { guardado.atual = JSON.stringify(som()); guardado.app = JSON.stringify(ajustes()); }
  lido = true;
  nasPredefinicoes.avisa();
}
