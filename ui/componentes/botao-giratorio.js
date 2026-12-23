// Botão giratório. valor = { id, ler, mudar, observar, texto } (veja valorDe em estado/estado.js)
const NS = "http://www.w3.org/2000/svg";

export function botaoGiratorio({ rotulo, valor, classes = "knob" }) {
  const el = document.createElement("div");
  el.className = classes;
  if (valor.id) el.dataset.p = valor.id;
  const dial = document.createElement("div");
  dial.className = "k-dial";
  const svg = document.createElementNS(NS, "svg");
  svg.setAttribute("viewBox", "0 0 76 76");
  for (let i = 0; i <= 10; i++) {
    const a = (-135 + i * 27) * Math.PI / 180, l = document.createElementNS(NS, "line"), cheio = i % 5 === 0;
    const pos = { x1: 38 + Math.sin(a) * 31, y1: 38 - Math.cos(a) * 31, x2: 38 + Math.sin(a) * 36, y2: 38 - Math.cos(a) * 36 };
    Object.entries({ ...pos, stroke: "var(--accent)", "stroke-width": cheio ? 2.4 : 1.4, "stroke-linecap": "round", opacity: cheio ? .95 : .55 }).forEach(([k, v]) => l.setAttribute(k, v));
    svg.appendChild(l);
  }
  dial.appendChild(svg);
  dial.insertAdjacentHTML("beforeend", '<div class="k-body"><div class="k-cap"></div><div class="k-rot"><div class="k-ptr"></div></div></div>');
  const nome = document.createElement("div"), leitura = document.createElement("div");
  nome.className = "k-label"; nome.textContent = rotulo;
  leitura.className = "k-val";
  el.append(dial, nome, leitura);

  const giro = dial.querySelector(".k-rot");
  const parar = valor.observar(() => { const v = valor.ler(); giro.style.transform = `rotate(${-135 + v * 2.7}deg)`; leitura.textContent = valor.texto(v); });
  dial.addEventListener("pointerdown", e => {
    const y0 = e.clientY, v0 = valor.ler();
    dial.setPointerCapture(e.pointerId);
    const move = ev => valor.mudar(Math.max(0, Math.min(100, v0 + (y0 - ev.clientY) * .6)));
    const solta = () => { dial.removeEventListener("pointermove", move); dial.removeEventListener("pointerup", solta); dial.removeEventListener("pointercancel", solta); };
    dial.addEventListener("pointermove", move);
    dial.addEventListener("pointerup", solta); dial.addEventListener("pointercancel", solta);
  });
  return { el, remover() { parar(); el.remove(); } };
}
