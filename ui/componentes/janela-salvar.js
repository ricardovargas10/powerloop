// Salvar preset e Salvar loop: substituir o que está em uso ou salvar como novo, sem sair da página. Sem nome, não salva.
import { janela, topoDaJanela } from "./janela.js";
import { predefinicoes, salvarSom, atualizarSom } from "../estado/predefinicoes.js";
import { loops, salvarLoop, naoSalvar, desistirDeFechar, fechandoLoop } from "../estado/salvos.js";
import { fechar } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const P = T.presets, L = T.loops;
const emUso = (linha, nome, botao, sub) => `<div class="ajuste curto" data-e="${linha}"><div><p class="t3 corta" data-e="${nome}"></p><p class="xs">${sub}</p></div><button class="bt" data-e="${botao}">${T.geral.substituir}</button></div>`;
const novo = (campo, botao, exemplo) => `<div class="sv-novo"><input class="escreve" data-e="${campo}" placeholder="${exemplo}" aria-label="${exemplo}" maxlength="60" spellcheck="false"><button class="bt forte" data-e="${botao}"></button></div>`;

// devolve a função que prepara o campo quando a janela abre
function ligarNome(c, campo, botao, salvar) {
  const nome = c.$(campo), b = c.$(botao), conferir = () => { b.disabled = !nome.value.trim(); }, vai = () => { if (nome.value.trim()) salvar(nome.value); };
  c.ouvir(nome, "input", conferir); c.ouvir(b, "click", vai); c.ouvir(nome, "keydown", e => { if (e.key === "Enter") vai(); });
  return () => { nome.value = ""; conferir(); nome.focus(); };
}

export function janelaSalvar() {
  const c = janela({ nome: "salvar", rotulo: P.salvar, classes: "sv-box", html: `
${topoDaJanela(P.salvar)}
<p class="s">${P.conteudo}</p>
${emUso("linhaEmUso", "presetEmUso", "presetTrocar", P.emUso)}
${novo("presetName", "presetAdd", P.exemplo)}` });
  const preparar = ligarNome(c, "presetName", "presetAdd", nome => { if (salvarSom(nome)) fechar(); });
  c.ouvir(c.$("presetTrocar"), "click", () => { atualizarSom(predefinicoes.emUso); fechar(); });
  c.aoMostrar((aberta, estava) => {
    if (!aberta || estava) return;
    const atual = predefinicoes.lista[predefinicoes.emUso];
    c.$("linhaEmUso").hidden = !atual; c.$("presetEmUso").textContent = atual ? atual.nome : ""; c.$("presetAdd").textContent = atual ? P.comoNovo : T.geral.salvar;
    preparar();
  });
  return c;
}

// a mesma janela pede o nome antes de fechar um loop, ou o programa, com gravações por salvar. Ela fecha quando o programa confirma que salvou
export function janelaSalvarLoop() {
  const c = janela({ nome: "salvarLoop", rotulo: L.salvar, classes: "sv-box", html: `
${topoDaJanela(L.salvar)}
<p class="s" data-e="loopPergunta"></p>
${emUso("linhaDoLoop", "loopEmUso", "loopTrocar", L.abertoAgora)}
${novo("loopName", "loopAdd", L.exemplo)}
<button class="bt liso sv-nao" data-e="loopNao">${L.naoSalvar}</button>` });
  const preparar = ligarNome(c, "loopName", "loopAdd", nome => salvarLoop(nome, false));
  c.ouvir(c.$("loopTrocar"), "click", () => salvarLoop(loops.aberto, true));
  c.ouvir(c.$("loopNao"), "click", naoSalvar);
  c.aoMostrar((aberta, estava) => {
    if (!aberta) return estava && desistirDeFechar();
    if (estava) return;
    const nome = loops.aberto;
    c.$("loopPergunta").textContent = fechandoLoop() ? L.antesDeFechar : L.sobreONome; c.$("loopNao").hidden = !fechandoLoop();
    c.$("linhaDoLoop").hidden = !nome; c.$("loopEmUso").textContent = nome; c.$("loopAdd").textContent = nome ? P.comoNovo : T.geral.salvar;
    preparar();
  });
  return c;
}
