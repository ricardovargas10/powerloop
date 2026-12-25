// Botão giratório. valor = { id, ler, mudar, observar, texto, doTexto, passos, fabrica } (veja valorDe em estado/estado.js)
// Arrastar ou girar a roda do mouse ajusta, Shift deixa o ajuste mais fino, clique duplo volta ao valor de fábrica e clicar no número permite digitar.
import { arrastavel } from "./arrastar.js";

const NS = "http://www.w3.org/2000/svg";
const cabe = v => Math.max(0, Math.min(100, v)), fino = e => e.shiftKey ? .1 : 1;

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
  leitura.className = "k-val" + (valor.doTexto ? " digita" : "");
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
  // n passos de um tamanho; nas opções (1/8, 1/4…), n opções
  function andar(n, tamanho, e) {
    const fim = valor.passos && valor.passos.length - 1;
    valor.mudar(cabe(fim ? (Math.round(valor.ler() / 100 * fim) + n) / fim * 100 : valor.ler() + n * tamanho * fino(e)));
  }

  // ---------- digitar o valor ----------
  let campo = null, abriu = 0;
  function digitar() {
    if (campo || !valor.doTexto) return;
    const antes = valor.texto(valor.ler());
    campo = document.createElement("input"); campo.className = "k-campo"; campo.value = antes; campo.maxLength = 12; campo.spellcheck = false; campo.setAttribute("aria-label", rotulo);
    campo.addEventListener("keydown", e => { if (e.key !== "Enter" && e.key !== "Escape") return; e.preventDefault(); e.stopPropagation(); fechar(e.key === "Enter" && campo.value !== antes); dial.focus(); });
    campo.addEventListener("blur", () => fechar(campo && campo.value !== antes));
    leitura.replaceChildren(campo); campo.focus(); campo.select(); abriu = performance.now();
  }
  function fechar(vale) {
    if (!campo) return;
    const texto = campo.value;
    campo = null;                                              // antes de sair da página: tirar o campo também chama o blur
    if (vale) valor.mudar(valor.doTexto(texto));
    leitura.textContent = valor.texto(valor.ler());
  }
  leitura.addEventListener("click", digitar);

  // pelo teclado, o botão é uma régua: setas mudam de 1 em 1, PageUp e PageDown de 10 em 10, Enter abre o campo
  dial.tabIndex = 0; dial.setAttribute("role", "slider"); dial.setAttribute("aria-label", rotulo); dial.setAttribute("aria-valuemin", 0); dial.setAttribute("aria-valuemax", 100);
  dial.addEventListener("keydown", e => {
    const passo = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1, PageUp: 10, PageDown: -10 }[e.key];
    if (e.target !== dial || !(passo || (e.key === "Enter" && valor.doTexto)) || e.ctrlKey || e.altKey) return;
    e.preventDefault(); e.stopPropagation();
    if (passo) andar(passo, 1, e); else digitar();
  });
  let roda = 0;
  dial.addEventListener("wheel", e => {
    if (e.ctrlKey) return;
    e.preventDefault();
    const cada = valor.passos ? 100 : 10, n = Math.trunc((roda -= e.deltaY || e.deltaX) / cada);      // com Shift, o navegador manda a roda para o lado
    if (n) { roda -= n * cada; andar(n, .2, e); }
  }, { passive: false });
  el.addEventListener("dblclick", e => {
    if (e.target === nome || (campo && performance.now() - abriu > 500)) return;      // no campo aberto há mais tempo, o clique duplo é do texto
    fechar(false); valor.mudar(valor.fabrica);
  });

  const parar = valor.observar(() => { const v = valor.ler(), texto = valor.texto(v); mostrar(v); if (!campo) leitura.textContent = texto; dial.setAttribute("aria-valuenow", Math.round(v)); dial.setAttribute("aria-valuetext", texto); });
  arrastavel(dial, e => {
    if (e.target === campo) return null;
    const y0 = e.clientY, noNumero = leitura.contains(e.target);
    let y = y0, v = valor.ler();
    return {
      mover(ev) { v += (y - ev.clientY) * .6 * fino(ev); y = ev.clientY; valor.mudar(cabe(v)); },
      soltar(ev, concluido) { if (concluido && noNumero && Math.abs(ev.clientY - y0) < 4) digitar(); }      // no anel, o número fica dentro do botão
    };
  });
  return { el, remover() { parar(); el.remove(); } };
}
