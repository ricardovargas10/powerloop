// Uma faixa da página Loops, com o editor de corte dentro dela.
import { componente } from "./componente.js";
import { lista } from "./lista.js";
import { editorDeCorte, naOnda } from "./editor-de-corte.js";
import { desenharOnda } from "./onda.js";
import { icone } from "./icones.js";
import { pressionado } from "./controles.js";
import { loop, armada, naLista, naFaixa, noTransporte, numeroDa, gravar, apagarFaixa, removerFaixa, renomearFaixa, mudarMudo, mudarVolume, mudarInstrumento, irPara } from "../estado/loop.js";
import { nosAtalhos, teclaDe } from "../estado/atalhos.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

export const tempo = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, "0")}`;

const F = T.faixa, C = T.corte, X = T.transporte;
const painel = `<div class="dd-panel" role="listbox" hidden></div>`;
const HTML = id => `
<article class="track" data-id="${id}">
  <div class="t-name"><span class="t-num num"></span><div>
    <label class="t-campo"><input class="t-input" spellcheck="false" aria-label="${F.nome}">${icone("editar")}</label>
    <div class="t-state"><div class="dd t-inst"><button class="dd-btn" aria-haspopup="listbox" aria-expanded="false" title="${F.instrumento}"><span class="dd-value"></span>${icone("descer")}</button>${painel}</div><span class="t-label corta"></span></div></div></div>
  <div class="wave"><canvas class="w-cv"></canvas><div class="empty"></div>
    <div class="w-fora w-fora-l"></div><div class="w-fora w-fora-r"></div>
    <div class="w-alca w-ini" data-q="ini" role="slider" tabindex="0" aria-label="${C.inicio}" aria-valuemin="0" aria-valuemax="100"></div>
    <div class="w-alca w-fim" data-q="fim" role="slider" tabindex="0" aria-label="${C.fim}" aria-valuemin="0" aria-valuemax="100"></div>
    <div class="w-aparos"></div><i class="playhead"></i></div>
  <label class="t-vol"><span class="s">${F.volume}</span><input type="range" min="0" max="100" aria-label="${F.volume}"></label>
  <div class="t-actions"><button class="bt b-mute">${F.mudo}</button><button class="bt b-cut" title="${C.dicaCortar}">${C.cortar}</button><div class="dd t-menu dd-acoes dd-right"><button class="bt q liso dd-btn" aria-haspopup="listbox" aria-expanded="false" aria-label="${F.mais}"><span class="dd-value"></span>${icone("mais")}</button>${painel}</div><button class="grava"></button></div>
  <div class="w-tools"><button class="bt b-aparar" title="${C.dicaAparar}">${C.aparar}</button><button class="bt b-auto" title="${C.dicaAutomatico}">${C.automatico}</button><button class="bt q b-zout" title="${C.afastar}" aria-label="${C.afastar}">${icone("tirar")}</button><button class="bt q b-zin" title="${C.aproximar}" aria-label="${C.aproximar}">${icone("somar")}</button><button class="bt b-ztudo" title="${C.dicaTudo}">${C.tudo}</button><button class="bt forte b-ok">${C.pronto}</button></div>
  <p class="w-info s num"></p>
