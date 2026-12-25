// Barra superior: preset em uso, nível de entrada, instrumento, latência e afinador.
import { componente, marcaDeAlterado } from "./componente.js";
import { lista, campoLista } from "./lista.js";
import { medidor } from "./medidor.js";
import { icone, marca } from "./icones.js";
import { ler, mudar, alternar, observar } from "../estado/estado.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { naSituacao, nosAparelhos, latencia } from "../estado/aparelhos.js";
import { predefinicoes, nasPredefinicoes, naAlteracao, usarVizinho } from "../estado/predefinicoes.js";
import { abrir } from "../estado/janelas.js";
import { ir, naNavegacao, voltar, avancar, podeVoltar, podeAvancar } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

const B = T.topo, A = T.ajustes;
const html = () => `
<header class="topo">
  <div class="caminho"><button class="bt q liso so-tablet" data-e="abrirMenu" aria-label="${B.menu}" title="${B.menu}">${icone("menu")}</button><span class="logo so-largo">${marca}<span>PowerLoop</span></span><button class="bt q liso" data-e="voltar" aria-label="${B.voltar}" title="${B.voltar}">${icone("voltar")}</button><button class="bt q liso so-tablet" data-e="avancar" aria-label="${B.avancar}" title="${B.avancar}">${icone("avancar")}</button></div>
  <div class="troca">
    <button data-e="presetAnterior" aria-label="${B.anterior}" title="${B.anterior}">${icone("anterior")}</button>
    <button class="nome" data-e="presetNome" title="${B.escolher}"><span class="corta"></span>${marcaDeAlterado}</button>
    <button data-e="presetProximo" aria-label="${B.proximo}" title="${B.proximo}">${icone("proximo")}</button>
  </div>
  <button class="bt so-largo" data-e="presetSalvar" title="${B.dicaSalvar}">${B.salvar}</button>
  <div class="vao"></div>
  <button class="sinal so-tablet" data-e="entrada" title="${B.entrada}"><span class="s so-largo">${B.entrada}</span></button>
  ${campoLista({ e: "ddInst", rotulo: A.instrumento, classes: "dd-right so-tablet", botao: "bt" })}
  <button class="bt num so-tablet" data-e="latencia" title="${A.latencia}"></button>
  <button class="bt" data-e="btnAfinador" aria-label="${B.afinador}" title="${B.afinador}">${icone("afinador")}<span class="so-tablet">${B.afinador}</span></button>
</header>`;

// o instrumento em uso: o mesmo campo da barra e dos Ajustes
export const listaDeInstrumentos = base => lista(base, { rotulo: () => INSTRUMENTOS[ler("instrumento")], sinais: [{ ouvir: f => observar("instrumento", f) }], escolher: o => mudar("instrumento", o.valor),
  opcoes: () => INSTRUMENTOS.slice(0, 3).map((titulo, valor) => ({ valor, titulo, escolhida: valor === ler("instrumento") })) });

export function barra() {
  const c = componente(html()), nome = c.$("presetNome").firstElementChild, atraso = c.$("latencia");
  c.$("entrada").append(c.usar(medidor(() => ler("instrumento") === 2 ? "voz" : "guitarra")));       // o violão entra pelo microfone
  c.aoRemover(listaDeInstrumentos(c.$("ddInst")).remover);

  const andou = () => { c.$("voltar").disabled = !podeVoltar(); c.$("avancar").disabled = !podeAvancar(); };
  c.ouvir(c.$("abrirMenu"), "click", () => alternar("interface.menu")); c.observar("interface.menu", () => c.$("abrirMenu").setAttribute("aria-expanded", String(!!ler("interface.menu")))); c.ouvir(c.$("voltar"), "click", voltar); c.ouvir(c.$("avancar"), "click", avancar);
  c.quando(naNavegacao, andou); andou();

  function preset() {
    const { lista: l, emUso } = predefinicoes;
    nome.textContent = l[emUso] ? l[emUso].nome : B.nenhum;
    c.$("presetAnterior").disabled = c.$("presetProximo").disabled = !l.length;
  }
  // Salvar preset só aparece quando há o que salvar
  const marcar = () => { c.$("alterado").hidden = !predefinicoes.alterado; c.$("presetSalvar").hidden = !!predefinicoes.lista[predefinicoes.emUso] && !predefinicoes.alterado; };
  c.quando(nasPredefinicoes, () => { preset(); marcar(); }); c.quando(naAlteracao, marcar);
  preset(); marcar();
  c.ouvir(c.$("presetAnterior"), "click", () => usarVizinho(-1));
  c.ouvir(c.$("presetProximo"), "click", () => usarVizinho(1));
  c.ouvir(c.$("presetNome"), "click", () => ir("presets"));
  c.ouvir(c.$("presetSalvar"), "click", () => abrir("salvar"));

  function mostrarAtraso() {
    const { texto, cor, nivel } = latencia();
    atraso.textContent = texto; atraso.title = nivel ? `${A.latencia} ${nivel}` : A.latencia;
    atraso.className = "bt num so-tablet" + (cor ? " " + cor : ""); atraso.hidden = cor === "certo";      // latência baixa não precisa de atenção
  }
  c.quando(naSituacao, mostrarAtraso); c.quando(nosAparelhos, mostrarAtraso);
  mostrarAtraso();
  c.ouvir(atraso, "click", () => ir("ajustes", "desempenho"));
  c.ouvir(c.$("entrada"), "click", () => ir("ajustes", "audio"));
  c.ouvir(c.$("btnAfinador"), "click", () => abrir("afinador"));
  return c;
}
