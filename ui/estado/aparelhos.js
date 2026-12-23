// Entradas, saídas, atraso e níveis: o que o programa informa sobre os aparelhos de som.
import { cmd, ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

export const aparelhos = { tipo: "", tipos: [], entradas: [], saidas: [], entrada: "", saida: "", saidaEscolha: "windows", saidaWindows: "", chamadaEscolha: "",
  guitarraEscolha: "auto", guitarraDetectada: "", vozEscolha: "auto", vozDetectada: "", buffers: [], buffer: 0, taxa: 48000 };
export const situacao = { ligado: true, entrada: "-", atrasoMs: null };
export const nosAparelhos = sinal(), naSituacao = sinal(), nosNiveis = sinal();

const escolher = (campo, comando) => v => { aparelhos[campo] = v; cmd(comando, v); nosAparelhos.avisa(); };
export const escolherGuitarra = escolher("guitarraEscolha", "guitarra"), escolherMicrofone = escolher("vozEscolha", "voz"), escolherSaida = escolher("saidaEscolha", "saida"),
  escolherChamada = escolher("chamadaEscolha", "chamada"), escolherModo = escolher("tipo", "modo"), escolherBuffer = escolher("buffer", "buffer");

// a latência total ou, sem som, o motivo. cor: "alto" acima de 25 ms ou sem som, "medio" com a entrada desativada
export function latencia() {
  const s = situacao, S = T.ajustes.situacao, ms = Math.round(s.atrasoMs);
  if (s.atrasoMs === null) return { texto: "— ms", cor: "" };
  if (!s.ligado) return { texto: S.semSaida, cor: "alto" };
  if (!s.entrada) return aparelhos.guitarraEscolha === "" ? { texto: S.semEntrada, cor: "medio" } : { texto: S.semInstrumento, cor: "alto" };
  return { texto: ms + " ms", cor: ms <= 25 ? "" : "alto" };
}

ouvir("dispositivos", d => { Object.assign(aparelhos, d); nosAparelhos.avisa(); });
ouvir("status", d => { Object.assign(situacao, d); naSituacao.avisa(); });
ouvir("nivel", d => nosNiveis.avisa(d));

// "Microfone (USB Microphone)" → ["Microfone", "USB Microphone"]
export const partesDoNome = n => { const m = String(n).match(/^(.*?)\s*\((.*)\)$/); return m ? [m[1], m[2]] : [String(n), ""]; };
// nome curto, em uma linha: "Microfone · USB"
export function nomeCurto(n) {
  const [a, b] = partesDoNome(n);
  if (/voicemeeter|cable/i.test(a)) return a;
  const marca = b.replace(/\((R|TM)\)/gi, "").replace(/\b(High Definition Audio|Audio|Microphone|Device|VB-Audio)\b/gi, "").trim().split(/\s+/)[0];
  return marca ? a + " · " + marca : a;
}