</article>`;

export function faixa(f) {
  const c = componente(HTML(f.id)), t = c.el, q = s => t.querySelector(s), onda = q(".wave"), nome = q(".t-input"), vazia = q(".empty"), volume = q(".t-vol input"), rec = q(".grava");
  const minha = faz => (x, ...resto) => { if (x === f) faz(...resto); };
  const inst = lista(q(".t-inst"), { rotulo: () => INSTRUMENTOS[f.inst] || INSTRUMENTOS[0], opcoes: () => INSTRUMENTOS.map((titulo, valor) => ({ valor, titulo, escolhida: valor === f.inst })), escolher: o => mudarInstrumento(f, o.valor) });
  c.aoRemover(inst.remover);
  c.aoRemover(lista(q(".t-menu"), { opcoes: () => [...(f.estado === "vazia" ? [] : [{ valor: apagarFaixa, titulo: F.apagar }]), { valor: removerFaixa, titulo: F.remover }], escolher: o => o.valor(f) }).remover);
  const corte = editorDeCorte(c, f);

  // ---------- comandos ----------
  c.ouvir(rec, "pointerdown", e => { if (e.button === 0) gravar(f, e); });               // no toque, e não ao soltar: é o tempo do loop
  c.ouvir(rec, "keydown", e => { if (e.key === "Enter") gravar(f, e); });
  c.ouvir(q(".b-mute"), "click", () => mudarMudo(f, !f.mudo));
  c.ouvir(volume, "input", () => mudarVolume(f, +volume.value));
  c.ouvir(nome, "input", () => renomearFaixa(f, nome.value));

  // marcador de tempo: clicar ou arrastar na onda; no corte, só o próprio marcador
  c.ouvir(onda, "pointerdown", e => {
    if (e.target.closest(".w-alca, .w-aparo-x") || (corte.aberto() && !e.target.closest(".playhead")) || !loop.existe || loop.gravando || e.button !== 0) return;
    const levar = (ev, enviar) => corte.aberto() ? corte.levarMarcador(naOnda(onda, ev), enviar) : irPara(naOnda(onda, ev), enviar);
    e.preventDefault(); onda.setPointerCapture(e.pointerId); loop.segurando = true;
    const move = ev => levar(ev, false);
    const solta = ev => {
      ["pointerup", "pointercancel"].forEach(n => onda.removeEventListener(n, solta));
      onda.removeEventListener("pointermove", move); loop.segurando = false;
      if (ev.type === "pointerup") levar(ev, true);
    };
    move(e);
    onda.addEventListener("pointermove", move);
    ["pointerup", "pointercancel"].forEach(n => onda.addEventListener(n, solta));
  });

  // ---------- o que aparece ----------
  function numero() {
    const n = numeroDa(f);
    if (!n) return;
    q(".t-num").textContent = n;
    dados(); botoes();
  }
  const comTecla = (texto, acao) => { const n = numeroDa(f), k = n <= 9 ? teclaDe(acao + n) : ""; return k ? `${texto} (${k})` : texto; };
  function botoes() {
    const on = armada(f), rotulo = on ? X.encerrar : f.estado === "vazia" ? X.gravar : F.camada;
    rec.classList.toggle("on", on); rec.setAttribute("aria-label", rotulo + ", " + f.nome); rec.title = comTecla(rotulo, "rec"); q(".b-mute").title = comTecla(F.mudo, "mudo");
    q(".b-cut").disabled = f.estado !== "tocando" && f.estado !== "parada";
  }
  function dados() {
    if (nome.value !== f.nome) nome.value = f.nome;
    t.classList.toggle("muted", f.mudo); pressionado(q(".b-mute"), f.mudo);
    if (+volume.value !== Math.round(f.vol)) volume.value = f.vol;
    inst.atualizar();
  }
  function estado() {
    t.dataset.estado = f.estado; t.classList.toggle("rec", armada(f));
    if (f.estado !== "tocando" && f.estado !== "parada") corte.fechar();
    desenhar(); rotulo(); botoes();
  }
  function rotulo() {
    q(".t-label").textContent = f.estado === "contagem" ? T.loop.contando(f.contagem) : f.estado === "gravando" ? T.loop.gravando(tempo(f.gravado)) : T.loop.estados[f.estado];
  }
  function desenhar() {
    vazia.hidden = desenharOnda(onda, f.onda && f.onda.picos, f.onda && f.onda.picosRec) || f.estado !== "vazia";
    corte.posicionar(); corte.desenhar();
  }
  c.quando(naLista, numero); c.quando(nosAtalhos, botoes); c.quando(noTransporte, rotulo);
  c.quando(naFaixa, minha((qual, outraGravacao) => {
    if (qual === "volume" || qual === "dados") dados();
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
