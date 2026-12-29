// Loop station: as faixas, o marcador de tempo e os comandos. O som fica no motor; aqui fica o que as telas mostram.
import { cmd, ouvir } from "./ponte.js";
import { ler, mudar, receber } from "./estado.js";
import { sinal } from "./sinal.js";
import { avisar } from "./janelas.js";
import { posicaoNoLoop, posicaoNaGravacao } from "./corte.js";
import { INSTRUMENTO_VOZ } from "./parametros.js";
import { microfone } from "./aparelhos.js";
import { ir } from "./navegacao.js";
import { T } from "../aparencia/textos.js";

export const loop = {
  faixas: [], ultima: null,                                  // ultima = a faixa tocada por último (a que o visor mostra)
  existe: false, gravando: false, tocando: false, dur: 0, seg: 0, pos: 0, compasso: 0, batida: 0,
  bateria: false, virada: false, passo: -1,
  segurando: false                                           // alguém arrasta o marcador: ele não segue o motor
};
export const naLista = sinal();          // faixas adicionadas, removidas, trocadas ou renumeradas
export const naFaixa = sinal();          // (faixa, "dados" | "estado" | "onda", mudouDeTamanho)
export const noTransporte = sinal();     // 30 vezes por segundo
export const noMarcador = sinal();

let proximo = 1;
export const faixaPorId = id => loop.faixas.find(f => f.id === id);
export const numeroDa = f => loop.faixas.indexOf(f) + 1;
export const temSom = () => loop.faixas.some(f => f.estado !== "vazia");

function renumera() {
  loop.faixas.forEach((f, i) => { if (/^Faixa \d+$/.test(f.nome)) f.nome = T.loop.nomeDaFaixa(i + 1); });
  naLista.avisa();
}
function criar(d) {
  const id = d.id || proximo;
  proximo = Math.max(proximo, id + 1);
  return { id, nome: d.nome || T.loop.nomeDaFaixa(loop.faixas.length + 1), vol: d.vol ?? 50, mudo: !!d.mudo, inst: d.instrumento ?? ler("instrumento"),
    estado: "vazia", gravado: 0, contagem: 0, reservada: false, onda: null, detalhe: null, corte: { ini: 0, fim: 1, aparos: [], total: 0 }, ajustando: false };
}

export function novaFaixa(dados = {}) {
  const f = criar(dados);
  loop.faixas.push(f);
  cmd("faixa.nova", { id: f.id });
  if (dados.instrumento !== undefined) cmd("faixa.instrumento", { id: f.id, v: f.inst });
  cmd("faixa.vol", { id: f.id, v: f.vol });
  renumera();
  return f;
}
export const novaFaixaDeVoz = () => novaFaixa({ instrumento: INSTRUMENTO_VOZ, nome: T.loop.nomeDaVoz(loop.faixas.filter(f => f.inst === INSTRUMENTO_VOZ).length + 1) });
export function removerFaixa(f) {
  const i = loop.faixas.indexOf(f);
  loop.faixas.splice(i, 1);
  cmd("faixa.remover", { id: f.id });
  renumera();
  avisar(T.loop.removida(f.nome),
    () => { loop.faixas.splice(Math.min(i, loop.faixas.length), 0, f); cmd("faixa.restaurar", { id: f.id }); renumera(); },
    () => cmd("faixa.descartar", { id: f.id }));
}
export const renomearFaixa = (f, nome) => { f.nome = nome; naFaixa.avisa(f, "dados"); };
export const mudarMudo = (f, v) => { f.mudo = v; cmd("faixa.mudo", { id: f.id, v }); naFaixa.avisa(f, "dados"); };
export const apagarFaixa = f => { loop.ultima = f.id; cmd("faixa.apagar", { id: f.id }); };
export function mudarInstrumento(f, i) {
  f.inst = i; loop.ultima = f.id;
  cmd("faixa.instrumento", { id: f.id, v: i });
  if (i < 3) receber("instrumento", i);                      // o som ao vivo acompanha a faixa escolhida
  naFaixa.avisa(f, "dados");
}
const envios = new Map();
export function mudarVolume(f, v) {
  f.vol = Math.max(0, Math.min(100, v));
  naFaixa.avisa(f, "volume");
  if (!envios.has(f.id)) envios.set(f.id, setTimeout(() => { envios.delete(f.id); cmd("faixa.vol", { id: f.id, v: f.vol }); }, 15));
}

// voz e violão entram pelo microfone: sem ele, ou com a voz em mudo, a gravação sairia vazia
function microfonePronto(f) {
  if (f.inst < 2) return true;
  if (!microfone()) avisar(T.loop.semMicrofone, () => ir("voz"), null, T.loop.abrirVoz);
  else if (f.inst === INSTRUMENTO_VOZ && ler("voz.mudo")) avisar(T.loop.microfoneEmMudo, () => mudar("voz.mudo", 0), null, T.timbre.ativar);
  else return true;
  return false;
}
// Rec: manda junto a hora em que o botão foi apertado, para o loop fechar nesse ponto
export function gravar(f, e) {
  if (!armada(f) && !microfonePronto(f)) return;
  loop.ultima = f.id;
  cmd("faixa.rec", { id: f.id, quando: Math.round(Date.now() - (e ? performance.now() - e.timeStamp : 0)) });
}
// Gravar da barra de transporte: encerra o que estiver gravando ou grava na primeira faixa vazia (sem nenhuma, em uma nova, com aviso)
export const armada = f => ["gravando", "aguardando", "contagem"].includes(f.estado);
export function gravarOuEncerrar(e) {
  const ativas = loop.faixas.filter(armada);
  if (ativas.length) return ativas.forEach(f => gravar(f, e));
  let f = loop.faixas.find(f => f.estado === "vazia" && !f.reservada);
  if (!f) { f = novaFaixa(); avisar(T.loop.adicionada(f.nome)); }
  gravar(f, e);
}
export const tocarOuParar = () => cmd(loop.tocando ? "loop.pararTudo" : "loop.tocarTudo");
export const desfazer = () => cmd("loop.desfazer");
export const tocarBateria = () => cmd("bateria.tocar");
export const andamentoDoLoop = () => cmd("loop.andamento");  // o motor calcula pela duração gravada e devolve no transporte
export function virada() {
  if (loop.bateria) { loop.virada = true; noTransporte.avisa(); } else avisar(T.bateria.viradaParada);
  cmd("bateria.virada");
}

