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

export function afinador(base) {
  const c = componente(base), nota = c.$("afNota"), ponteiro = c.$("afPonteiro"), estado = c.$("afEstado"), info = c.$("afInfo");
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
