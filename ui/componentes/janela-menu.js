// Janela do menu: pré-definições, loops salvos, faixas gravadas e atalhos.
import { elemento, esc } from "./componente.js";
import { janela } from "./janela.js";
import { janelas, abrir } from "../estado/janelas.js";
import { predefinicoes, nasPredefinicoes, usar, salvarSom, atualizarSom, moverSom, renomearSom, excluirSom, loops, nosLoops, pedirLoops, salvarLoop, abrirLoop, renomearLoop, excluirLoop } from "../estado/salvos.js";
import { temSom, adicionarGravada } from "../estado/loop.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { ACOES, atalhos, nosAtalhos, nomeDaTecla, teclaDe, esperarTecla, cancelarEspera, restaurarPadrao } from "../estado/atalhos.js";
import { T } from "../aparencia/textos.js";

// uma linha das listas: nome, detalhe e botões [ação, texto, classe, dica, desligado]
function linha({ nome, detalhe, marcada, botoes }) {
  const el = elemento(`<div class="m-row${marcada ? " on" : ""}"><div class="m-name">${esc(nome)}<small>${esc(detalhe)}</small></div>${botoes.map(([a, texto, classe, dica, parado]) =>
    `<button class="btn${classe ? " " + classe : ""}" data-a="${a}"${dica ? ` title="${dica}"` : ""}${parado ? " disabled" : ""}>${texto}</button>`).join("")}</div>`);
  const conteudo = [...el.childNodes], voltar = () => el.replaceChildren(...conteudo);
  return {
    el,
    ao: (a, f) => el.querySelector(`[data-a="${a}"]`).addEventListener("click", f),
    confirmar(texto, sim) {                                  // pergunta na própria linha
      el.innerHTML = `<span class="m-name ask">${esc(texto)}</span><button class="btn perigo">${T.geral.sim}</button><button class="btn">${T.geral.nao}</button>`;
      const [s, n] = el.querySelectorAll("button");
      s.addEventListener("click", sim); n.addEventListener("click", voltar); n.focus();
    },
    renomear(atual, salvar) {
      el.innerHTML = `<input maxlength="60" spellcheck="false"><button class="btn on">${T.geral.salvar}</button><button class="btn">${T.geral.cancelar}</button>`;
      const campo = el.querySelector("input"), [ok, nao] = el.querySelectorAll("button"), pronto = () => { const v = campo.value.trim(); if (v && v !== atual) salvar(v); else voltar(); };
      campo.value = atual; campo.focus(); campo.select();
      ok.addEventListener("click", pronto); nao.addEventListener("click", voltar);
      campo.addEventListener("keydown", e => { if (e.key === "Enter") pronto(); if (e.key === "Escape") { e.stopPropagation(); voltar(); } });
    }
  };
}
const vazio = texto => `<div class="m-empty">${texto}</div>`;

const M = T.menu, pagina = (aba, dica, corpo) => `<div class="tab-page" data-page="${aba}"><p class="modal-hint">${dica}</p>${corpo}</div>`;
const novo = (campo, exemplo, botao, texto) => `<div class="m-new"><input data-e="${campo}" placeholder="${exemplo}" maxlength="60" spellcheck="false"><button class="btn on" data-e="${botao}">${texto}</button></div>`;
const html = () => `
<div class="modal-head">
  <div class="p-title">${M.titulo}</div>
  <div class="modal-tabs" role="tablist">${Object.entries(M.abas).map(([aba, nome]) => `<button role="tab" data-tab="${aba}">${nome}</button>`).join("")}</div>
  <button class="modal-close" data-e="fechar" aria-label="${T.geral.fechar}">×</button>
</div>
<div class="modal-body">
  ${pagina("sons", T.predefinicoes.dica, `<div class="m-list" data-e="presetList"></div>` + novo("presetName", T.predefinicoes.exemplo, "presetAdd", T.predefinicoes.salvar))}
  ${pagina("loops", `${T.loops.dica} <span data-e="loopsPath"></span>`, `<div class="m-list" data-e="loopList"></div>` + novo("loopName", T.loops.exemplo, "loopAdd", T.loops.salvar))}
  ${pagina("gravadas", T.gravadas.dica, `<div class="m-list" data-e="gravadasList"></div>`)}
  ${pagina("atalhos", T.atalhos.dica, `<div class="m-keys" data-e="keyList"></div><div class="m-new"><span></span><button class="btn" data-e="keysReset">${T.atalhos.restaurar}</button></div>`)}
</div>`;

