// Canal de voz.
import { componente, ligarBotoes, ligarGrupos, ligarLuz } from "./componente.js";
import { ler, alternar } from "../estado/estado.js";

export function voz(base) {
  const c = componente(base);
  ligarBotoes(c); ligarGrupos(c); ligarLuz(c, "voz.on");
  c.observar("voz.harmonia", () => c.$("luzHarmonia").classList.toggle("lit", ler("voz.harmonia") > 0));
  c.ouvir(c.$("voiceFs"), "click", () => alternar("voz.on"));
  [["vozMudoFs", "voz.mudo"], ["vozOuvirFs", "voz.fone"]].forEach(([e, id]) => {
    c.ouvir(c.$(e), "click", () => alternar(id));
    c.observar(id, () => c.$(e).classList.toggle("ligado", !!ler(id)));
  });
  return c;
}
