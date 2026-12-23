// Uma faixa do Loop Station.
import { componente, esc, tecla } from "./componente.js";
import { botaoGiratorio } from "./botao-giratorio.js";
import { lista } from "./lista.js";
import { editorDeCorte, naOnda } from "./editor-de-corte.js";
import { desenharOnda } from "./onda.js";
import { icone } from "./icones.js";
import { loop, naLista, naFaixa, noTransporte, numeroDa, gravar, apagarFaixa, removerFaixa, renomearFaixa, mudarMudo, mudarVolume, mudarInstrumento, irPara } from "../estado/loop.js";
import { nosAtalhos } from "../estado/atalhos.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

export const tempo = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, "0")}`;

const F = T.faixa, C = T.corte;
const HTML = id => `
<div class="track" data-id="${id}">
  <div class="t-name"><div class="t-num"></div><div>
    <div><input class="t-input" spellcheck="false" aria-label="${F.nome}">${icone("editar")}</div>
    <div class="t-state"><span class="led sm"></span><span class="t-label"></span></div>
    <div class="dd t-inst"><button class="dd-btn" aria-haspopup="listbox" aria-expanded="false" title="${F.instrumento}"><span class="dd-value"></span>${icone("descer")}</button><div class="dd-panel" role="listbox" hidden></div></div></div></div>
  <div class="wave"><canvas class="w-cv"></canvas><div class="empty"></div>
    <div class="w-info"></div>
    <div class="w-fora w-fora-l"></div><div class="w-fora w-fora-r"></div>
    <div class="w-alca w-ini" data-q="ini" role="slider" tabindex="0" aria-label="${C.inicio}" aria-valuemin="0" aria-valuemax="100"></div>
    <div class="w-alca w-fim" data-q="fim" role="slider" tabindex="0" aria-label="${C.fim}" aria-valuemin="0" aria-valuemax="100"></div>
    <div class="w-aparos"></div>
    <div class="w-tools"><span class="w-zoom"><button class="w-btn b-zout" title="${C.afastar}" aria-label="${C.afastar}">${icone("tirar")}</button><button class="w-btn b-zin" title="${C.aproximar}" aria-label="${C.aproximar}">${icone("somar")}</button><button class="w-btn b-ztudo" title="${C.dicaTudo}">${C.tudo}</button></span><button class="w-btn b-cut" title="${C.dicaCortar}">${C.cortar}</button><button class="w-btn b-aparar" title="${C.dicaAparar}">${C.aparar}</button><button class="w-btn b-auto" title="${C.dicaAutomatico}">${C.automatico}</button><button class="w-btn b-ok">${C.pronto}</button></div><div class="playhead"></div></div>
  <div class="t-vol"></div>
  <button class="t-remove" title="${F.remover}" aria-label="${F.remover}">${icone("fechar")}</button>
  <div class="t-actions">
    <div class="t-btns"><button class="btn b-mute"></button><button class="btn b-clear" title="${F.dicaApagar}">${F.apagar}</button></div>
    <div class="fs-box"><button class="fs fs-rec" title="${F.dicaRec}" aria-label="${F.dicaRec}"><i></i></button><div class="fs-label lb-rec"></div></div>
  </div>
  <div class="marca"></div>
