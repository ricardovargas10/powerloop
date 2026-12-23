// Sincronia das gravações: o atraso medido pelo Calibrar e o ajuste à mão, para a guitarra e para o microfone.
import { cmd, ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";

const vazio = () => ({ ajuste: 0, total: 0, medido: 0, aparelho: true });      // medido: 1 mediu, −1 não captou, 0 não mediu
export const sincronia = { medindo: false, guitarra: vazio(), microfone: vazio() };
export const naSincronia = sinal();

export const pedirSincronia = () => cmd("sincronia.pedir");
export const calibrar = () => cmd("sincronia.calibrar", true);
export const pararDeCalibrar = () => { if (sincronia.medindo) cmd("sincronia.calibrar", false); sincronia.medindo = false; };
export const ajustar = (qual, ms) => cmd("sincronia.ajuste", { qual, ms: Math.max(-100, Math.min(400, Math.round(ms))) });

ouvir("sincronia", d => { Object.assign(sincronia, d); naSincronia.avisa(); });
