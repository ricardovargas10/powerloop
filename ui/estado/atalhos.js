// Atalhos do teclado e globais (com o PowerLoop em segundo plano ou pelo Stream Deck): a lista, o que está salvo e o que cada um faz.
import { cmd, ouvir } from "./ponte.js";
import { PEDAIS } from "./parametros.js";
import { ler, mudar, alternar } from "./estado.js";
import { loop, gravar, mudarMudo, desfazer, tocarOuParar, tocarBateria, virada } from "./loop.js";
import { usar } from "./predefinicoes.js";
import { guardar, abrirTexto } from "./guardar.js";
import { janelas, abrir, fechar, avisar } from "./janelas.js";
import { menu, menuAberto, voltar, avancar } from "./navegacao.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

const G = T.atalhos.grupos, A = T.atalhos.acoes, ate = n => Array.from({ length: n }, (_, i) => i + 1);
export const ACOES = [
  { grupo: G.loop }, ...ate(9).flatMap(n => [{ id: "rec" + n, nome: A.rec(n) }, { id: "mudo" + n, nome: A.mudo(n) }]), ...["desfazer", "pararTudo", "metronomo", "contagem"].map(id => ({ id, nome: A[id] })),
  { grupo: G.bateria }, ...["bateria", "virada", "tap"].map(id => ({ id, nome: A[id] })),
  { grupo: G.pedais }, ...PEDAIS.map(p => ({ id: "pedal." + p.id, nome: p.nome })),
  { grupo: G.predefinicoes }, ...ate(4).map(n => ({ id: "som" + n, nome: A.som(n) })),
  { grupo: G.voz }, { id: "mudoVoz", nome: A.mudoVoz },
  { grupo: G.geral }, ...["instrumento", "afinador", "voltar", "avancar", "telaCheia"].map(id => ({ id, nome: A[id] }))
];
const PADRAO = {
  local: { desfazer: "KeyZ", pararTudo: "Space", bateria: "KeyB", virada: "KeyV", tap: "KeyT", telaCheia: "F11", mudoVoz: "KeyM", voltar: "Alt+ArrowLeft", avancar: "Alt+ArrowRight" },
  // globais precisam de Ctrl ou Alt. Ctrl+Alt com número ou letra pode ser um símbolo do teclado (é o mesmo que AltGr: no ABNT2, ¹ ² ³ £ ¢ ¬): nunca de fábrica com 1 a 6
  global: { desfazer: "Ctrl+Alt+KeyZ", pararTudo: "Ctrl+Alt+Space", bateria: "Ctrl+Alt+KeyB", mudoVoz: "Ctrl+Alt+KeyM", metronomo: "Ctrl+Alt+F5", "pedal.gate": "Ctrl+Alt+F6", "pedal.rev": "Ctrl+Alt+F7",
    "pedal.comp": "Ctrl+Alt+F8", "pedal.fuzz": "Ctrl+Alt+F9", "pedal.dist": "Ctrl+Alt+F10", instrumento: "Ctrl+Alt+F11" }
};
ate(9).forEach(n => { PADRAO.local["rec" + n] = "Digit" + n; PADRAO.local["mudo" + n] = "Shift+Digit" + n; });
ate(4).forEach(n => { PADRAO.local["som" + n] = "F" + n; PADRAO.global["rec" + n] = "Ctrl+Shift+F" + n; PADRAO.global["mudo" + n] = "Ctrl+Alt+Shift+Digit" + n; PADRAO.global["som" + n] = "Ctrl+Alt+F" + n; });

export const atalhos = { local: { ...PADRAO.local }, global: { ...PADRAO.global }, recusados: new Set(), esperando: null };   // esperando = { acao, tipo } enquanto a pessoa escolhe a tecla
export const nosAtalhos = sinal();
// pedal de plugin: ganha uma linha na lista de atalhos; sem nome, sai dela. A tecla escolhida continua guardada
export function acaoDePedal(id, nome) {
  const i = ACOES.findIndex(a => a.id === "pedal." + id);
  if (i >= 0) ACOES.splice(i, 1);
  if (nome) ACOES.splice(ACOES.findIndex(a => a.grupo === G.predefinicoes), 0, { id: "pedal." + id, nome });
  nosAtalhos.avisa();
}

