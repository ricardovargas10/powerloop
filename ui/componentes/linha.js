// Linhas da Biblioteca (loops e gravações) e o que elas têm em comum com os cartões de preset:
// confirmar e renomear no próprio lugar, e o campo do nome para salvar.
import { componente, esc } from "./componente.js";
import { maisAcoes, ligarAcoes } from "./lista.js";
import { icone } from "./icones.js";
import { T } from "../aparencia/textos.js";

const G = T.geral;

// troca o conteúdo de um elemento por uma pergunta ou por um campo, e volta
export function noLugar(el) {
  const conteudo = [...el.childNodes], voltar = () => el.replaceChildren(...conteudo), q = a => el.querySelector(`[data-a="${a}"]`);
  return {
    voltar,
    confirmar(texto, acao, sim, nao = voltar) {
      el.innerHTML = `<span class="m-name ask">${esc(texto)}</span><div class="m-acoes"><button class="bt ${acao === G.excluir ? "perigo" : "forte"}" data-a="sim">${acao}</button><button class="bt" data-a="nao">${G.cancelar}</button></div>`;
      q("sim").addEventListener("click", sim); q("nao").addEventListener("click", nao);
      q("nao").focus();
    },
    renomear(atual, salvar) {
      el.innerHTML = `<input class="escreve" maxlength="60" spellcheck="false" aria-label="${G.renomear}"><div class="m-acoes"><button class="bt forte" data-a="sim">${G.salvar}</button><button class="bt" data-a="nao">${G.cancelar}</button></div>`;
      const campo = el.querySelector("input"), pronto = () => { const v = campo.value.trim(); if (v && v !== atual) salvar(v); else voltar(); };
      campo.value = atual; campo.focus(); campo.select();
      q("sim").addEventListener("click", pronto); q("nao").addEventListener("click", voltar);
      campo.addEventListener("keydown", e => { if (e.key === "Enter") pronto(); if (e.key === "Escape") { e.stopPropagation(); voltar(); } });
    }
  };
}

// capa: classe da cor; acao: [nome, texto, função, dica]; acoes(linha): as do menu
export function linha({ nome, detalhe, lado, capa, marcada, acao, acoes }) {
  const [a, texto, fazer, dica] = acao;
  const c = componente(`<div class="m-row${marcada ? " on" : ""}"><span class="capa ${capa}" aria-hidden="true">${esc([...nome.trim()][0] || "").toUpperCase()}</span><div class="m-name"><span class="corta">${esc(nome)}</span><small class="corta">${esc(detalhe)}</small></div><span class="m-lado s corta">${esc(lado)}</span><div class="m-acoes"><button class="bt" data-a="${a}"${dica ? ` title="${dica}"` : ""}>${texto}</button>${acoes ? maisAcoes : ""}</div></div>`);
  Object.assign(c, noLugar(c.el));
  c.ouvir(c.el.querySelector(`[data-a="${a}"]`), "click", () => fazer(c));
  if (acoes) c.aoRemover(ligarAcoes(c.el.querySelector(".mais-acoes"), () => acoes(c)).remover);
  return c;
}

export const vazio = (texto, botao) => `<div class="m-empty"><p class="t2">${texto}</p>${botao ? `<button class="bt" data-a="limpar">${botao}</button>` : ""}</div>`;

// o campo do nome: aparece no botão de salvar da página e some ao salvar, cancelar ou sair
export const campoNovo = (campo, exemplo, botao) => `<div class="m-new" hidden><input class="escreve" data-e="${campo}" placeholder="${exemplo}" aria-label="${exemplo}" maxlength="60" spellcheck="false"><button class="bt forte" data-e="${botao}">${G.salvar}</button><button class="bt" data-a="cancelar">${G.cancelar}</button></div>`;
export function ligarCampo(c, nome, botao, salvar) {
  const campo = c.$(nome), caixa = campo.parentElement;
  const abrir = () => { caixa.hidden = false; setTimeout(() => campo.focus()); };
  const fechar = () => { campo.value = ""; campo.blur(); caixa.hidden = true; };
  c.ouvir(c.$(botao), "click", () => salvar(campo.value));
  c.ouvir(caixa.querySelector('[data-a="cancelar"]'), "click", fechar);
  c.ouvir(campo, "keydown", e => { if (e.key === "Enter") salvar(campo.value); if (e.key === "Escape") { e.stopPropagation(); fechar(); } });
  return { abrir, fechar };
}

// ---------- filtros e busca ----------
export const campoDeBusca = (e, rotulo) => `<label class="busca" data-e="${e}">${icone("buscar")}<input type="search" placeholder="${T.geral.buscar}" aria-label="${rotulo}" spellcheck="false"></label>`;
export const filtros = (abas, busca, rotulo) => `<div class="filtros"><div class="abas" role="tablist">${Object.entries(abas).map(([id, nome]) => `<button role="tab" data-aba="${id}">${nome}</button>`).join("")}</div>${campoDeBusca(busca, rotulo)}</div>`;
const semAcento = t => String(t).normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
export function ligarBusca(c, busca, mostrar) {
  const lugar = c.$(busca), campo = lugar.querySelector("input");
  c.ouvir(campo, "input", mostrar);
  return {
    lugar,
    acha: (...textos) => { const quer = semAcento(campo.value.trim()); return !quer || textos.some(t => semAcento(t).includes(quer)); },
    vazia: () => !campo.value.trim(),
    limpar() { campo.value = ""; mostrar(); }
  };
}
export function marcarAbas(c, qual) {
  c.el.querySelectorAll("[data-aba]").forEach(b => {
    const on = b.dataset.aba === qual, fila = b.parentNode;
    b.classList.toggle("on", on); b.setAttribute("aria-selected", String(on));
    if (on) fila.scrollLeft = b.offsetLeft - fila.offsetLeft - (fila.clientWidth - b.offsetWidth) / 2;      // em tela estreita as abas ficam em uma fila: a escolhida fica à vista
  });
}
