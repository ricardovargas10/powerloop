// Página Pedais: os pedais deste computador, separados por pacote, com chave para ativar e desativar, e o Catálogo para baixar outros.
import { componente, esc } from "./componente.js";
import { peca } from "./pedal.js";
import { icone } from "./icones.js";
import { filtros, ligarBusca, marcarAbas, vazio } from "./linha.js";
import { lojaDePlugins } from "./loja-de-plugins.js";
import { PEDAIS } from "../estado/parametros.js";
import { ler } from "../estado/estado.js";
import { adicionar, selecionar, temPedal } from "../estado/cadeia.js";
import { plugins, nosPlugins, pedalInstalado, ativarPedal, ativarPacote, desinstalar } from "../estado/plugins.js";
import { BASE, pacoteDe, pacoteAtivo, pedalAtivo } from "../estado/colecao.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { T } from "../aparencia/textos.js";

const X = T.pedais, B = T.biblioteca;
const html = () => `
<div class="pilha">
  <div class="cabeca"><h1 class="t1">${T.paginas.pedais}</h1><p class="s" data-e="pedaisResumo"></p></div>
  ${filtros(X.abas, "pedaisBusca", X.buscar)}
  <div class="pilha" data-e="meusPedais"></div>
</div>`;

const chave = (a, rotulo) => `<button class="chave" role="switch" data-a="${a}" aria-label="${rotulo}"></button>`;
const linhaDoPedal = (p, avulso) => `
<div class="da-colecao" data-da-colecao="${p.id}">${peca(p)}<div class="m-name"><span class="corta">${esc(p.nome)}</span><small class="corta">${esc(p.sub)}</small></div>
  ${avulso ? `<button class="bt q liso" data-a="remover" aria-label="${T.plugins.remover} ${esc(p.nome)}" title="${T.plugins.remover}">${icone("remover")}</button>` : ""}<button class="bt" data-a="usar"></button>${chave("pedal", X.ativar(esc(p.nome)))}</div>`;

// o que está instalado: os pedais base, os pacotes e, juntos, os avulsos
function pacotes() {
  const meus = PEDAIS.filter(p => pedalInstalado(p.id)), de = id => meus.filter(p => pacoteDe(p.id) === id), avulso = p => p.pedais.length === 1 && !(p.nativos || []).length;
  const soltos = plugins.instalados.filter(avulso).flatMap(p => de(p.id));
  return [{ id: BASE, nome: X.base, pedais: de(BASE) }, ...plugins.instalados.filter(p => !avulso(p)).map(p => ({ id: p.id, nome: p.nome, pedais: de(p.id) })), ...(soltos.length ? [{ id: "avulsos", nome: T.plugins.avulsos, pedais: soltos, avulsos: true }] : [])];
}

function pacote({ id, nome, pedais, avulsos }) {
  const c = componente(`
<section class="caixa cheia pacote" data-pacote="${id}" aria-label="${esc(nome)}">
  <div class="linha entre"><div><h2 class="t2 corta">${esc(nome)}</h2><p class="xs resumo"></p></div>
    <div class="linha">${id === BASE || avulsos ? "" : `<button class="bt liso" data-a="desinstalar">${T.plugins.remover}</button>`}${avulsos ? "" : chave("pacote", X.ativar(esc(nome)))}</div></div>
  <div class="colecao">${pedais.map(p => linhaDoPedal(p, avulsos)).join("")}</div>
</section>`), q = (a, onde = c.el) => onde.querySelector(`[data-a="${a}"]`), liga = (b, on) => { b.classList.toggle("on", on); b.setAttribute("aria-checked", String(on)); };
  if (q("pacote")) c.ouvir(q("pacote"), "click", () => ativarPacote(id, !pacoteAtivo(id)));
  if (q("desinstalar")) c.ouvir(q("desinstalar"), "click", () => desinstalar(id));
  const linhas = [...c.el.querySelectorAll("[data-da-colecao]")].map(el => {
    const p = el.dataset.daColecao;
    c.ouvir(q("pedal", el), "click", () => ativarPedal(p, ler("pedais.inativos").includes(p)));
    c.ouvir(q("usar", el), "click", () => { temPedal(p) ? selecionar(p) : adicionar(p); ir("timbre"); });
    if (avulsos) c.ouvir(q("remover", el), "click", () => desinstalar(pacoteDe(p)));
    return [p, el];
  });
  c.observar(["pedais.inativos", "cadeia"], () => {
    const inteiro = avulsos || pacoteAtivo(id), ativos = pedais.filter(p => pedalAtivo(p.id)).length;
    if (q("pacote")) liga(q("pacote"), inteiro);
    c.el.querySelector(".resumo").textContent = inteiro ? X.resumo(pedais.length, ativos) : X.desativado;
    linhas.forEach(([p, el]) => {
      const on = pedalAtivo(p), usar = q("usar", el);
      el.classList.toggle("off", !on);
      liga(q("pedal", el), !ler("pedais.inativos").includes(p)); q("pedal", el).disabled = !inteiro;
      usar.textContent = temPedal(p) ? X.abrir : T.timbre.incluir; usar.disabled = !on;
    });
  });
  return c;
}

export function pedais() {
  const c = componente(html()), caixa = c.$("meusPedais"), loja = lojaDePlugins(), busca = ligarBusca(c, "pedaisBusca", () => montar());
  c.el.append(c.usar(loja));
  let secoes = [];
  function montar() {
    secoes.splice(0).forEach(x => x.remover());
    caixa.innerHTML = "";
    const l = pacotes().map(p => ({ ...p, pedais: p.pedais.filter(x => busca.acha(x.nome, x.sub, p.nome)) })).filter(p => p.pedais.length);
    secoes = l.map(pacote);
    caixa.append(...secoes.map(x => x.el));
    if (l.length) return;
    caixa.innerHTML = vazio(B.nada, B.limpar);
    caixa.querySelector("button").addEventListener("click", busca.limpar);
  }
  c.aoRemover(() => secoes.forEach(x => x.remover()));
  function resumo() { const meus = PEDAIS.filter(p => pedalInstalado(p.id)); c.$("pedaisResumo").textContent = X.resumo(meus.length, meus.filter(p => pedalAtivo(p.id)).length); }
  function mostrar() {
    const catalogo = nav.secoes.pedais === "catalogo";
    marcarAbas(c, nav.secoes.pedais);
    caixa.hidden = busca.lugar.hidden = catalogo; loja.el.hidden = !catalogo;
  }
  c.quando(nosPlugins, () => { montar(); resumo(); });
  c.observar("pedais.inativos", resumo);
  c.quando(naNavegacao, mostrar);
  c.el.querySelectorAll("[data-aba]").forEach(b => c.ouvir(b, "click", () => ir("pedais", b.dataset.aba)));
  montar(); mostrar();
  return c;
}
