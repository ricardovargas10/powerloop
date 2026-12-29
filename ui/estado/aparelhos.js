// Entradas, saídas, atraso e níveis: o que o programa informa sobre os aparelhos de som.
import { cmd, ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";
import { ler, mudar } from "./estado.js";
import { avisar } from "./janelas.js";
import { T } from "../aparencia/textos.js";

export const aparelhos = { tipo: "", tipos: [], entradas: [], saidas: [], entrada: "", saida: "", saidaEscolha: "windows", saidaWindows: "", chamadaEscolha: "",
  guitarraEscolha: "auto", guitarraDetectada: "", vozEscolha: "auto", vozDetectada: "", buffers: [], buffer: 0, taxa: 48000 };
export const situacao = { ligado: true, entrada: "-", atrasoMs: null, cpu: 0, falhas: 0 };
export const nosAparelhos = sinal(), naSituacao = sinal(), nosNiveis = sinal();

const escolher = (campo, comando) => v => { aparelhos[campo] = v; cmd(comando, v); nosAparelhos.avisa(); };
export const escolherGuitarra = escolher("guitarraEscolha", "guitarra"), escolherMicrofone = escolher("vozEscolha", "voz"), escolherSaida = escolher("saidaEscolha", "saida"),
  abrirTransmissao = escolher("chamadaEscolha", "chamada"), escolherModo = escolher("tipo", "modo"), escolherBuffer = escolher("buffer", "buffer");

// Transmissão: um aparelho de saída a mais. Ligar volta ao último usado ou, na primeira vez, usa um cabo virtual
export const caboVirtual = () => aparelhos.saidas.find(n => /cable|voicemeeter|virtual/i.test(n)) || "";
export function escolherTransmissao(nome) { mudar("transmissao.aparelho", nome); abrirTransmissao(nome); }
export function ligarTransmissao(on) {
  if (!on) return abrirTransmissao("");
  const nome = [ler("transmissao.aparelho"), caboVirtual()].find(n => n && aparelhos.saidas.includes(n));
  if (nome) escolherTransmissao(nome); else avisar(T.ajustes.escolhaTransmissao);
}

// a latência total ou, sem som, o motivo. cor: "certo" até 10 ms, "medio" até 20 ms ou com a entrada desativada, "alto" acima disso ou sem som.
// nivel: baixa, média ou alta, só quando há um número
export function latencia() {
  const s = situacao, S = T.ajustes.situacao, ms = Math.round(s.atrasoMs);
  if (s.atrasoMs === null) return { texto: "— ms", cor: "" };
  if (!s.ligado) return { texto: S.semSaida, cor: "alto" };
  if (!s.entrada) return aparelhos.guitarraEscolha === "" ? { texto: S.semEntrada, cor: "medio" } : { texto: S.semInstrumento, cor: "alto" };
  const cor = ms <= 10 ? "certo" : ms <= 20 ? "medio" : "alto";
  return { texto: ms + " ms", cor, nivel: T.ajustes.niveisDeLatencia[cor] };
}

// o microfone em uso, ou vazio
export const microfone = () => aparelhos.vozEscolha === "auto" ? aparelhos.vozDetectada : aparelhos.vozEscolha;

ouvir("dispositivos", d => { Object.assign(aparelhos, d); if (d.chamadaEscolha) mudar("transmissao.aparelho", d.chamadaEscolha); nosAparelhos.avisa(); });
ouvir("status", d => { Object.assign(situacao, { cpu: 0, falhas: 0 }, d); naSituacao.avisa(); });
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
