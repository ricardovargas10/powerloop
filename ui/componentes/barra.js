// Barra superior: menu, aparelhos, instrumento, atraso, afinador e volume geral.
import { componente, tecla } from "./componente.js";
import { lista } from "./lista.js";
import { ler, mudar, observar } from "../estado/estado.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { aparelhos as ap, situacao, nosAparelhos, naSituacao, nosNiveis, nomeCurto, partesDoNome, escolherGuitarra, escolherMicrofone, escolherSaida, escolherChamada, escolherModo, escolherBuffer } from "../estado/aparelhos.js";
import { abrir } from "../estado/janelas.js";
import { cmd, ouvir } from "../estado/ponte.js";
import { sinal } from "../estado/sinal.js";
import { T } from "../aparencia/textos.js";

const A = T.aparelhos, naTela = sinal();
const tela = { cheia: false, versao: "" };
ouvir("janela", d => { tela.cheia = d.telaCheia; tela.versao = d.versao; naTela.avisa(); });
const nomes = (lista, escolhido) => lista.map(n => ({ valor: n, titulo: nomeCurto(n), escolhida: n === escolhido }));
const instrumento = { ouvir: f => observar("instrumento", f) };

const campo = (rotulo, conteudo, e) => `<div class="tb-item"><div class="tb-label"${e ? ` data-e="${e}"` : ""}>${rotulo}</div>${conteudo}</div>`;
const listaVazia = (e, rotulo, classes, botao, dica) => `<div class="dd ${classes}" data-e="${e}"><button class="${botao} dd-btn"${e === "ddAtraso" ? ' data-e="atraso"' : ""} aria-haspopup="listbox" aria-expanded="false" aria-label="${rotulo}"${dica ? ` title="${dica}"` : ""}><span class="dd-value"></span><span class="chev">▾</span></button><div class="dd-panel" role="listbox" hidden></div></div>`;
const medidor = e => `<div class="meter"><i class="mtr" data-e="${e}"></i></div>`;
const M = T.menu;
const html = () => `
<header class="topbar">
  <div class="menu-wrap">
    <button class="menu-btn" data-e="menuBtn" aria-haspopup="menu" aria-expanded="false">☰ ${M.titulo}</button>
    <div class="menu-panel" data-e="menuPanel" role="menu" hidden>
      ${Object.entries(M.abas).map(([aba, nome]) => `<button role="menuitem" data-tab="${aba}">${aba === "sons" ? M.sons : nome}</button>`).join("")}
      <button role="menuitem" data-e="menuFull"><span data-e="menuFullTxt">${T.janela.telaCheia}</span> ${tecla("telaCheia")}</button>
      <div class="menu-ver" data-e="menuVer"></div>
    </div>
  </div>
  <div class="logo"><img src="icone-256.png" alt="">Power<span>Loop</span></div>
  ${campo(A.guitarra, listaVazia("ddGuitarra", A.guitarra, "dd-simples", "select") + medidor("mtrGuitarra"))}
  ${campo(A.microfone, listaVazia("ddVoz", A.microfone, "dd-simples", "select") + medidor("mtrVoz"))}
  ${campo(A.instrumento, listaVazia("ddInst", A.instrumento, "dd-simples", "select", A.dicaInstrumento))}
  ${campo(A.atraso, listaVazia("ddAtraso", A.atraso, "", "badge", A.dicaAtraso))}
  <div class="spacer"></div>
  ${campo(A.saida, listaVazia("ddSaida", A.saida, "dd-right dd-simples", "select"), "lblSaida")}
  ${campo(A.chamada, listaVazia("ddChamada", A.chamada, "dd-right dd-simples", "select", A.dicaChamada))}
  ${campo(T.afinador.titulo, `<button class="af-abrir" data-e="btnAfinador" title="${T.afinador.dica}">${T.afinador.abrir}</button>`)}
  ${campo(A.volume, `<input class="slider" data-e="volGeral" type="range" aria-label="${A.volume}">`)}
</header>`;

