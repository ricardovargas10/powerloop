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
<div class="af-cordas num" data-e="afCordas" aria-label="${A.cordas}"></div>
<div class="af-pe"><span>${A.afinacao}</span><span>${A.mudo}</span></div>`;
// as cordas de cada instrumento e a altura de cada nota, em semitons
const CORDAS = [["E2", "A2", "D3", "G3", "B3", "E4"], ["E1", "A1", "D2", "G2"], ["E2", "A2", "D3", "G3", "B3", "E4"]];
const altura = nome => NOTAS.indexOf(nome.slice(0, -1)) + 12 * +nome.slice(-1);

export function afinador() {
  const c = janela({ nome: "afinador", rotulo: A.titulo, classes: "af-box", html: html() }), nota = c.$("afNota"), ponteiro = c.$("afPonteiro"), estado = c.$("afEstado"), info = c.$("afInfo");
  const cordas = () => CORDAS[ler("instrumento")] || CORDAS[0];
  // a corda mais próxima da nota que está soando
  function marcarCorda(d) {
    const toca = d && d.nota + 12 * d.oitava + d.cents / 100, longe = cordas().map(x => Math.abs(altura(x) - toca)), qual = d ? longe.indexOf(Math.min(...longe)) : -1;
    [...c.$("afCordas").children].forEach((el, i) => el.classList.toggle("on", i === qual));
  }
  let semSinal = 0;
  function mostrar(d) {
    if (!d || !d.ok) {
      if (d && ++semSinal < 8) return;                       // segura a última leitura por um instante
      nota.innerHTML = "–<small></small>"; nota.classList.remove("certo");
      ponteiro.classList.add("sem"); ponteiro.style.left = "50%";
      estado.textContent = T.afinador.tocar; estado.classList.remove("certo");
      info.textContent = ""; marcarCorda(null);
      return;
    }
    semSinal = 0; marcarCorda(d);
    const certo = Math.abs(d.cents) <= 5;
    nota.innerHTML = NOTAS[d.nota] + "<small>" + d.oitava + "</small>";
    nota.classList.toggle("certo", certo);
    ponteiro.classList.remove("sem"); ponteiro.style.left = (50 + Math.max(-50, Math.min(50, d.cents))) + "%";
    estado.textContent = certo ? T.afinador.afinado : d.cents < 0 ? T.afinador.abaixo : T.afinador.acima;
    estado.classList.toggle("certo", certo);
    info.textContent = d.freq.toFixed(1).replace(".", ",") + " Hz, " + (d.cents >= 0 ? "+" : "−") + Math.abs(Math.round(d.cents)) + " cents";
  }
  c.quando(naLeitura, mostrar);
  c.aoMostrar((aberta, estava) => { if (aberta && !estava) { semSinal = 99; c.$("afCordas").innerHTML = cordas().map(x => `<span>${x}</span>`).join(""); mostrar(null); c.$("fechar").focus(); } });
  return c;
}
