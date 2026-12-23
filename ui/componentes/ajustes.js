// Ajustes: áudio, transmissão, desempenho, atalhos, interface e a versão do programa.
import { componente, tecla } from "./componente.js";
import { lista, campoLista } from "./lista.js";
import { medidor } from "./medidor.js";
import { listaDeInstrumentos } from "./barra.js";
import { ligarMaster } from "./transporte.js";
import { mapaDeAtalhos } from "./mapa-de-atalhos.js";
import { aparelhos as ap, nosAparelhos, naSituacao, latencia, nomeCurto, partesDoNome, escolherGuitarra, escolherMicrofone, escolherSaida, escolherChamada, escolherModo, escolherBuffer } from "../estado/aparelhos.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { abrir } from "../estado/janelas.js";
import { cmd, ouvir } from "../estado/ponte.js";
import { sinal } from "../estado/sinal.js";
import { T } from "../aparencia/textos.js";

const A = T.ajustes, naJanela = sinal(), programa = { cheia: false, versao: "" };
ouvir("janela", d => { programa.cheia = d.telaCheia; programa.versao = d.versao; naJanela.avisa(); });

const ajuste = (nome, controle, { detalhe = "", e = "", curto } = {}) => `<div class="ajuste${curto ? " curto" : ""}"><div><p class="t3">${nome}</p><p class="xs"${e ? ` data-e="${e}"` : ""}>${detalhe}</p></div>${controle}</div>`;
const campo = (e, rotulo) => campoLista({ e, rotulo, classes: "dd-campo", botao: "campo" });
const html = () => `
<div class="secoes">
  <div class="lado" role="tablist" aria-label="${A.titulo}">${Object.entries(A.secoes).map(([id, nome]) => `<button role="tab" data-aba="${id}">${nome}</button>`).join("")}</div>
  <div class="secao-aberta">
    <section class="caixa" data-secao="audio">
      ${ajuste(A.instrumento, campo("ddInstrumento", A.instrumento))}
      ${ajuste(A.entrada, campo("ddGuitarra", A.entrada), { e: "subGuitarra" })}
      ${ajuste(A.microfone, campo("ddVoz", A.microfone), { e: "subVoz" })}
      ${ajuste(A.saida, campo("ddSaida", A.saida), { e: "subSaida" })}
      ${ajuste(A.master, `<input type="range" data-e="masterAjuste" min="0" max="100" aria-label="${A.master}">`)}
    </section>
    <section class="caixa" data-secao="transmissao">
      ${ajuste(A.transmissao, campo("ddChamada", A.transmissao), { detalhe: A.subTransmissao })}
      <p class="xs nota">${A.notaTransmissao}</p>
    </section>
    <section class="caixa" data-secao="desempenho">
      <div class="total"><b class="num" data-e="latenciaTotal"></b><p class="s">${A.latenciaTotal}</p></div>
      ${ajuste(A.driver, campo("ddDriver", A.driver), { e: "subDriver" })}
      ${ajuste(A.buffer, campo("ddBuffer", A.buffer), { detalhe: A.subBuffer })}
      ${ajuste(A.compensacao, `<button class="bt" data-e="abrirSincronia">${A.calibrar}</button>`, { detalhe: A.subCompensacao, curto: true })}
    </section>
    <section class="caixa" data-secao="atalhos"></section>
    <section class="caixa" data-secao="interface">${ajuste(`${A.telaCheia} ${tecla("telaCheia")}`, `<button class="chave" role="switch" data-e="telaCheia" aria-label="${A.telaCheia}"></button>`, { curto: true })}</section>
    <section class="caixa" data-secao="sobre">${ajuste(`<span data-e="versao"></span>`, "", { curto: true })}</section>
  </div>
</div>`;

