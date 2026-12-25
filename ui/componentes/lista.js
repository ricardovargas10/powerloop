// Lista que abre abaixo do campo (padrão "select-only combobox" do W3C).
// cfg: rotulo() texto do campo; opcoes() [{ valor, titulo, sub, escolhida, etiqueta, classeDaEtiqueta } ou { grupo }]; escolher(opcao); rodape(); sinais que atualizam
import { componente, esc } from "./componente.js";
import { icone } from "./icones.js";
import { ler } from "../estado/estado.js";
import { T } from "../aparencia/textos.js";

const abertas = new Set();
export const campoLista = ({ e, rotulo, classes, botao, simbolo }) => `<div class="dd ${classes}" data-e="${e}"><button class="${botao} dd-btn" aria-haspopup="listbox" aria-expanded="false" aria-label="${rotulo}">${simbolo ? icone(simbolo).replace("ic ", "ic simbolo-do-campo ") : ""}<span class="dd-value"></span>${icone("descer")}</button><div class="dd-panel" role="listbox" hidden></div></div>`;

// o botão de mais ações, com um menu. acoes(): [{ titulo, valor: função, perigo }]
export const maisAcoes = `<div class="dd dd-acoes dd-right mais-acoes"><button class="bt q liso dd-btn" aria-haspopup="listbox" aria-expanded="false" aria-label="${T.geral.maisAcoes}">${icone("mais")}</button><div class="dd-panel" role="listbox" hidden></div></div>`;
export const ligarAcoes = (base, acoes) => lista(base, { opcoes: acoes, escolher: o => o.valor() });

export function lista(base, cfg) {
  const c = componente(base), raiz = c.el, btn = raiz.querySelector(".dd-btn"), painel = raiz.querySelector(".dd-panel"), campo = btn.querySelector(".dd-value");
  let itens = [], ativa = -1;
  const aberta = () => !painel.hidden;

  function desenhar() {
    painel.innerHTML = ""; itens = [];
    cfg.opcoes().forEach(o => {
      if (o.grupo) { painel.insertAdjacentHTML("beforeend", `<div class="dd-group">${esc(o.grupo)}</div>`); return; }
      const el = document.createElement("div"), i = itens.length;
      el.className = "dd-opt" + (o.escolhida ? " sel" : "") + (o.perigo ? " perigo" : "");
      el.setAttribute("role", "option"); el.setAttribute("aria-selected", o.escolhida ? "true" : "false");
      el.innerHTML = `<span class="dd-check">${o.escolhida ? icone("certo") : ""}</span><span class="dd-txt"><b>${esc(o.titulo)}</b>${o.sub ? `<small>${esc(o.sub)}</small>` : ""}</span>${o.etiqueta ? `<span class="dd-tag ${o.classeDaEtiqueta || ""}">${esc(o.etiqueta)}</span>` : ""}`;
      el.addEventListener("mousemove", () => ativar(i));
      el.addEventListener("click", () => escolher(i));
      painel.appendChild(el); itens.push({ o, el });
    });
    if (cfg.rodape) painel.insertAdjacentHTML("beforeend", `<div class="dd-foot">${esc(cfg.rodape())}</div>`);
  }
  function ativar(i) {
    if (itens[ativa]) itens[ativa].el.classList.remove("act");
    ativa = i;
    if (itens[i]) { itens[i].el.classList.add("act"); itens[i].el.scrollIntoView({ block: "nearest" }); }
  }
  function abrir() {
    abertas.forEach(f => f());
    desenhar(); painel.hidden = false; raiz.classList.add("open"); btn.setAttribute("aria-expanded", "true");
    abertas.add(fechar);
    // abre para o lado com espaço, com a altura que couber; perto da borda, anda para o lado até caber na janela
    raiz.classList.remove("acima"); painel.style.marginLeft = painel.style.marginRight = painel.style.maxHeight = "";
    const lugar = (raiz.closest(".corpo") || document.documentElement).getBoundingClientRect(), b = btn.getBoundingClientRect(), z = ler("interface.tamanho") / 100, altura = painel.offsetHeight * z;
    const abaixo = Math.min(lugar.bottom, innerHeight) - b.bottom - 14 * z, acima = b.top - Math.max(lugar.top, 0) - 14 * z, cabe = Math.max(abaixo, acima, 160);
    if (altura > abaixo) { if (acima > abaixo) raiz.classList.add("acima"); painel.style.maxHeight = cabe / z + "px"; painel.scrollIntoView({ block: "nearest" }); }
    const r = painel.getBoundingClientRect(), passa = r.right - (window.innerWidth - 8);
    if (passa > 0) painel.style.marginLeft = -Math.min(passa, r.left - 8) / z + "px"; else if (r.left < 8) painel.style.marginRight = (r.left - 8) / z + "px";
    ativar(Math.max(0, itens.findIndex(x => x.o.escolhida)));
  }
  function fechar(focar) {
    if (!aberta()) return;
    painel.hidden = true; raiz.classList.remove("open"); btn.setAttribute("aria-expanded", "false");
    abertas.delete(fechar);
    if (focar) btn.focus();
  }
  function escolher(i) {
    if (!itens[i]) return;
    cfg.escolher(itens[i].o); fechar(true); atualizar();
  }
  function atualizar() { if (cfg.rotulo) campo.textContent = cfg.rotulo(); if (aberta()) desenhar(); }

  c.ouvir(btn, "click", () => aberta() ? fechar(true) : abrir());
  c.ouvir(btn, "keydown", e => {
    if (!aberta()) { if (["ArrowDown", "ArrowUp", "Enter", " "].includes(e.key)) { e.preventDefault(); abrir(); } return; }
    const n = itens.length, faz = { ArrowDown: () => ativar((ativa + 1) % n), ArrowUp: () => ativar((ativa - 1 + n) % n), Home: () => ativar(0), End: () => ativar(n - 1),
      Enter: () => escolher(ativa), " ": () => escolher(ativa), Escape: () => fechar(true) }[e.key];
    if (faz) { e.preventDefault(); if (n) faz(); }
    else if (e.key === "Tab") fechar(false);
    else if (e.key.length === 1) {
      const k = e.key.toLowerCase(), i = itens.findIndex((_, j) => itens[(ativa + 1 + j) % n].o.titulo.toLowerCase().startsWith(k));
      if (i >= 0) ativar((ativa + 1 + i) % n);
    }
  });
  c.ouvir(document, "pointerdown", e => { if (!raiz.contains(e.target)) fechar(false); });
  c.aoRemover(() => abertas.delete(fechar));
  (cfg.sinais || []).forEach(s => c.quando(s, atualizar));
  atualizar();
  return { ...c, atualizar };
}