// ---------- nomes das teclas ----------
const NOMES = { Space: "Espaço", ArrowUp: "↑", ArrowDown: "↓", ArrowLeft: "←", ArrowRight: "→", Minus: "-", Equal: "=", Comma: ",", Period: ".", Slash: ";", Semicolon: "Ç",
  BracketLeft: "´", BracketRight: "[", Backslash: "]", Quote: "~", Backquote: "'", IntlRo: "/", PageUp: "PgUp", PageDown: "PgDn" };
export function nomeDaTecla(combo) {
  if (!combo) return "";
  const mods = combo.split("+"), base = mods.pop();
  return (mods.includes("Ctrl") ? "Ctrl+" : "") + (mods.includes("Alt") ? "Alt+" : "") + (mods.includes("Shift") ? "⇧" : "") +
    (NOMES[base] || base.replace(/^Key/, "").replace(/^Digit/, "").replace(/^Numpad/, "Num "));
}
export const teclaDe = acao => nomeDaTecla(atalhos.local[acao]);
const comboDe = e => (e.ctrlKey ? "Ctrl+" : "") + (e.altKey ? "Alt+" : "") + (e.shiftKey ? "Shift+" : "") + e.code;

// ---------- salvar e trocar ----------
export const registrarGlobais = () => cmd("atalhos.globais", Object.entries(atalhos.global).filter(([, c]) => c).map(([acao, combo]) => ({ acao, combo })));
function salvar() {
  guardar("atalhos", atalhos.local);
  guardar("atalhosGlobais", { ...atalhos.global, versao: 2 });
  registrarGlobais();
  nosAtalhos.avisa();
}
export function esperarTecla(acao, tipo) {
  const e = atalhos.esperando;
  atalhos.esperando = e && e.acao === acao && e.tipo === tipo ? null : { acao, tipo };
  if (atalhos.esperando && tipo === "global") cmd("atalhos.globais", []); else registrarGlobais();     // solta os globais para poder escolher um deles
  nosAtalhos.avisa();
}
export function cancelarEspera() {
  if (!atalhos.esperando) return;
  atalhos.esperando = null;
  registrarGlobais();
  nosAtalhos.avisa();
}
export function restaurarPadrao() {
  atalhos.local = { ...PADRAO.local }; atalhos.global = { ...PADRAO.global };
  salvar();
  avisar(T.atalhos.restaurados);
}
function escolher(e) {
  e.preventDefault(); e.stopPropagation();
  if (["Shift", "Control", "Alt", "AltGraph", "Meta"].includes(e.key)) return;
  const { acao, tipo } = atalhos.esperando, mapa = atalhos[tipo], comMod = e.ctrlKey || e.altKey;
  if (e.key === "Escape" && !comMod) return cancelarEspera();
  if ((e.key === "Delete" || e.key === "Backspace") && !comMod) { atalhos.esperando = null; mapa[acao] = ""; return salvar(); }
  if (tipo === "global" && !comMod) return avisar(T.atalhos.exigeModificador);
  const c = comboDe(e), outra = Object.keys(mapa).find(a => a !== acao && mapa[a] === c);
  atalhos.esperando = null;
  if (outra) { mapa[outra] = ""; avisar(T.atalhos.removido(nomeDaTecla(c), (ACOES.find(x => x.id === outra) || {}).nome)); }
  mapa[acao] = c;
  salvar();
}