// marcador de tempo: um só para todas as faixas. Tocando, o som pula para lá; parado, o próximo Tocar começa dali.
export function irPara(pos, enviar) {
  loop.pos = pos;
  noMarcador.avisa();
  if (enviar) cmd("loop.posicao", pos);
}
export const irParaNaGravacao = (f, g, enviar) => irPara(posicaoNoLoop(f.corte, g), enviar);
export const marcadorNaGravacao = f => loop.existe ? posicaoNaGravacao(f.corte, loop.pos) : null;

// corte: vale para o loop inteiro
let ultimoCorte = 0;
export function enviarCorte(f, final) {
  const agora = performance.now();
  if (!final && agora - ultimoCorte <= 60) return;
  ultimoCorte = agora;
  cmd("loop.corte", { ini: f.corte.ini, fim: f.corte.fim, aparos: f.corte.aparos.map(r => [r.a, r.b]) });
}
export const corteAutomatico = () => cmd("loop.corteAuto");
export const pedirDetalhe = (f, de, ate) => cmd("faixa.detalhe", { id: f.id, de, ate });

// ---------- o que o motor informa ----------
ouvir("transporte", d => {
  Object.assign(loop, { tocando: d.tocando, bateria: d.bateria, virada: !!d.virada, passo: d.passo, dur: d.dur, seg: d.seg, compasso: d.compasso, batida: d.batida,
    existe: d.dur > 0, gravando: d.faixas.some(f => f.estado === "gravando" || f.estado === "aguardando") });
  if (!loop.segurando) loop.pos = d.pos;
  if (d.instrumento !== undefined) receber("instrumento", d.instrumento);
  receber("bateria.bpm", d.bpm);
  for (const x of d.faixas) {
    const f = faixaPorId(x.id);
    if (!f) continue;
    f.gravado = x.gravado; f.contagem = x.contagem; f.reservada = false;
    if (x.instrumento !== undefined && x.instrumento !== f.inst) { f.inst = x.instrumento; naFaixa.avisa(f, "dados"); }
    if (x.estado !== f.estado) {
      f.estado = x.estado;
      if (x.estado === "vazia" || (!loop.existe && ["gravando", "aguardando", "contagem"].includes(x.estado))) f.onda = null;
      naFaixa.avisa(f, "estado");
    }
  }
  noTransporte.avisa();
  noMarcador.avisa();
});

ouvir("ondas", lista => lista.forEach(o => {
  const f = faixaPorId(o.id);
  if (!f) return;
  f.onda = o;
  if (o.detalhe) f.detalhe = o.detalhe;
  let mudou = false;
  if (o.inteiro && !f.ajustando) {
    mudou = Math.abs((f.corte.total || 0) - o.total) > 0.0005;
    Object.assign(f.corte, { ini: o.ini, fim: o.fim, aparos: (o.aparos || []).map(([a, b]) => ({ a, b })), total: o.total });
  }
  if (mudou || !o.inteiro) f.detalhe = null;
  naFaixa.avisa(f, "onda", mudou);
}));

// uma faixa de um loop salvo, no loop atual: entra na primeira vazia
export function adicionarGravada(nomeDoLoop, indice) {
  if (loop.gravando) return avisar(T.loop.ocupado);
  const f = loop.faixas.find(x => x.estado === "vazia" && !x.reservada) || novaFaixa();
  f.reservada = true;                                        // a próxima vai para outra posição
  cmd("faixa.gravada", { id: f.id, loop: nomeDoLoop, indice });
}
ouvir("faixaGravada", d => {
  const f = faixaPorId(d.id);
  if (!f) return;
  f.nome = d.nome; f.mudo = !!d.mudo; loop.ultima = d.id;
  mudarVolume(f, d.vol);
  naFaixa.avisa(f, "dados");
  renumera();
  avisar(T.loop.faixaAdicionada(f.nome));
});

export function trocarFaixas(lista) {
  loop.faixas = [];
  loop.ultima = null;
  lista.forEach(d => loop.faixas.push(criar(d)));
  naLista.avisa();
}
export const primeiroIdLivre = () => proximo + 100;

export function comecar() {
  cmd("loop.reiniciar");
  for (let i = 0; i < 4; i++) novaFaixa();
}
// loop novo: as faixas de agora saem (a gravação continua em "Última sessão", na Biblioteca)
export function novoLoop() {
  loop.faixas = []; loop.ultima = null;
  comecar();
}
