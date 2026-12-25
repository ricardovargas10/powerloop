// Editor de corte, dentro da faixa: início, fim, trechos aparados e zoom. O corte é do loop (estado); o zoom é só desta tela.
// O corte vale para o loop inteiro: enquanto um editor está aberto, as outras faixas gravadas mostram a mesma marcação e o mesmo zoom, sem as alças.
import { loop, naFaixa, noMarcador, enviarCorte, corteAutomatico, pedirDetalhe, irParaNaGravacao, marcadorNaGravacao } from "../estado/loop.js";
import { MAX_APAROS, moverAlca, valorDaAlca, novoAparo, aparado, duracao } from "../estado/corte.js";
import { avisar } from "../estado/janelas.js";
import { sinal } from "../estado/sinal.js";
import { desenharOndaDeCorte } from "./onda.js";
import { arrastavel } from "./arrastar.js";
import { icone } from "./icones.js";
import { T } from "../aparencia/textos.js";

const abertos = [], nosEditores = sinal();                  // { f, vista() } de cada editor aberto; vale o último
export const naOnda = (w, e) => { const r = w.getBoundingClientRect(); return Math.max(0, Math.min(1, (e.clientX - r.left) / r.width)); };

export function editorDeCorte(c, f) {
  const t = c.el, q = s => t.querySelector(s), w = q(".wave"), trechos = q(".w-aparos"), agulha = q(".playhead");
  let vista = { a: 0, b: 1 }, alvo = null, ultimoFim = null, espera = null, espelho = null, pedido = "";
  const eu = { f, vista: () => vista };
  const aberto = () => t.classList.contains("cortando");
  const mudou = () => { naFaixa.avisa(f, "corte"); nosEditores.avisa(); };
  const daqui = () => aberto() ? eu : espelho;               // de quem são o corte e o zoom que esta faixa mostra
  const vistaDaqui = () => daqui() ? daqui().vista() : { a: 0, b: 1 };

  // ---------- o pedaço que aparece ----------
  function limita(a, b) {
    const span = Math.max(Math.min(1, 0.04 / (f.corte.total || 1)), Math.min(1, b - a));
    a = Math.max(0, Math.min(1 - span, a));
    return { a, b: a + span };
  }
  function ver(a, b) { vista = limita(a, b); posicionar(); marcar(); desenhar(); pedir(); nosEditores.avisa(); }
  function verTudoDoCorte() {
    const { ini, fim, total } = f.corte, m = Math.max((fim - ini) * 0.12, 0.25 / (total || 1));
    vista = limita(ini - m, fim + m);
  }
  function pedir() { clearTimeout(espera); espera = setTimeout(() => { const { a, b } = vistaDaqui(); pedirDetalhe(f, a, b); }, 40); }
  // a faixa que só mostra o corte de outra
  function espelhar() {
    const dono = abertos[abertos.length - 1], agora = !aberto() && dono && dono.f !== f && f.onda && f.onda.inteiro ? dono : null;
    if (!agora && !espelho) return;
    espelho = agora; t.classList.toggle("espelho", !!espelho);
    if (!espelho) agulha.style.left = agulha.style.display = "";
    posicionar(); marcar(); desenhar();
    const v = espelho ? JSON.stringify(vistaDaqui()) : "";
    if (v !== pedido) { pedido = v; if (v) pedir(); }
  }
  // aproxima no marcador de tempo: na tela, ele fica parado onde está; fora dela, a tela vai até ele. Sem marcador, no ponto x
  function zoom(fator, x) {
    const span = (vista.b - vista.a) * fator, m = marcadorNaGravacao(f);
    if (m != null) {
      const xm = (m - vista.a) / (vista.b - vista.a);
      if (xm < 0 || xm > 1) return ver(m - span / 2, m + span / 2);
      x = xm;
    }
    const centro = vista.a + x * (vista.b - vista.a);
    ver(centro - x * span, centro - x * span + span);
  }

  // ---------- desenho ----------
  const seg = x => (x * f.corte.total).toFixed(2).replace(".", ",") + " s";
  function posicionar() {
    const k = (daqui() || eu).f.corte, v = vistaDaqui(), span = v.b - v.a, px = x => (x - v.a) / span, lim = x => Math.max(0, Math.min(1, x));
    q(".w-fora-l").style.width = lim(px(k.ini)) * 100 + "%";
    q(".w-fora-r").style.width = lim(1 - px(k.fim)) * 100 + "%";
    if (trechos.childElementCount !== k.aparos.length * 3) {           // refaz só quando muda a quantidade
      trechos.innerHTML = k.aparos.map((_, i) =>
        `<div class="w-aparo"><button class="w-aparo-x" type="button" title="${T.corte.restaurar}" aria-label="${T.corte.restaurar}">${icone("fechar")}</button></div>` +
        `<div class="w-alca w-tr" data-q="a${i}" role="slider" tabindex="0" aria-label="${T.corte.inicioDoTrecho(i + 1)}" aria-valuemin="0" aria-valuemax="100"></div>` +
        `<div class="w-alca w-tr" data-q="b${i}" role="slider" tabindex="0" aria-label="${T.corte.fimDoTrecho(i + 1)}" aria-valuemin="0" aria-valuemax="100"></div>`).join("");
      trechos.querySelectorAll(".w-alca").forEach(ligarAlca);
      trechos.querySelectorAll(".w-aparo-x").forEach((x, i) => x.addEventListener("click", () => restaurar(i)));
    }
    trechos.querySelectorAll(".w-aparo").forEach((el, i) => {
      const x0 = lim(px(k.aparos[i].a)), x1 = lim(px(k.aparos[i].b));
      el.style.left = x0 * 100 + "%"; el.style.width = Math.max(0, x1 - x0) * 100 + "%";
    });
    q(".b-aparar").disabled = k.aparos.length >= MAX_APAROS;
    w.querySelectorAll(".w-alca").forEach(h => {
      const v0 = valorDaAlca(k, h.dataset.q), x = px(v0);
      h.style.left = x * 100 + "%"; h.hidden = x < -0.001 || x > 1.001;      // fora da vista, sai da página: só invisível, ela alargava a tela
      h.setAttribute("aria-valuenow", Math.round(v0 * 100)); h.setAttribute("aria-valuetext", seg(v0));
    });
    if (k.total) q(".w-info").textContent = T.corte.leitura(seg(k.ini), seg(k.fim), k.aparos.length ? seg(aparado(k)) : "", seg(duracao(k)));
  }
  function desenhar() { if (daqui() && f.onda) desenharOndaDeCorte(q(".w-cv"), f.onda, f.detalhe, vistaDaqui(), aberto() ? f.corte.total || 0 : 0); }
  // com zoom, o marcador desta faixa é o da própria onda
  function marcar() {
    if (!daqui()) return;
    const v = vistaDaqui(), m = marcadorNaGravacao(daqui().f), x = m == null ? -1 : (m - v.a) / (v.b - v.a);
    agulha.style.display = x >= 0 && x <= 1 ? "" : "none"; agulha.style.left = x * 100 + "%";
  }

  // ---------- abrir e fechar ----------
  function abrir() {
    alvo = ultimoFim = null;
    espelho = null; t.classList.remove("espelho");
    t.classList.add("cortando"); q(".b-cut").classList.add("on"); abertos.push(eu);
    verTudoDoCorte(); posicionar(); marcar(); desenhar(); pedir(); nosEditores.avisa();
    q(".w-ini").focus();
  }
  function fechar() {
    if (!aberto()) return;
    t.classList.remove("cortando"); q(".b-cut").classList.remove("on"); agulha.style.left = agulha.style.display = ""; abertos.splice(abertos.indexOf(eu), 1);
    posicionar(); nosEditores.avisa();
  }

  // ---------- alças ----------
  function restaurar(i) { f.corte.aparos.splice(i, 1); ultimoFim = null; mudou(); enviarCorte(f, true); }
  function mover(qual, x) {
    moverAlca(f.corte, qual, x);
    if (qual !== "ini" && qual !== "fim") { alvo = null; ultimoFim = (f.corte.aparos[+qual.slice(1)] || {}).b ?? null; }
    mudou();
  }
  function ligarAlca(h) {
    const qual = h.dataset.q;
    arrastavel(h, e => {
      e.preventDefault(); h.focus(); f.ajustando = true;
      const r = w.getBoundingClientRect();
      return { mover: ev => { mover(qual, vista.a + (ev.clientX - r.left) / r.width * (vista.b - vista.a)); enviarCorte(f, false); }, soltar: () => { f.ajustando = false; enviarCorte(f, true); } };
    });
    h.addEventListener("keydown", e => {
      if ((e.key === "Delete" || e.key === "Backspace") && qual !== "ini" && qual !== "fim") { e.preventDefault(); e.stopPropagation(); return restaurar(+qual.slice(1)); }
      if (e.key !== "ArrowLeft" && e.key !== "ArrowRight") return;
      e.preventDefault(); e.stopPropagation();
      const passo = (vista.b - vista.a) * (e.shiftKey ? 0.05 : 0.004);
      mover(qual, valorDaAlca(f.corte, qual) + (e.key === "ArrowLeft" ? -passo : passo)); enviarCorte(f, true);
    });
  }
  w.querySelectorAll(".w-alca").forEach(ligarAlca);

  // ---------- botões, roda do mouse e arrastar ----------
  const clique = (s, faz) => c.ouvir(q(s), "click", faz);
  clique(".b-cut", () => aberto() ? fechar() : abrir()); clique(".b-ok", fechar); clique(".b-auto", corteAutomatico);
  clique(".b-zin", () => zoom(0.5, 0.5)); clique(".b-zout", () => zoom(2, 0.5)); clique(".b-ztudo", () => ver(0, 1));
  clique(".b-aparar", () => {
    if (f.corte.aparos.length >= MAX_APAROS) return;
    const novo = novoAparo(f.corte, vista, alvo, ultimoFim);
    if (!novo) return avisar(T.corte.semEspaco);
    alvo = null; ultimoFim = novo.fim;
    mudou(); enviarCorte(f, true);
    const h = q(`.w-alca[data-q="a${f.corte.aparos.findIndex(r => r.a <= novo.meio && r.b >= novo.meio)}"]`);
    if (h) h.focus();
  });
  // roda: aproxima; Shift + roda: anda para os lados
  c.ouvir(w, "wheel", e => {
    if (!aberto()) return;
    e.preventDefault();
    if (e.shiftKey || Math.abs(e.deltaX) > Math.abs(e.deltaY)) {
      const d = ((e.deltaX || e.deltaY) > 0 ? 0.12 : -0.12) * (vista.b - vista.a);
      ver(vista.a + d, vista.b + d);
    } else zoom(e.deltaY < 0 ? 0.75 : 1.33, naOnda(w, e));
  }, { passive: false });
  // arrastar o fundo anda pela gravação; clicar sem arrastar leva o marcador até ali
  c.aoRemover(arrastavel(w, e => {
    if (!aberto() || e.target.closest(".w-alca, .w-aparo-x, .playhead")) return;
    e.preventDefault(); w.classList.add("andando");
    const r = w.getBoundingClientRect(), x0 = e.clientX, v0 = { ...vista };
    return {
      mover(ev) { const d = (x0 - ev.clientX) / r.width * (v0.b - v0.a); ver(v0.a + d, v0.b + d); },
      soltar(ev, concluido) { w.classList.remove("andando"); if (concluido && Math.abs(ev.clientX - x0) < 4 && loop.existe && !loop.gravando) levarMarcador(naOnda(w, ev), true); }
    };
  }));
  function levarMarcador(x, enviar) {
    const v = vistaDaqui(), g = v.a + x * (v.b - v.a);
    if (enviar) alvo = g;                                    // o próximo Aparar nasce aqui
    irParaNaGravacao((daqui() || eu).f, g, enviar);
  }

  c.quando(noMarcador, marcar); c.quando(nosEditores, espelhar); c.aoRemover(fechar);
  const tamanho = new ResizeObserver(desenhar);              // também quando a página volta para a tela
  tamanho.observe(w);
  c.aoRemover(() => tamanho.disconnect());
  c.aoRemover(() => clearTimeout(espera));
  return { aberto, fechar, posicionar, levarMarcador, mostraOCorte: () => !!daqui(), desenhar() { espelhar(); desenhar(); }, novaGravacao() { verTudoDoCorte(); pedir(); } };
}
