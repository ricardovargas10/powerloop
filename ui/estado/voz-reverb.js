// O Reverb da voz liga e desliga sem perder a quantidade: desligado, o motor recebe zero. A voz começa com ele ligado e sem harmonia.
import { ler, mudar, observar } from "./estado.js";
import { cmd } from "./ponte.js";

const mandar = () => cmd("param", { id: "voz.reverb", v: ler("voz.reverbLigado") ? ler("voz.reverb") : 0 });
let espera = null;
export function ligarReverbDaVoz() { observar(["voz.reverb", "voz.reverbLigado"], () => { if (!espera) espera = setTimeout(() => { espera = null; mandar(); }, 15); }); mandar(); }

// som guardado antes da 0.5.1: a voz passa para o padrão novo, uma vez só
export function vozDaVersaoAnterior(st) {
  if (!st || !st.pedais || st.pedais["voz.reverbLigado"] !== undefined) return;
  mudar("voz.harmonia", 0); mudar("voz.zoeira", 0); mudar("voz.reverbLigado", 1);
  if (ler("voz.reverb") < 30) mudar("voz.reverb", 30);
}
