// Amplificador e caixa. O alto-falante mexe com o som que sai.
import { componente, ligarBotoes, ligarLuz } from "./componente.js";
import { ler, alternar } from "../estado/estado.js";
import { nosNiveis } from "../estado/aparelhos.js";
import { AMPLIFICADOR } from "../estado/parametros.js";
import { caixa, giratorio } from "./caixa.js";
import { T } from "../aparencia/textos.js";

const html = () => `
<div class="amp">
  ${caixa({ classes: "amp-head", corpo: `
    <div class="amp-row">
      <div class="amp-brand"><div class="p-title" data-e="ampTitle"></div><div class="p-sub" data-e="ampSub"></div></div>
      <button class="power" data-e="ampPower" title="${T.amplificador.ligar}" aria-label="${T.amplificador.ligar}"><span class="jewel"></span><span class="toggle"></span></button>
    </div>
    <div class="amp-row"><div class="amp-knobs">${AMPLIFICADOR.map(([c, nome]) => giratorio("amp." + c, nome)).join("")}</div></div>` })}
  <div class="amp-cab"><div class="grille"></div><div class="cab-badge" data-e="cabBadge"></div>${`<div class="speaker"><i class="cap"></i></div>`.repeat(2)}</div>
</div>`;

export function amplificador() {
  const c = componente(html()), falantes = [...c.el.querySelectorAll(".speaker")];
  ligarBotoes(c);
  ligarLuz(c, "amp.on", c.el.querySelector(".amp-head"));
  c.ouvir(c.$("ampPower"), "click", () => alternar("amp.on"));
  c.observar("instrumento", () => {
    const baixo = ler("instrumento") === 1, t = baixo ? T.amplificador.baixo : T.amplificador.guitarra;
    c.el.classList.toggle("bass", baixo);
    c.$("ampTitle").textContent = t.titulo; c.$("ampSub").textContent = t.sub; c.$("cabBadge").textContent = t.caixa;
  });
  let cone = 0, lado = 1;
  c.quando(nosNiveis, d => {
    const db = d.saida > 0 ? 20 * Math.log10(d.saida) : -100;
    cone = Math.max(Math.max(0, Math.min(1, (db + 42) / 40)), cone * 0.6);      // −42 dB parado, −2 dB no máximo
    lado = -lado;
    const k = cone < 0.01 ? 0 : cone * (lado > 0 ? 1 : 0.35);
    falantes.forEach(f => f.style.setProperty("--k", k.toFixed(3)));
  });
  return c;
}