export function ajustes() {
  const c = componente(html()), por = (e, cfg) => c.aoRemover(lista(c.$(e), cfg).remover), sub = (e, texto) => { c.$(e).textContent = texto; };
  const secoes = [...c.el.querySelectorAll("[data-secao]")], abas = [...c.el.querySelectorAll("[data-aba]")];
  c.el.querySelector('[data-secao="atalhos"]').append(c.usar(mapaDeAtalhos()));

  // ---------- áudio e transmissão ----------
  const nomes = (l, escolhido) => l.map(n => ({ valor: n, titulo: nomeCurto(n), escolhida: n === escolhido })), ms = n => (n / ap.taxa * 1000).toFixed(1).replace(".", ",") + " ms";
  const entrada = (escolha, automatica, nenhuma, escolher) => ({
    rotulo: () => ap[escolha] === "" ? nenhuma : ap[escolha] === "auto" ? automatica : nomeCurto(ap[escolha]),
    opcoes: () => [{ valor: "auto", titulo: automatica, escolhida: ap[escolha] === "auto" }, ...nomes(ap.entradas, ap[escolha]), { valor: "", titulo: nenhuma, escolhida: ap[escolha] === "" }],
    escolher: o => escolher(o.valor), sinais: [nosAparelhos]
  });
  const windows = () => (ap.saidaEscolha || "windows") === "windows";
  c.aoRemover(listaDeInstrumentos(c.$("ddInstrumento")).remover);
  por("ddGuitarra", entrada("guitarraEscolha", A.automatica, A.nenhuma, escolherGuitarra));
  por("ddVoz", entrada("vozEscolha", A.automatico, A.nenhum, escolherMicrofone));
  por("ddSaida", { sinais: [nosAparelhos], escolher: o => escolherSaida(o.valor), rotulo: () => windows() ? A.padraoDoSistema : nomeCurto(ap.saidaEscolha),
    opcoes: () => [{ valor: "windows", titulo: A.padraoDoSistema, escolhida: windows() }, ...nomes(ap.saidas, ap.saidaEscolha)] });
  por("ddChamada", { sinais: [nosAparelhos], escolher: o => escolherChamada(o.valor), rotulo: () => ap.chamadaEscolha ? nomeCurto(ap.chamadaEscolha) : A.desativada,
    opcoes: () => [{ valor: "", titulo: A.desativada, escolhida: !ap.chamadaEscolha }, ...nomes(ap.saidas, ap.chamadaEscolha)] });
  ligarMaster(c, c.$("masterAjuste"));
  const niveis = { subGuitarra: medidor("guitarra"), subVoz: medidor("voz") };
  Object.entries(niveis).forEach(([e, m]) => c.$(e).after(c.usar(m)));
  const detectado = (escolha, qual, nada) => ap[escolha] !== "auto" ? "" : ap[qual] ? nomeCurto(ap[qual]) : nada;
  function aparelhosMudaram() {
    sub("subGuitarra", detectado("guitarraEscolha", "guitarraDetectada", A.semInstrumento)); sub("subVoz", detectado("vozEscolha", "vozDetectada", A.semMicrofone));
    sub("subSaida", windows() ? partesDoNome(ap.saidaWindows || ap.saida || "")[0] : ""); sub("subDriver", (A.drivers[ap.tipo] || ["", ""])[1]);
  }
  c.quando(nosAparelhos, aparelhosMudaram);

  // ---------- desempenho ----------
  const fixo = () => ap.buffers.length <= 1;
  por("ddDriver", { sinais: [nosAparelhos], escolher: o => escolherModo(o.valor), rotulo: () => (A.drivers[ap.tipo] || [ap.tipo])[0],
    opcoes: () => Object.entries(A.drivers).filter(([m]) => ap.tipos.includes(m)).map(([m, [titulo, texto]]) => ({ valor: m, titulo, sub: texto, escolhida: m === ap.tipo, etiqueta: m === "Windows Audio (Low Latency Mode)" ? A.padrao : "" })) });
  por("ddBuffer", { sinais: [nosAparelhos], escolher: o => escolherBuffer(o.valor), rotulo: () => ap.buffer ? ms(ap.buffer) + ", " + A.amostras(ap.buffer) : "",
    opcoes: () => ap.buffers.map((b, i) => ({ valor: b, titulo: ms(b), sub: A.amostras(b, fixo()), escolhida: b === ap.buffer, etiqueta: i === 0 && !fixo() ? A.menorLatencia : "", classeDaEtiqueta: "ok" })) });
  const mostrarLatencia = () => { const { texto, cor } = latencia(), b = c.$("latenciaTotal"); b.textContent = texto; b.className = "num" + (cor ? " " + cor : ""); };
  c.quando(naSituacao, mostrarLatencia); c.quando(nosAparelhos, mostrarLatencia);
  c.ouvir(c.$("abrirSincronia"), "click", () => abrir("sincronia"));

  // ---------- interface e versão ----------
  const chave = c.$("telaCheia");
  c.ouvir(chave, "click", () => cmd("telaCheia"));
  const janelaMudou = () => { chave.classList.toggle("on", programa.cheia); chave.setAttribute("aria-checked", String(programa.cheia)); c.$("versao").textContent = A.versao(programa.versao); };
  c.quando(naJanela, janelaMudou);

  function mostrar() {
    const aba = nav.secoes.ajustes, fila = abas[0].parentNode;
    abas.forEach(b => { const on = b.dataset.aba === aba; b.classList.toggle("on", on); b.setAttribute("aria-selected", String(on)); });
    secoes.forEach(s => { s.hidden = s.dataset.secao !== aba; });
    const b = abas.find(x => x.dataset.aba === aba);          // em tela estreita as abas ficam em uma fila: a escolhida fica à vista
    fila.scrollLeft = b.offsetLeft - fila.offsetLeft - (fila.clientWidth - b.offsetWidth) / 2;
  }
  abas.forEach(b => c.ouvir(b, "click", () => ir("ajustes", b.dataset.aba)));
  c.quando(naNavegacao, mostrar);
  aparelhosMudaram(); mostrarLatencia(); janelaMudou(); mostrar();
  return c;
}
