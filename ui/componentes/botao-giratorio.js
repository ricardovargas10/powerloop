// Botão giratório. valor = { id, ler, mudar, observar, texto } (veja valorDe em estado/estado.js)
const NS = "http://www.w3.org/2000/svg";

export function botaoGiratorio({ rotulo, valor, classes = "knob" }) {
  const el = document.createElement("div");
  el.className = classes;
  if (valor.id) el.dataset.p = valor.id;
  const arco = el.classList.contains("arco"), dial = document.createElement("div"), svg = document.createElementNS(NS, "svg");
  const traco = (nome, atributos) => { const x = document.createElementNS(NS, nome); Object.entries(atributos).forEach(([k, v]) => x.setAttribute(k, v)); svg.appendChild(x); return x; };
  dial.className = "k-dial";
  svg.setAttribute("viewBox", arco ? "0 0 92 92" : "0 0 76 76");
  dial.appendChild(svg);
  const nome = document.createElement("div"), leitura = document.createElement("div");
  nome.className = "k-label"; nome.textContent = rotulo;
  leitura.className = "k-val";
  let mostrar;
  if (arco) {                                                    // anel que enche, com o valor no meio
    traco("circle", { class: "k-trilho", cx: 46, cy: 46, r: 38, "stroke-dasharray": "179 300" });
    const cheio = traco("circle", { class: "k-cheio", cx: 46, cy: 46, r: 38 });
    mostrar = v => cheio.setAttribute("stroke-dasharray", `${(v * 1.79).toFixed(1)} 300`);
    dial.append(leitura); el.append(dial, nome);
  } else {                                                       // o do pedal: corpo recartilhado, ponteiro e escala de 11 marcas
    for (let i = 0; i <= 10; i++) {
      const a = (-135 + i * 27) * Math.PI / 180, cheio = i % 5 === 0;
      traco("line", { x1: 38 + Math.sin(a) * 31, y1: 38 - Math.cos(a) * 31, x2: 38 + Math.sin(a) * 36, y2: 38 - Math.cos(a) * 36, "stroke-width": cheio ? 2.4 : 1.4, opacity: cheio ? .95 : .6 });
    }
    dial.insertAdjacentHTML("beforeend", '<div class="k-body"><div class="k-cap"></div><div class="k-rot"><div class="k-ptr"></div></div></div>');
    const giro = dial.querySelector(".k-rot");
    mostrar = v => { giro.style.transform = `rotate(${-135 + v * 2.7}deg)`; };
    el.append(dial, nome, leitura);
  }
  // pelo teclado, o botão é uma régua: setas mudam de 1 em 1
  dial.tabIndex = 0; dial.setAttribute("role", "slider"); dial.setAttribute("aria-label", rotulo); dial.setAttribute("aria-valuemin", 0); dial.setAttribute("aria-valuemax", 100);
  dial.addEventListener("keydown", e => {
    const passo = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key];
    if (!passo || e.ctrlKey || e.altKey) return;
    e.preventDefault(); e.stopPropagation();
    valor.mudar(Math.max(0, Math.min(100, valor.ler() + passo * (e.shiftKey ? 10 : 1))));
  });

  const parar = valor.observar(() => { const v = valor.ler(), texto = valor.texto(v); mostrar(v); leitura.textContent = texto; dial.setAttribute("aria-valuenow", Math.round(v)); dial.setAttribute("aria-valuetext", texto); });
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
