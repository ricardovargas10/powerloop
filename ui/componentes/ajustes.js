// Ajustes: áudio, transmissão, desempenho, atalhos, interface e a versão do programa.
import { componente, tecla } from "./componente.js";
import { lista, campoLista } from "./lista.js";
import { marcarAbas } from "./linha.js";
import { medidor } from "./medidor.js";
import { listaDeInstrumentos } from "./barra.js";
import { ligarMaster } from "./transporte.js";
import { mapaDeAtalhos } from "./mapa-de-atalhos.js";
import { aparelhos as ap, nosAparelhos, naSituacao, situacao, latencia, nomeCurto, partesDoNome, escolherGuitarra, escolherMicrofone, escolherSaida, escolherTransmissao, ligarTransmissao, caboVirtual, escolherModo, escolherBuffer } from "../estado/aparelhos.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { abrir } from "../estado/janelas.js";
import { chave, ligarChaves, ligarReguas } from "./controles.js";
import { ler, mudar, observar } from "../estado/estado.js";
import { PAGINAS_INICIAIS, TAMANHOS_DA_INTERFACE } from "../estado/parametros.js";
import { sincronia, naSincronia, pedirSincronia } from "../estado/sincronia.js";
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
      ${ajuste(A.testar, `<button class="bt" data-e="testarSaida">${A.reproduzirTeste}</button>`, { detalhe: A.subTestar, curto: true })}
      ${ajuste(A.volumeAoIniciar, chave("geral.volumeAoIniciar", A.volumeAoIniciar), { curto: true })}
    </section>
    <section class="caixa" data-secao="transmissao">
      ${ajuste(A.transmissao, `<button class="chave" role="switch" data-e="transmissaoLigada" aria-label="${A.transmissao}"></button>`, { detalhe: A.subTransmissao, curto: true })}
      ${ajuste(A.dispositivo, campo("ddChamada", A.dispositivo), { e: "subChamada" })}
      ${["instrumento", "voz", "loops"].map(id => ajuste(A.envia[id], chave("transmissao." + id, A.envia[id]), { detalhe: id === "loops" ? A.semMetronomo : "", curto: true })).join("")}
      ${ajuste(A.nivelDeEnvio, `<div class="linha"><input type="range" min="0" max="100" step="0.1" data-regua="transmissao.nivel" aria-label="${A.nivelDeEnvio}"><span class="num s"></span></div>`, { e: "subEnvio" })}
    </section>
    <section class="caixa" data-secao="desempenho">
      <div class="total linha entre quebra"><div><b class="num" data-e="latenciaTotal"></b><p class="s">${A.latenciaTotal}</p></div>
        <div class="linha medidas"><div><p class="t2 num" data-e="cpu"></p><p class="xs">${A.cpu}</p></div><div><p class="t2 num" data-e="falhas"></p><p class="xs">${A.falhas}</p></div></div></div>
      ${ajuste(A.driver, campo("ddDriver", A.driver), { e: "subDriver" })}
      ${ajuste(A.buffer, campo("ddBuffer", A.buffer), { detalhe: A.subBuffer })}
      ${ajuste(A.compensacao, `<button class="bt" data-e="abrirSincronia">${A.calibrar}</button>`, { e: "subSincronia", curto: true })}
    </section>
    <section class="caixa" data-secao="atalhos"></section>
    <section class="caixa" data-secao="interface">
      ${ajuste(A.paginaInicial, campo("ddInicio", A.paginaInicial))}
      ${ajuste(A.tamanho, campo("ddTamanho", A.tamanho))}
      ${ajuste(A.semAnimacao, chave("interface.semAnimacao", A.semAnimacao), { curto: true })}
      ${ajuste(`${A.telaCheia} ${tecla("telaCheia")}`, `<button class="chave" role="switch" data-e="telaCheia" aria-label="${A.telaCheia}"></button>`, { curto: true })}</section>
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
  const transmite = () => ap.chamadaEscolha || ler("transmissao.aparelho"), ligada = c.$("transmissaoLigada");
  por("ddChamada", { sinais: [nosAparelhos], escolher: o => escolherTransmissao(o.valor), rotulo: () => transmite() ? nomeCurto(transmite()) : A.selecionar, opcoes: () => nomes(ap.saidas, transmite()) });
  c.ouvir(ligada, "click", () => ligarTransmissao(!ap.chamadaEscolha));
  ligarChaves(c); ligarReguas(c);
  const testar = c.$("testarSaida");
  c.ouvir(testar, "click", () => {
    cmd("saida.teste"); testar.disabled = true; testar.textContent = A.reproduzindo;
    setTimeout(() => { testar.disabled = false; testar.textContent = A.reproduzirTeste; }, 1500);
  });
  ligarMaster(c, c.$("masterAjuste"));
  const niveis = { subGuitarra: medidor("guitarra"), subVoz: medidor("voz"), subSaida: medidor("saida"), subEnvio: medidor("transmissao") };
  Object.entries(niveis).forEach(([e, m]) => c.$(e).after(c.usar(m)));
  const detectado = (escolha, qual, nada) => ap[escolha] !== "auto" ? "" : ap[qual] ? nomeCurto(ap[qual]) : nada;
  function aparelhosMudaram() {
    sub("subGuitarra", detectado("guitarraEscolha", "guitarraDetectada", A.semInstrumento)); sub("subVoz", detectado("vozEscolha", "vozDetectada", A.semMicrofone));
    ligada.classList.toggle("on", !!ap.chamadaEscolha); ligada.setAttribute("aria-checked", String(!!ap.chamadaEscolha)); sub("subChamada", caboVirtual() ? A.notaTransmissao : A.semCabo);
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
  const cor = (e, qual) => { c.$(e).classList.toggle("medio", qual === "medio"); c.$(e).classList.toggle("alto", qual === "alto"); };
  function mostrarUso() {
    const uso = Math.min(100, Math.round((situacao.cpu || 0) * 100)), falhas = situacao.falhas || 0;
    sub("cpu", uso + "%"); cor("cpu", uso > 85 ? "alto" : uso > 60 ? "medio" : "");
    sub("falhas", String(falhas)); cor("falhas", falhas ? "medio" : "");
  }
  const sinalizado = v => (v > 0 ? "+" : v < 0 ? "−" : "") + Math.abs(v) + " ms";
  const mostrarSincronia = () => { const [g, m] = [sincronia.guitarra, sincronia.microfone].map(x => Math.round(x.ajuste)); sub("subSincronia", g || m ? A.compensado(sinalizado(g), sinalizado(m)) : A.subCompensacao); };
  c.quando(naSituacao, mostrarLatencia); c.quando(nosAparelhos, mostrarLatencia); c.quando(naSituacao, mostrarUso); c.quando(naSincronia, mostrarSincronia);
  c.ouvir(c.$("abrirSincronia"), "click", () => abrir("sincronia"));

  // ---------- interface e versão ----------
  const doValor = (e, id, valores, titulo) => por(e, { sinais: [{ ouvir: f => observar(id, f) }], rotulo: () => titulo(ler(id)), escolher: o => mudar(id, o.valor), opcoes: () => valores.map(v => ({ valor: v, titulo: titulo(v), escolhida: v === ler(id) })) });
  doValor("ddInicio", "interface.inicio", PAGINAS_INICIAIS, id => T.paginas[id]);
  doValor("ddTamanho", "interface.tamanho", TAMANHOS_DA_INTERFACE, n => n + "%");
  const cheia = c.$("telaCheia");
  c.ouvir(cheia, "click", () => cmd("telaCheia"));
  const janelaMudou = () => { cheia.classList.toggle("on", programa.cheia); cheia.setAttribute("aria-checked", String(programa.cheia)); c.$("versao").textContent = A.versao(programa.versao); };
  c.quando(naJanela, janelaMudou);

  function mostrar() {
    const aba = nav.secoes.ajustes;
    marcarAbas(c, aba);
    secoes.forEach(s => { s.hidden = s.dataset.secao !== aba; });
    if (nav.pagina === "ajustes" && aba === "desempenho") pedirSincronia();
  }
  abas.forEach(b => c.ouvir(b, "click", () => ir("ajustes", b.dataset.aba)));
  c.quando(naNavegacao, mostrar);
  aparelhosMudaram(); mostrarLatencia(); mostrarUso(); mostrarSincronia(); janelaMudou(); mostrar();
  return c;
}