export function janelaMenu() {
  const c = janela({ nome: "menu", rotulo: M.titulo, html: html() }), abas = [...c.el.querySelectorAll(".modal-tabs button")], paginas = [...c.el.querySelectorAll(".tab-page")];

  const desenhar = {
    sons() {
      const caixa = c.$("presetList"), P = T.predefinicoes, { lista, emUso } = predefinicoes;
      caixa.innerHTML = lista.length ? "" : vazio(P.listaVazia);
      lista.forEach((p, i) => {
        const t = i < 4 ? teclaDe("som" + (i + 1)) : "";
        const l = linha({ nome: p.nome, detalhe: (i === emUso ? P.emUso : "") + (t ? P.atalho(t) : P.semAtalho), marcada: i === emUso, botoes: [["usar", P.usar, "on"], ["atualizar", P.atualizar, "", P.dicaAtualizar],
          ["subir", "↑", "", P.subir, i === 0], ["descer", "↓", "", P.descer, i === lista.length - 1], ["renomear", T.geral.renomear], ["excluir", T.geral.excluir, "perigo"]] });
        l.ao("usar", () => usar(i)); l.ao("subir", () => moverSom(i, -1)); l.ao("descer", () => moverSom(i, 1));
        l.ao("atualizar", () => l.confirmar(P.trocar(p.nome), () => atualizarSom(i)));
        l.ao("renomear", () => l.renomear(p.nome, v => renomearSom(i, v)));
        l.ao("excluir", () => l.confirmar(P.excluir(p.nome), () => excluirSom(i)));
        caixa.appendChild(l.el);
      });
    },
    loops() {
      const caixa = c.$("loopList"), L = T.loops;
      c.$("loopsPath").textContent = loops.pasta ? L.pasta(loops.pasta) : "";
      caixa.innerHTML = loops.lista.length ? "" : vazio(L.vazio);
      loops.lista.forEach(x => {
        const d = new Date(x.data), quando = d.toLocaleDateString("pt-BR") + " " + d.toLocaleTimeString("pt-BR", { hour: "2-digit", minute: "2-digit" }), aberto = x.nome === loops.aberto;
        const l = linha({ nome: x.nome, detalhe: `${L.faixas(x.faixas)} · ${quando}${aberto ? L.abertoAgora : ""}`, marcada: aberto,
          botoes: [["abrir", L.botaoAbrir, "on"], ["sobre", L.salvarPorCima, "", L.dicaPorCima], ["renomear", T.geral.renomear], ["excluir", T.geral.excluir, "perigo"]] });
        l.ao("abrir", () => temSom() ? l.confirmar(L.abrir, () => abrirLoop(x.nome)) : abrirLoop(x.nome));
        l.ao("sobre", () => l.confirmar(L.trocar(x.nome), () => salvarLoop(x.nome, true)));
        l.ao("renomear", () => l.renomear(x.nome, v => renomearLoop(x.nome, v)));
        l.ao("excluir", () => l.confirmar(L.excluir(x.nome), () => excluirLoop(x.nome)));
        caixa.appendChild(l.el);
      });
    },
    gravadas() {
      const caixa = c.$("gravadasList"), com = loops.lista.filter(l => (l.gravadas || []).length);
      caixa.innerHTML = com.length ? "" : vazio(T.gravadas.vazio);
      com.forEach(x => {
        caixa.insertAdjacentHTML("beforeend", `<h4>${esc(x.nome)}</h4>`);
        x.gravadas.forEach(f => {
          const l = linha({ nome: f.nome, detalhe: [INSTRUMENTOS[f.instrumento] || INSTRUMENTOS[0], ...(x.seg > 0 ? [x.seg.toFixed(1).replace(".", ",") + " s"] : [])].join(" · "), botoes: [["adicionar", T.gravadas.adicionar, "on"]] });
          l.ao("adicionar", () => adicionarGravada(x.nome, f.indice));
          caixa.appendChild(l.el);
        });
      });
    },
    atalhos() {
      const caixa = c.$("keyList"), A = T.atalhos;
      caixa.innerHTML = A.colunas.map(x => `<span class="m-col">${x}</span>`).join("");
      ACOES.forEach(a => {
        if (a.grupo) { caixa.insertAdjacentHTML("beforeend", `<h4>${a.grupo}</h4>`); return; }
        const l = elemento(`<div class="m-key"><span>${esc(a.nome)}</span><button data-tipo="local"></button><button data-tipo="global"></button></div>`);
        l.querySelectorAll("button").forEach(b => {
          const tipo = b.dataset.tipo, t = nomeDaTecla(atalhos[tipo][a.id]), e = atalhos.esperando, esperando = !!e && e.acao === a.id && e.tipo === tipo, recusado = tipo === "global" && !!t && atalhos.recusados.has(a.id);
          b.textContent = esperando ? A.pressione : t || A.nenhum; b.title = recusado ? A.emUso : "";
          b.classList.toggle("esperando", esperando); b.classList.toggle("vazio", !t); b.classList.toggle("falha", recusado);
          b.addEventListener("click", () => esperarTecla(a.id, tipo));
        });
        caixa.appendChild(l);
      });
    }
  };
  const visivel = aba => janelas.aberta === "menu" && janelas.aba === aba;
  const seVisivel = (...quais) => () => quais.filter(visivel).forEach(a => desenhar[a]());

  let antes = null;
  c.aoMostrar(mostrar => {
    const agora = mostrar ? janelas.aba : null;
    if (!mostrar || agora !== "atalhos") cancelarEspera();
    if (!mostrar) { antes = null; return; }
    abas.forEach(b => b.classList.toggle("on", b.dataset.tab === agora));
    paginas.forEach(p => { p.hidden = p.dataset.page !== agora; });
    if (agora !== antes) { desenhar[agora](); if (agora === "loops" || agora === "gravadas") pedirLoops(); }
    antes = agora;
    if (janelas.digitar) { janelas.digitar = false; setTimeout(() => { const i = c.el.querySelector(`.tab-page[data-page="${agora}"] .m-new input`); if (i) i.focus(); }, 30); }
  });
  c.quando(nasPredefinicoes, seVisivel("sons")); c.quando(nosAtalhos, seVisivel("sons", "atalhos"));
  c.quando(nosLoops, motivo => { if (motivo === "salvo") c.$("loopName").value = ""; seVisivel("loops", "gravadas")(); });

  abas.forEach(b => c.ouvir(b, "click", () => abrir("menu", b.dataset.tab)));
  c.ouvir(c.$("keysReset"), "click", restaurarPadrao);
  const campo = (e, botao, salvar) => { c.ouvir(c.$(botao), "click", salvar); c.ouvir(c.$(e), "keydown", ev => { if (ev.key === "Enter") salvar(); }); };
  campo("presetName", "presetAdd", () => { salvarSom(c.$("presetName").value); c.$("presetName").value = ""; });
  campo("loopName", "loopAdd", () => salvarLoop(c.$("loopName").value, false));
  return c;
}
