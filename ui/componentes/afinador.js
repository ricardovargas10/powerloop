// Janela do afinador. Enquanto está aberta, o instrumento fica mudo.
import { janela, topoDaJanela } from "./janela.js";
import { ler } from "../estado/estado.js";
import { ouvir } from "../estado/ponte.js";
import { sinal } from "../estado/sinal.js";
import { T } from "../aparencia/textos.js";

const NOTAS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
const naLeitura = sinal();
ouvir("afinador", d => naLeitura.avisa(d));

const A = T.afinador;
const html = () => `
${topoDaJanela(A.titulo)}
<div class="af-nota num" data-e="afNota">–<small></small></div>
<div class="af-estado" data-e="afEstado"></div>
<div class="af-escala" aria-hidden="true"><i class="af-centro"></i><i class="af-ponteiro sem" data-e="afPonteiro"></i></div>
<div class="af-marcas num"><span>−50</span><span data-e="afInfo"></span><span>+50</span></div>
<div class="af-pe"><span data-e="afCordas"></span><span>${A.mudo}</span></div>`;

export function afinador() {
  const c = janela({ nome: "afinador", rotulo: A.titulo, classes: "af-box", html: html() }), nota = c.$("afNota"), ponteiro = c.$("afPonteiro"), estado = c.$("afEstado"), info = c.$("afInfo");
  let semSinal = 0;
  function mostrar(d) {
    if (!d || !d.ok) {
      if (d && ++semSinal < 8) return;                       // segura a última leitura por um instante
      nota.innerHTML = "–<small></small>"; nota.classList.remove("certo");
      ponteiro.classList.add("sem"); ponteiro.style.left = "50%";
      estado.textContent = T.afinador.tocar; estado.classList.remove("certo");
      info.textContent = "";
      return;
    }
    semSinal = 0;
    const certo = Math.abs(d.cents) <= 5;
    nota.innerHTML = NOTAS[d.nota] + "<small>" + d.oitava + "</small>";
    nota.classList.toggle("certo", certo);
    ponteiro.classList.remove("sem"); ponteiro.style.left = (50 + Math.max(-50, Math.min(50, d.cents))) + "%";
    estado.textContent = certo ? T.afinador.afinado : d.cents < 0 ? T.afinador.abaixo : T.afinador.acima;
    estado.classList.toggle("certo", certo);
    info.textContent = d.freq.toFixed(1).replace(".", ",") + " Hz, " + (d.cents >= 0 ? "+" : "−") + Math.abs(Math.round(d.cents)) + " cents";
  }
  c.quando(naLeitura, mostrar);
  c.aoMostrar((aberta, estava) => { if (aberta && !estava) { semSinal = 99; c.$("afCordas").textContent = A.afinacao(A.cordas[ler("instrumento")]); mostrar(null); c.$("fechar").focus(); } });
  return c;
}