// até a 0.2.10 cada faixa tinha um Play: hoje é o Mudo dela
function converter(m) {
  ate(9).forEach(n => { if ("play" + n in m) { if (!("mudo" + n in m)) m["mudo" + n] = m["play" + n]; delete m["play" + n]; } });
  return m;
}
// até a 0.4.11 (sem versão no arquivo), Gravar era Ctrl+Alt+1 a 4. Quem estava com o padrão passa para o novo; o que a pessoa escolheu fica
function semAltGr({ versao = 1, ...m }) {
  if (versao < 2) ate(4).forEach(n => { const novo = PADRAO.global["rec" + n]; if (m["rec" + n] === "Ctrl+Alt+Digit" + n && !Object.values(m).includes(novo)) m["rec" + n] = novo; });
  return m;
}
export function lerAtalhos(d) {
  const l = abrirTexto(d.atalhos), g = abrirTexto(d.atalhosGlobais);
  if (l) atalhos.local = { ...PADRAO.local, ...converter(l) };
  if (g) atalhos.global = { ...PADRAO.global, ...semAltGr(converter(g)) };
  registrarGlobais();
  nosAtalhos.avisa();
}

// ---------- o que cada ação faz ----------
let toques = [];
export function tap() {
  const agora = performance.now();
  toques = [...toques.filter(t => agora - t < 2500), agora];
  if (toques.length >= 2) mudar("bateria.bpm", Math.round(60000 / ((agora - toques[0]) / (toques.length - 1))));
}
const FAZ = {
  desfazer, pararTudo: tocarOuParar, metronomo: () => alternar("loop.metronomo"), contagem: () => alternar("loop.contagem"), bateria: tocarBateria, virada, tap,
  mudoVoz: () => alternar("voz.mudo"), instrumento: () => mudar("instrumento", ler("instrumento") === 1 ? 0 : 1),
  afinador: () => janelas.aberta === "afinador" ? fechar() : abrir("afinador"), telaCheia: () => cmd("telaCheia"), voltar, avancar
};
export function executar(acao, e) {
  const m = acao.match(/^(rec|mudo|som)(\d)$/);
  if (m) {
    const f = loop.faixas[+m[2] - 1];
    if (m[1] === "som") usar(+m[2] - 1);
    else if (f) m[1] === "rec" ? gravar(f, e) : mudarMudo(f, !f.mudo);
  }
  else if (acao.startsWith("pedal.")) { if (PEDAIS.some(p => p.id === acao.slice(6))) alternar(acao.slice(6) + ".on"); }
  else if (FAZ[acao]) FAZ[acao]();
}

export function ligarTeclado() {
  window.addEventListener("keydown", e => { if (atalhos.esperando) escolher(e); }, true);
  document.addEventListener("keydown", e => {
    if (janelas.aberta && e.key === "Escape") return fechar();
    if (menu.aberto && e.key === "Escape") return menuAberto(false);
    if (janelas.aberta && janelas.aberta !== "afinador") return;
    if (e.metaKey || e.repeat || ["Control", "Alt", "Shift"].includes(e.key)) return;
    if (e.target.closest && e.target.closest("input:not([type=range]), textarea, .dd")) return;
    const c = comboDe(e), acao = Object.keys(atalhos.local).find(a => atalhos.local[a] === c);
    if (!acao) return;
    if (janelas.aberta === "afinador" && acao !== "afinador" && acao !== "telaCheia") return;      // o instrumento está mudo: nada de gravar ou tocar
    e.preventDefault();
    executar(acao, e);
  });
  // os botões laterais do mouse voltam e avançam, como no navegador
  addEventListener("mouseup", e => { if (e.button !== 3 && e.button !== 4) return; e.preventDefault(); if (!janelas.aberta) e.button === 3 ? voltar() : avancar(); });
  // botão clicado não fica com a barra de espaço
  document.addEventListener("click", e => { const b = e.target.closest && e.target.closest("button"); if (b && !b.closest(".dd, .modal")) b.blur(); });
}
ouvir("atalho", acao => executar(acao));
ouvir("atalhosFalha", lista => { atalhos.recusados = new Set(lista || []); nosAtalhos.avisa(); });
