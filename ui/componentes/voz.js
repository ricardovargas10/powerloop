// Canal de voz.
import { componente, ligarBotoes, ligarGrupos, ligarLuz } from "./componente.js";
import { ler, alternar } from "../estado/estado.js";
import { VOZ } from "../estado/parametros.js";
import { caixa, giratorio, giratorios, etiquetas, pisar } from "./caixa.js";
import { T } from "../aparencia/textos.js";

const V = T.voz;
const html = () => caixa({ classes: "voice", topo: V.topo, titulo: V.titulo, sub: V.sub, corpo: `
  ${giratorios("voz.", VOZ.controles, 4, "knob sm")}
  <div class="v-split">
    <div class="v-block">
      <div class="v-block-title"><span>${V.dobra}</span><span class="led sm lit"></span></div>
      <div class="v-row v-centro">${giratorio("voz." + VOZ.dobra[0], VOZ.dobra[1], "knob sm")}</div>
    </div>
    <div class="v-block">
      <div class="v-block-title"><span>${V.harmonia}</span><span class="led sm" data-e="luzHarmonia"></span></div>
      ${etiquetas("voz.harmonia", VOZ.harmonia)}
      <div class="p-sub v-nota">${V.notaHarmonia}</div>
    </div>
  </div>
  <div class="v-block"><div class="v-block-title"><span>${V.modificador}</span></div>${etiquetas("voz.zoeira", VOZ.zoeira)}</div>
  <div class="v-foot">
    ${pisar({ e: "voiceFs", rotulo: V.efeitos })}
    ${pisar({ e: "vozMudoFs", rotulo: V.mudo, atalho: "mudoVoz", classes: "fs fs-mudo", dica: V.dicaMudo })}
    ${pisar({ e: "vozOuvirFs", rotulo: V.ouvir, classes: "fs fs-ouvir", dica: V.dicaOuvir })}
  </div>` });

export function voz() {
  const c = componente(html());
  ligarBotoes(c); ligarGrupos(c); ligarLuz(c, "voz.on");
  c.observar("voz.harmonia", () => c.$("luzHarmonia").classList.toggle("lit", ler("voz.harmonia") > 0));
  c.ouvir(c.$("voiceFs"), "click", () => alternar("voz.on"));
  [["vozMudoFs", "voz.mudo"], ["vozOuvirFs", "voz.fone"]].forEach(([e, id]) => {
    c.ouvir(c.$(e), "click", () => alternar(id));
    c.observar(id, () => c.$(e).classList.toggle("ligado", !!ler(id)));
  });
  return c;
}
