// Página Presets: cartões com os pedais de cada um, filtros, busca, favoritos e arquivos.
import { componente, esc } from "./componente.js";
import { peca } from "./pedal.js";
import { icone } from "./icones.js";
import { maisAcoes, ligarAcoes } from "./lista.js";
import { noLugar, vazio, campoNovo, ligarCampo, filtros, ligarBusca, marcarAbas } from "./linha.js";
import { setupsEmBreve } from "./em-breve.js";
import { predefinicoes, nasPredefinicoes, usar, salvarSom, atualizarSom, moverSom, renomearSom, excluirSom, favoritar, exportarSom, importarSons, pedaisDo, instrumentoDo } from "../estado/predefinicoes.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { nosAtalhos, teclaDe } from "../estado/atalhos.js";
import { T } from "../aparencia/textos.js";

const P = T.presets, G = T.geral;
const html = () => `
<div class="pilha">
  <div class="linha entre quebra cabeca"><h1 class="t1">${T.paginas.presets}</h1><div class="linha"><button class="bt" data-e="presetImportar">${icone("importar")}${P.importar}</button><button class="bt forte" data-e="presetNovo">${P.salvar}</button></div></div>
  ${campoNovo("presetName", P.exemplo, "presetAdd")}
  ${filtros(P.abas, "presetBusca", P.buscar)}
  <div class="cartoes" data-e="presetList"></div>
  <div data-e="presetVazio"></div>
</div>`;

function cartao(p, i, ordenar) {
  const on = i === predefinicoes.emUso, pedais = pedaisDo(p), t = i < 4 ? teclaDe("som" + (i + 1)) : "", fav = !!p.favorito;
  const c = componente(`
<article class="cartao${on ? " on" : ""}" aria-label="${esc(p.nome)}">
  <div class="palquinho${pedais.length > 12 ? " muitos todos" : pedais.length > 5 ? " muitos" : ""}" aria-hidden="true">${pedais.map(peca).join("") || `<span class="xs">${P.semPedais}</span>`}</div>
  <div class="corpinho">
    <div class="linha entre"><div><h2 class="t2 corta">${esc(p.nome)}</h2><p class="xs corta">${INSTRUMENTOS[instrumentoDo(p)]}, ${P.pedais(pedais.length)}</p></div><button class="bt q liso favorito${fav ? " on" : ""}" data-a="favorito" aria-pressed="${fav}" aria-label="${fav ? P.desfavoritar : P.favoritar}" title="${fav ? P.desfavoritar : P.favoritar}">${icone("estrela")}</button></div>
    <div class="linha entre"><button class="bt${on ? " liso" : ""}" data-a="usar">${on ? P.emUso : P.usar}</button><span class="linha"><span class="key">${esc(t || P.semAtalho)}</span>${maisAcoes}</span></div>
  </div>
</article>`), q = a => c.el.querySelector(`[data-a="${a}"]`), lugar = noLugar(c.el.querySelector(".corpinho"));
  c.ouvir(q("usar"), "click", () => usar(i));
  c.ouvir(q("favorito"), "click", () => favoritar(i));
  c.aoRemover(ligarAcoes(c.el.querySelector(".mais-acoes"), () => [
    { titulo: P.atualizar, sub: P.dicaAtualizar, valor: () => lugar.confirmar(P.trocar(p.nome), G.substituir, () => atualizarSom(i)) },
    { titulo: G.renomear, valor: () => lugar.renomear(p.nome, v => renomearSom(i, v)) },
    ...(ordenar && i > 0 ? [{ titulo: P.antes, valor: () => moverSom(i, -1) }] : []),
    ...(ordenar && i < predefinicoes.lista.length - 1 ? [{ titulo: P.depois, valor: () => moverSom(i, 1) }] : []),
    { titulo: G.exportar, valor: () => exportarSom(i) },
    { titulo: G.excluir, perigo: true, valor: () => lugar.confirmar(P.excluir(p.nome), G.excluir, () => excluirSom(i)) }
  ]).remover);
  return c;
}

export function presets() {
  const c = componente(html()), caixa = c.$("presetList"), nada = c.$("presetVazio"), busca = ligarBusca(c, "presetBusca", () => desenhar());
  const breve = setupsEmBreve();
  c.el.append(c.usar(breve));
  const campo = ligarCampo(c, "presetName", "presetAdd", nome => { if (salvarSom(nome)) campo.fechar(); });
  let cartoes = [];
  const cabe = { todos: () => true, favoritos: p => p.favorito, guitarra: p => instrumentoDo(p) === 0, baixo: p => instrumentoDo(p) === 1, violao: p => instrumentoDo(p) === 2 };
  function desenhar() {
    const aba = nav.secoes.presets, setups = aba === "setups", { lista } = predefinicoes;
    marcarAbas(c, aba);
    breve.el.hidden = !setups; caixa.hidden = busca.lugar.hidden = setups;
    cartoes.splice(0).forEach(x => x.remover());
    if (setups) { nada.innerHTML = ""; return; }
    const quais = lista.map((p, i) => [p, i]).filter(([p]) => cabe[aba](p) && busca.acha(p.nome, ...pedaisDo(p).map(x => x.nome)));
    cartoes = quais.map(([p, i]) => cartao(p, i, aba === "todos" && busca.vazia()));
    caixa.append(...cartoes.map(x => x.el));
    nada.innerHTML = quais.length ? "" : lista.length ? vazio(P.nada, P.limpar) : vazio(P.listaVazia);
    const limpar = nada.querySelector('[data-a="limpar"]');
    if (limpar) limpar.addEventListener("click", () => { nav.secoes.presets = "todos"; busca.limpar(); });
  }
  c.aoRemover(() => cartoes.forEach(x => x.remover()));
  c.ouvir(c.$("presetNovo"), "click", campo.abrir);
  c.ouvir(c.$("presetImportar"), "click", importarSons);
  c.el.querySelectorAll("[data-aba]").forEach(b => c.ouvir(b, "click", () => ir("presets", b.dataset.aba)));
  let aba = nav.secoes.presets;
  c.quando(naNavegacao, () => {
    if (aba !== nav.secoes.presets) { aba = nav.secoes.presets; desenhar(); }
    if (nav.pagina !== "presets") return campo.fechar();
    marcarAbas(c, aba);
    if (nav.digitar) campo.abrir();
  });
  c.quando(nasPredefinicoes, desenhar); c.quando(nosAtalhos, desenhar);
  desenhar();
  return c;
}
