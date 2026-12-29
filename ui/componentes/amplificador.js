// Amplificador e caixa. O alto-falante mexe com o som que sai.
import { componente, ligarBotoes } from "./componente.js";
import { giratorio, ligarChave } from "./controles.js";
import { icone } from "./icones.js";
import { ler } from "../estado/estado.js";
import { nosNiveis } from "../estado/aparelhos.js";
import { AMPLIFICADOR } from "../estado/parametros.js";
import { restaurar } from "../estado/cadeia.js";
import { T } from "../aparencia/textos.js";

const A = T.amplificador;
const html = () => `
<article class="aparelho amp" aria-label="${A.nome}">
  <div class="linha entre">
    <div><h2 class="t1">${A.nome}</h2><p class="amp-sub" data-e="ampSub"></p></div>
    <button class="chave" role="switch" data-e="ampPower" aria-label="${A.ligar}"></button>
  </div>
  <div class="giros">${AMPLIFICADOR.map(([c, nome]) => giratorio("amp." + c, nome, "knob arco")).join("")}</div>
  <div class="linha entre quebra fim"><div class="falantes" aria-hidden="true"><i class="speaker"><b></b></i><i class="speaker"><b></b></i></div><div class="linha" data-e="ampAcoes"><button class="bt sobre-cor" data-e="ampRestaurar">${icone("restaurar")}${T.timbre.restaurar}</button></div></div>
</article>`;

export function amplificador() {
  const c = componente(html()), falantes = [...c.el.querySelectorAll(".speaker")];
  ligarBotoes(c);
  ligarChave(c, c.$("ampPower"), "amp.on");
  c.observar("amp.on", () => { c.el.classList.toggle("on", !!ler("amp.on")); c.el.classList.toggle("off", !ler("amp.on")); });
  c.observar("instrumento", () => { const baixo = ler("instrumento") === 1; c.el.classList.toggle("bass", baixo); c.$("ampSub").textContent = baixo ? A.baixo : A.guitarra; });
  c.ouvir(c.$("ampRestaurar"), "click", () => restaurar("amp"));
  let cone = 0, lado = 1;
  c.quando(nosNiveis, d => {
    const db = d.saida > 0 ? 20 * Math.log10(d.saida) : -100;
    cone = Math.max(Math.max(0, Math.min(1, (db + 42) / 40)), cone * 0.6);      // −42 dB parado, −2 dB no máximo
    lado = -lado;
    const k = cone < 0.01 || ler("interface.semAnimacao") ? 0 : cone * (lado > 0 ? 1 : 0.35);
    falantes.forEach(f => f.style.setProperty("--k", k.toFixed(3)));
  });
  return c;
}