export function barra() {
  const c = componente(html()), por = (nome, cfg) => c.aoRemover(lista(c.$(nome), cfg).remover);

  const entrada = (escolha, detectada, nenhuma, semNada, escolher) => ({
    rotulo: () => ap[escolha] === "" ? nenhuma : ap[escolha] !== "auto" ? nomeCurto(ap[escolha]) : ap[detectada] ? nomeCurto(ap[detectada]) : semNada,
    opcoes: () => [{ valor: "auto", titulo: A.automatico, escolhida: ap[escolha] === "auto" }, ...nomes(ap.entradas, ap[escolha]), { valor: "", titulo: nenhuma, escolhida: ap[escolha] === "" }],
    escolher: o => escolher(o.valor), sinais: [nosAparelhos]
  });
  por("ddGuitarra", entrada("guitarraEscolha", "guitarraDetectada", A.nenhuma, A.conecte, escolherGuitarra));
  por("ddVoz", entrada("vozEscolha", "vozDetectada", A.nenhum, A.semMicrofone, escolherMicrofone));
  por("ddInst", { rotulo: () => INSTRUMENTOS[ler("instrumento")], sinais: [instrumento], escolher: o => mudar("instrumento", o.valor),
    opcoes: () => INSTRUMENTOS.slice(0, 3).map((titulo, valor) => ({ valor, titulo, escolhida: valor === ler("instrumento") })) });
  const windows = () => (ap.saidaEscolha || "windows") === "windows";
  por("ddSaida", { sinais: [nosAparelhos], escolher: o => escolherSaida(o.valor),
    rotulo: () => { c.$("lblSaida").textContent = windows() ? A.saidaWindows : A.saida; return windows() ? partesDoNome(ap.saidaWindows || ap.saida || "")[0] : nomeCurto(ap.saidaEscolha); },
    opcoes: () => [{ valor: "windows", titulo: A.igualAoWindows, escolhida: windows() }, ...nomes(ap.saidas, ap.saidaEscolha)] });
  por("ddChamada", { sinais: [nosAparelhos], escolher: o => escolherChamada(o.valor), rotulo: () => ap.chamadaEscolha ? nomeCurto(ap.chamadaEscolha) : A.desligada,
    opcoes: () => [{ valor: "", titulo: A.desligada, escolhida: !ap.chamadaEscolha }, ...nomes(ap.saidas, ap.chamadaEscolha)] });
  por("ddAtraso", { sinais: [nosAparelhos], rodape: () => A.dicaBuffer, escolher: o => o.sincronia ? abrir("sincronia") : o.modo ? escolherModo(o.valor) : escolherBuffer(o.valor),
    opcoes: () => {
      const fixo = ap.buffers.length <= 1;
      return [{ grupo: A.grupoModo }, ...Object.entries(A.modos).filter(([m]) => ap.tipos.includes(m)).map(([m, [titulo, sub]]) => ({ modo: true, valor: m, titulo, sub, escolhida: m === ap.tipo, etiqueta: m === "Windows Audio (Low Latency Mode)" ? A.padrao : "" })),
        { grupo: A.grupoBuffer }, ...ap.buffers.map((b, i) => ({ valor: b, titulo: (b / ap.taxa * 1000).toFixed(1).replace(".", ",") + " ms", sub: A.amostras(b, fixo), escolhida: b === ap.buffer, etiqueta: i === 0 && !fixo ? A.menorAtraso : "", classeDaEtiqueta: "ok" })),
        { grupo: A.grupoSincronia }, { sincronia: true, titulo: T.sincronia.opcao, sub: T.sincronia.subDaOpcao }];
    } });

  // atraso: o tempo entre tocar e ouvir, ou o que falta para ter som
  const atraso = c.$("atraso");
  function mostrarAtraso() {
    const s = situacao, desligada = ap.guitarraEscolha === "", ms = Math.round(s.atrasoMs);
    const [texto, cor] = s.atrasoMs === null ? ["— ms", ""] : !s.ligado ? [A.semSom, "alto"] : !s.entrada ? [desligada ? A.guitarraDesligada : A.plugue, desligada ? "medio" : "alto"] : [ms + " ms", ms <= 15 ? "" : ms <= 25 ? "medio" : "alto"];
    atraso.querySelector(".dd-value").textContent = texto;
    atraso.className = "badge dd-btn" + (cor ? " " + cor : "");
  }
  c.quando(naSituacao, mostrarAtraso);
  mostrarAtraso();

  // níveis de entrada: −60 a 0 dB, com queda suave
  const medidores = [["guitarra", c.$("mtrGuitarra"), 0], ["voz", c.$("mtrVoz"), 0]];
  c.quando(nosNiveis, d => medidores.forEach(m => {
    const db = d[m[0]] > 0 ? 20 * Math.log10(d[m[0]]) : -100;
    m[2] = Math.max(Math.max(0, Math.min(100, (db + 60) / 60 * 100)), m[2] - 4);
    m[1].style.width = m[2] + "%";
  }));

  const volume = c.$("volGeral");
  c.observar("geral.volume", () => { if (+volume.value !== ler("geral.volume")) volume.value = ler("geral.volume"); });
  c.ouvir(volume, "input", () => mudar("geral.volume", +volume.value));
  c.ouvir(c.$("btnAfinador"), "click", () => abrir("afinador"));

  // menu
  const botao = c.$("menuBtn"), painel = c.$("menuPanel"), itens = [...painel.querySelectorAll("button")];
  const fechar = () => { painel.hidden = true; botao.setAttribute("aria-expanded", "false"); };
  c.ouvir(botao, "click", () => { painel.hidden = !painel.hidden; botao.setAttribute("aria-expanded", String(!painel.hidden)); if (!painel.hidden) itens[0].focus(); });
  itens.filter(b => b.dataset.tab).forEach(b => c.ouvir(b, "click", () => { fechar(); abrir("menu", b.dataset.tab); }));
  c.ouvir(c.$("menuFull"), "click", () => { fechar(); cmd("telaCheia"); });
  c.ouvir(painel, "keydown", e => {
    const i = itens.indexOf(document.activeElement), n = itens.length;
    if (e.key === "ArrowDown" || e.key === "ArrowUp") { e.preventDefault(); itens[(i + (e.key === "ArrowDown" ? 1 : n - 1)) % n].focus(); }
    else if (e.key === "Escape") { fechar(); botao.focus(); }
  });
  c.ouvir(document, "mousedown", e => { if (!e.target.closest(".menu-wrap")) fechar(); });
  c.quando(naTela, () => { c.$("menuFullTxt").textContent = tela.cheia ? T.janela.sairDaTelaCheia : T.janela.telaCheia; c.$("menuVer").textContent = T.janela.versao(tela.versao); });
  return c;
}
