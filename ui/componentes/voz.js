// Página Voz: nível, tratamento, ambiência, harmonia e efeito.
import { componente, ligarGrupos } from "./componente.js";
import { opcoes, regua, ligarReguas, ligarBotao } from "./controles.js";
import { medidor } from "./medidor.js";
import { icone, trocarIcone } from "./icones.js";
import { ler, restaurarFabrica } from "../estado/estado.js";
import { avisar } from "../estado/janelas.js";
import { VOZ } from "../estado/parametros.js";
import { aparelhos as ap, nosAparelhos, nomeCurto } from "../estado/aparelhos.js";
import { T } from "../aparencia/textos.js";

const V = T.voz, SOM = [...VOZ.controles.map(([id]) => id), VOZ.dobra[0], "harmonia", "zoeira"].map(id => "voz." + id), nomeDe = Object.fromEntries([...VOZ.controles, VOZ.dobra].map(([c, nome]) => [c, nome]));
const reguas = ids => ids.map(id => regua("voz." + id, id === VOZ.dobra[0] ? V.dobra : nomeDe[id])).join("");
const bloco = (titulo, corpo) => `<section class="caixa cheia"><h2 class="t2">${titulo}</h2>${corpo}</section>`;
const html = () => `
<div class="voz">
  <div class="linha entre quebra cabeca">
    <div class="linha quebra"><h1 class="t1">${T.paginas.voz}</h1><span class="linha s" data-e="vozNivel"><span data-e="vozAparelho"></span></span></div>
    <div class="linha quebra"><button class="bt liso" data-e="vozRestaurar">${icone("restaurar")}${V.restaurar}</button><button class="bt" data-e="voiceFs">${V.efeitos}</button><button class="bt" data-e="vozOuvirFs" title="${V.dicaOuvir}">${icone("fone")}${V.ouvir}</button><button class="bt" data-e="vozMudoFs" title="${V.dicaMudo}">${icone("voz")}${V.mudo}</button></div>
  </div>
  <div class="colunas">
    ${bloco(V.tratamento, reguas(["limpeza", "compressor", "grave", "médio", "agudo"]))}${bloco(V.ambiencia, reguas(["reverb", "eco", "dobra", "volume"]))}
    ${bloco(V.harmonia, opcoes("voz.harmonia", VOZ.harmonia))}${bloco(V.modificador, opcoes("voz.zoeira", VOZ.zoeira))}
  </div>
</div>`;

export function voz() {
  const c = componente(html());
  ligarReguas(c); ligarGrupos(c);
  ligarBotao(c, c.$("voiceFs"), "voz.on"); ligarBotao(c, c.$("vozMudoFs"), "voz.mudo"); ligarBotao(c, c.$("vozOuvirFs"), "voz.fone");
  c.ouvir(c.$("vozRestaurar"), "click", () => avisar(V.restaurada, restaurarFabrica(SOM)));
  c.observar("voz.mudo", () => trocarIcone(c.$("vozMudoFs").firstElementChild, ler("voz.mudo") ? "vozMudo" : "voz"));
  c.$("vozNivel").prepend(c.usar(medidor("voz")));
  const aparelho = () => { const nome = ap.vozEscolha === "auto" ? ap.vozDetectada : ap.vozEscolha; c.$("vozAparelho").textContent = nome ? nomeCurto(nome) : T.ajustes.semMicrofone; };
  c.quando(nosAparelhos, aparelho);
  aparelho();
  return c;
}
