// Salvar preset: substituir o que está em uso ou salvar como novo, sem sair da página.
import { janela, topoDaJanela } from "./janela.js";
import { predefinicoes, salvarSom, atualizarSom } from "../estado/predefinicoes.js";
import { fechar } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const P = T.presets;
const html = () => `
${topoDaJanela(P.salvar)}
<p class="s">${P.conteudo}</p>
<div class="ajuste curto" data-e="linhaEmUso"><div><p class="t3 corta" data-e="presetEmUso"></p><p class="xs">${P.emUso}</p></div><button class="bt" data-e="presetTrocar">${T.geral.substituir}</button></div>
<div class="sv-novo"><input class="escreve" data-e="presetName" placeholder="${P.exemplo}" aria-label="${P.exemplo}" maxlength="60" spellcheck="false"><button class="bt forte" data-e="presetAdd"></button></div>`;

export function janelaSalvar() {
  const c = janela({ nome: "salvar", rotulo: P.salvar, classes: "sv-box", html: html() }), nome = c.$("presetName");
  const salvar = () => { if (salvarSom(nome.value)) fechar(); };
  c.ouvir(c.$("presetAdd"), "click", salvar);
  c.ouvir(nome, "keydown", e => { if (e.key === "Enter") salvar(); });
  c.ouvir(c.$("presetTrocar"), "click", () => { atualizarSom(predefinicoes.emUso); fechar(); });
  c.aoMostrar((aberta, estava) => {
    if (!aberta || estava) return;
    const emUso = predefinicoes.lista[predefinicoes.emUso];
    c.$("linhaEmUso").hidden = !emUso; c.$("presetEmUso").textContent = emUso ? emUso.nome : ""; c.$("presetAdd").textContent = emUso ? P.comoNovo : T.geral.salvar;
    nome.value = ""; nome.focus();
  });
  return c;
}