</div>`;

export function faixa(f) {
  const c = componente(HTML(f.id)), t = c.el, q = s => t.querySelector(s), onda = q(".wave"), nome = q(".t-input"), vazia = q(".empty");
  const minha = faz => (x, ...resto) => { if (x === f) faz(...resto); };

  const volumes = new Set();
  q(".t-vol").appendChild(c.usar(botaoGiratorio({ rotulo: F.volume, classes: "knob sm",
    valor: { ler: () => f.vol, mudar: v => mudarVolume(f, v), texto: v => String(Math.round(v)), observar: g => { volumes.add(g); g(); return () => volumes.delete(g); } } })));
  const inst = lista(q(".t-inst"), { rotulo: () => INSTRUMENTOS[f.inst] || INSTRUMENTOS[0], opcoes: () => INSTRUMENTOS.map((titulo, valor) => ({ valor, titulo, escolhida: valor === f.inst })), escolher: o => mudarInstrumento(f, o.valor) });
  c.aoRemover(inst.remover);
  const corte = editorDeCorte(c, f);

  // ---------- comandos ----------
  c.ouvir(q(".fs-rec"), "pointerdown", e => { if (e.button === 0) gravar(f, e); });      // no toque, e não ao soltar: é o tempo do loop
  c.ouvir(q(".fs-rec"), "keydown", e => { if (e.key === "Enter") gravar(f, e); });
  c.ouvir(q(".b-mute"), "click", () => mudarMudo(f, !f.mudo));
  c.ouvir(q(".b-clear"), "click", () => apagarFaixa(f));
  c.ouvir(q(".t-remove"), "click", () => removerFaixa(f));
  c.ouvir(nome, "input", () => renomearFaixa(f, nome.value));

  // marcador de tempo: clicar ou arrastar na onda ou na linha; no corte, só o próprio marcador
  function arrastarMarcador(e) {
    if (!loop.existe || loop.gravando || e.button !== 0) return;
    const alvo = e.currentTarget, levar = (ev, enviar) => corte.aberto() ? corte.levarMarcador(naOnda(onda, ev), enviar) : irPara(naOnda(onda, ev), enviar);
    e.preventDefault(); e.stopPropagation(); alvo.setPointerCapture(e.pointerId); loop.segurando = true;
    const move = ev => levar(ev, false);
    const solta = ev => {
      ["pointerup", "pointercancel"].forEach(n => alvo.removeEventListener(n, solta));
      alvo.removeEventListener("pointermove", move); loop.segurando = false;
      if (ev.type === "pointerup") levar(ev, true);
    };
    move(e);
    alvo.addEventListener("pointermove", move);
    ["pointerup", "pointercancel"].forEach(n => alvo.addEventListener(n, solta));
  }
  c.ouvir(onda, "pointerdown", e => {
    if (e.target.closest("button, .w-tools, .w-alca, .w-aparo-x") || (corte.aberto() && !e.target.closest(".playhead"))) return;
    arrastarMarcador(e);
  });
  c.ouvir(q(".marca"), "pointerdown", arrastarMarcador);

  // ---------- o que aparece ----------
  function numero() {
    const n = numeroDa(f);
    if (!n) return;
    q(".t-num").textContent = n;
    q(".lb-rec").innerHTML = F.rec + " " + (n <= 9 ? tecla("rec" + n) : "");
    q(".b-mute").innerHTML = F.mudo + " " + (n <= 9 ? tecla("mudo" + n) : "");
    dados();
  }
  function dados() {
    if (nome.value !== f.nome) nome.value = f.nome;
    t.classList.toggle("muted", f.mudo); q(".b-mute").classList.toggle("on", f.mudo);
    inst.atualizar();
  }
  function estado() {
    t.dataset.estado = f.estado;
    t.classList.toggle("rec", ["gravando", "aguardando", "contagem"].includes(f.estado)); t.classList.toggle("play", f.estado === "tocando");
    if (f.estado !== "tocando" && f.estado !== "parada") corte.fechar();
    desenhar(); rotulo();
  }
  function rotulo() {
    const nomes = T.loop.estados;
    q(".t-label").textContent = f.estado === "contagem" ? T.loop.contando(f.contagem) : f.estado === "gravando" ? T.loop.gravando(tempo(f.gravado))
      : f.estado === "tocando" || f.estado === "parada" ? T.loop.comTempo(nomes[f.estado], tempo(loop.dur)) : nomes[f.estado];
  }
  function desenhar() {
    const tem = desenharOnda(onda, f.onda && f.onda.picos, f.onda && f.onda.picosRec);
    vazia.style.display = !tem && f.estado === "vazia" ? "" : "none";
    corte.posicionar(); corte.desenhar();
  }
  c.quando(naLista, numero); c.quando(nosAtalhos, numero); c.quando(noTransporte, rotulo);
  c.quando(naFaixa, minha((qual, outraGravacao) => {
    if (qual === "volume") volumes.forEach(g => g());
    else if (qual === "dados") { dados(); volumes.forEach(g => g()); }
    else if (qual === "estado") estado();
    else if (qual === "corte") corte.posicionar();
    else if (qual === "onda") {
      if (corte.aberto() && !f.onda.inteiro) corte.fechar();
      if (corte.aberto() && outraGravacao) corte.novaGravacao();
      desenhar();
    }
  }));
  numero(); estado();
  return c;
}
