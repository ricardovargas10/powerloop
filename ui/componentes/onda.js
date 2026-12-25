// Desenho das ondas: a da faixa (barras em SVG) e a do editor de corte (canvas, com régua de tempo).
const NS = "http://www.w3.org/2000/svg", SILENCIO = 0.002;

// roxo o que já está no loop, vermelho a gravação em andamento. Devolve false quando não há nada para mostrar
export function desenharOnda(quadro, picos, gravando) {
  quadro.querySelectorAll(":scope > svg").forEach(e => e.remove());
  const series = [[picos, "var(--onda)"], [gravando, "var(--erro)"]].filter(([p]) => p && p.some(x => x > SILENCIO));
  if (!series.length) return false;
  const topo = Math.max(0.05, ...series.flatMap(([p]) => p)), n = series[0][0].length, svg = document.createElementNS(NS, "svg");
  svg.setAttribute("viewBox", `0 0 ${n * 4} 62`); svg.setAttribute("preserveAspectRatio", "none");
  series.forEach(([p, cor]) => p.forEach((v, i) => {
    if (v <= SILENCIO) return;
    const h = Math.max(1, Math.min(1, v / topo) * 28), r = document.createElementNS(NS, "rect");
    Object.entries({ x: i * 4, width: 2.6, y: 31 - h, height: h * 2, rx: 1, fill: cor }).forEach(([k, x]) => r.setAttribute(k, x));
    svg.appendChild(r);
  }));
  quadro.insertBefore(svg, quadro.firstChild);
  return true;
}

// onda grande do corte. vista = o pedaço que aparece (0 a 1); detalhe = a onda de perto, quando já chegou; total = os segundos da régua (0: sem régua)
export function desenharOndaDeCorte(cv, onda, detalhe, vista, total) {
  const dpr = window.devicePixelRatio || 1, W = Math.max(1, Math.round(cv.clientWidth * dpr)), H = Math.max(1, Math.round(cv.clientHeight * dpr));
  if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
  const g = cv.getContext("2d"), span = vista.b - vista.a, inteira = onda.inteiro || onda.picos || [], topo = Math.max(0.05, ...inteira);
  g.clearRect(0, 0, W, H);
  const cobre = detalhe && detalhe.de <= vista.a + span * 0.02 && detalhe.ate >= vista.b - span * 0.02;
  const fonte = cobre ? detalhe : { de: 0, ate: 1, picos: inteira };
  if (total > 0) {                                           // régua
    const passos = [0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10, 15, 30, 60], passo = passos.find(p => span * total / p <= 9) || 60, casas = passo < 0.1 ? 2 : passo < 1 ? 1 : 0;
    g.font = `${10 * dpr}px Arial, sans-serif`; g.lineWidth = 1;
    for (let s = Math.ceil(vista.a * total / passo) * passo; s <= vista.b * total + 1e-9; s += passo) {
      const x = Math.round((s / total - vista.a) / span * W) + 0.5;
      g.strokeStyle = "rgba(255,255,255,.07)"; g.beginPath(); g.moveTo(x, 0); g.lineTo(x, H); g.stroke();
      g.fillStyle = "rgba(255,255,255,.4)"; g.fillText(s.toFixed(casas).replace(".", ",") + " s", x + 4 * dpr, H - 6 * dpr);
    }
  }
  const n = fonte.picos.length, fspan = fonte.ate - fonte.de, meio = H / 2, alt = H / 2 - (total > 0 ? 20 : 4) * dpr, passoX = Math.max(2, Math.round(3 * dpr)), larg = Math.max(1, passoX - Math.max(1, Math.round(dpr)));
  g.fillStyle = getComputedStyle(cv).getPropertyValue("--onda");
  for (let x = 0; x < W; x += passoX) {                      // uma barra a cada 3 px
    const f0 = vista.a + x / W * span, f1 = vista.a + (x + passoX) / W * span, i0 = Math.max(0, Math.floor((f0 - fonte.de) / fspan * n)), i1 = Math.min(n, Math.max(i0 + 1, Math.ceil((f1 - fonte.de) / fspan * n)));
    let m = 0;
    for (let i = i0; i < i1; i++) m = Math.max(m, fonte.picos[i] || 0);
    if (m <= SILENCIO) continue;
    const h = Math.max(1, Math.min(1, m / topo) * alt);
    g.fillRect(x, meio - h, larg, h * 2);
  }
}
