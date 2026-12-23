// Janela do afinador. Enquanto está aberta, o instrumento fica mudo.
import { componente } from "./componente.js";
import { ler } from "../estado/estado.js";
import { janelas, nasJanelas, fechar } from "../estado/janelas.js";
import { ouvir } from "../estado/ponte.js";
import { sinal } from "../estado/sinal.js";
import { T } from "../aparencia/textos.js";

const NOTAS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
const naLeitura = sinal();
ouvir("afinador", d => naLeitura.avisa(d));

const A = T.afinador;
const html = () => `
<div class="modal" data-e="afinador" role="dialog" aria-modal="true" aria-label="${A.titulo}" hidden>
  <div class="modal-box af-box">
    <div class="af-topo"><b>${A.titulo}</b><button class="af-fechar" data-e="afFechar" aria-label="${T.geral.fechar}">✕</button></div>
    <div class="af-nota" data-e="afNota">–<small></small></div>
    <div class="af-escala"><div class="af-centro"></div><div class="af-ponteiro sem" data-e="afPonteiro"></div></div>
    <div class="af-marcas"><span>−50</span><span>0</span><span>+50</span></div>
    <div class="af-estado" data-e="afEstado"></div>
    <div class="af-info" data-e="afInfo"></div>
    <p class="af-aviso">${A.mudo}</p>
  </div>
</div>`;

export function afinador() {
  const c = componente(html()), nota = c.$("afNota"), ponteiro = c.$("afPonteiro"), estado = c.$("afEstado"), info = c.$("afInfo");
  let semSinal = 0;
  function mostrar(d) {
    if (!d || !d.ok) {
      if (d && ++semSinal < 8) return;                       // segura a última leitura por um instante
      nota.innerHTML = "–<small></small>"; nota.classList.remove("certo");
      ponteiro.classList.add("sem"); ponteiro.style.left = "50%";
      estado.textContent = T.afinador.tocar; estado.classList.remove("certo");
      info.textContent = T.afinador.cordas[ler("instrumento")];
      return;
    }
    semSinal = 0;
    const certo = Math.abs(d.cents) <= 5;
    nota.innerHTML = NOTAS[d.nota] + "<small>" + d.oitava + "</small>";
    nota.classList.toggle("certo", certo);
    ponteiro.classList.remove("sem"); ponteiro.style.left = (50 + Math.max(-50, Math.min(50, d.cents))) + "%";
    estado.textContent = certo ? T.afinador.afinado : d.cents < 0 ? T.afinador.abaixo : T.afinador.acima;
    estado.classList.toggle("certo", certo);
    info.textContent = d.freq.toFixed(1).replace(".", ",") + " Hz · " + (d.cents >= 0 ? "+" : "−") + Math.abs(Math.round(d.cents)) + " cents";
  }
  c.quando(naLeitura, mostrar);
  c.quando(nasJanelas, () => {
    const abrir = janelas.aberta === "afinador";
    if (abrir === !c.el.hidden) return;
    c.el.hidden = !abrir;
    if (abrir) { semSinal = 99; mostrar(null); c.$("afFechar").focus(); }
  });
  c.ouvir(c.$("afFechar"), "click", fechar);
  c.ouvir(c.el, "mousedown", e => { if (e.target === c.el) fechar(); });
  return c;
}
