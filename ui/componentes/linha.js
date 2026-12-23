// Uma linha das listas (presets, loops, gravações): nome, detalhe e botões [ação, texto, classe, dica, desligado].
// Confirmar e renomear acontecem na própria linha.
import { elemento, esc } from "./componente.js";
import { T } from "../aparencia/textos.js";

export function linha({ nome, detalhe, marcada, botoes }) {
  const el = elemento(`<div class="m-row${marcada ? " on" : ""}"><div class="m-name"><span class="corta">${esc(nome)}</span><small class="corta">${esc(detalhe)}</small></div><div class="m-acoes">${botoes.map(([a, texto, classe, dica, parado]) =>
    `<button class="bt${classe ? " " + classe : ""}" data-a="${a}"${dica ? ` title="${dica}" aria-label="${dica}"` : ""}${parado ? " disabled" : ""}>${texto}</button>`).join("")}</div></div>`);
  const conteudo = [...el.childNodes], voltar = () => el.replaceChildren(...conteudo);
  return {
    el,
    ao: (a, f) => el.querySelector(`[data-a="${a}"]`).addEventListener("click", f),
    confirmar(texto, acao, sim) {
      el.innerHTML = `<span class="m-name ask">${esc(texto)}</span><div class="m-acoes"><button class="bt ${acao === T.geral.excluir ? "perigo" : "forte"}" data-a="sim">${acao}</button><button class="bt" data-a="nao">${T.geral.cancelar}</button></div>`;
      el.querySelector('[data-a="sim"]').addEventListener("click", sim);
      const nao = el.querySelector('[data-a="nao"]');
      nao.addEventListener("click", voltar); nao.focus();
    },
    renomear(atual, salvar) {
      el.innerHTML = `<input class="escreve" maxlength="60" spellcheck="false" aria-label="${T.geral.renomear}"><div class="m-acoes"><button class="bt forte" data-a="sim">${T.geral.salvar}</button><button class="bt" data-a="nao">${T.geral.cancelar}</button></div>`;
      const campo = el.querySelector("input"), pronto = () => { const v = campo.value.trim(); if (v && v !== atual) salvar(v); else voltar(); };
      campo.value = atual; campo.focus(); campo.select();
      el.querySelector('[data-a="sim"]').addEventListener("click", pronto); el.querySelector('[data-a="nao"]').addEventListener("click", voltar);
      campo.addEventListener("keydown", e => { if (e.key === "Enter") pronto(); if (e.key === "Escape") { e.stopPropagation(); voltar(); } });
    }
  };
}
export const listaVazia = texto => `<div class="m-empty">${texto}</div>`;
// campo do nome com o botão de salvar
export const campoNovo = (campo, exemplo, botao, texto) => `<div class="m-new"><input class="escreve" data-e="${campo}" placeholder="${exemplo}" aria-label="${exemplo}" maxlength="60" spellcheck="false"><button class="bt forte" data-e="${botao}">${texto}</button></div>`;
export function ligarCampo(c, campo, botao, salvar) {
  c.ouvir(c.$(botao), "click", salvar);
  c.ouvir(c.$(campo), "keydown", e => { if (e.key === "Enter") salvar(); });
}
