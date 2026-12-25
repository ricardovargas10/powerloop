// A tela do launcher: desenha o estado e manda os cliques para ele. As cores, a letra, os botões e os ícones são os do PowerLoop.
import { icone, marca } from "./icones.js";
import { semNavegador } from "./navegador.js";
import { T, textoDoErro } from "./textos.js";
import { tamanho, partesDasNotas } from "./versoes.js";
import { E, quandoMudar, comecar, atual, doCanal, maisNova, info, nome, minima, ocupado, botao, podeUsarBotao, aviso, instalar, usarBotao, repetir, adiar, cancelar, escolherCanal, verificar, cmd } from "./estado.js";

const esc = s => String(s == null ? "" : s).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const dia = iso => iso ? new Date(iso).toLocaleDateString("pt-BR") : "";
document.body.innerHTML = `
<div class="launcher">
  <section class="painel">
    <div class="marca">${marca}<h1 class="t1">PowerLoop</h1></div>
    <p class="s">${T.slogan}</p>
    <div class="vao"></div>
    <div class="caixa aviso" data-e="aviso" role="status" hidden><p class="t3" data-e="avisoTitulo"></p><p class="s" data-e="avisoTexto"></p><div class="linha quebra" data-e="avisoBotoes"><button class="bt forte" data-e="avisoSim"></button><button class="bt" data-e="avisoNao">${T.maisTarde}</button></div></div>
    <div data-e="uso">
      <p class="xs" id="canalNome">${T.canal}</p>
      <div class="dd dd-campo acima" data-e="canal"><button class="campo dd-btn" aria-haspopup="listbox" aria-expanded="false" aria-labelledby="canalNome"><span class="dd-value"></span>${icone("descer")}</button><div class="dd-panel" role="listbox" tabindex="-1" hidden></div></div>
      <div class="linha abre"><button class="bt forte" data-e="abrir"></button>
        <div class="dd dd-acoes acima" data-e="opcoes"><button class="bt q dd-btn" aria-haspopup="menu" aria-expanded="false" aria-label="${T.opcoes}" title="${T.opcoes}">${icone("mais")}</button><div class="dd-panel" role="menu" hidden></div></div></div>
    </div>
    <div class="caixa andamento" data-e="progresso" hidden><div class="linha entre"><p class="t3" data-e="progressoTitulo"></p><p class="t3 num" data-e="progressoPorcento"></p></div>
      <div class="trilho" role="progressbar" aria-valuemin="0" aria-valuemax="100"><i data-e="progressoBarra"></i></div>
      <div class="linha entre"><p class="s num" data-e="progressoTexto"></p><button class="bt" data-e="cancelar">${T.cancelar}</button></div></div>
    <p class="xs" data-e="instalada"></p>
  </section>
  <section class="caixa notas"><div class="linha entre notas-topo"><div><h2 class="t1" data-e="notasTitulo"></h2><p class="xs" data-e="notasData"></p></div><button class="bt liso" data-e="todas"></button></div><div class="notas-corpo" data-e="notas" tabindex="0"></div></section>
</div>
<div class="carregando" data-e="carregando" role="status"><i class="giro"></i><p class="s" data-e="carregandoTexto"></p></div>`;
const $ = e => document.querySelector(`[data-e="${e}"]`), texto = (e, t) => { if ($(e).textContent !== t) $(e).textContent = t; };

// ---------- notas: as de uma versão ou a lista de todas ----------
let vendo = null, lista = false;                             // vendo: a versão escolhida na lista; sem escolha, a mais nova do canal
const negrito = t => esc(t).replace(/\*\*(.+?)\*\*/g, "<b>$1</b>");
let notasDeAgora = "";
function notas() {
  const v = vendo && info(vendo) && doCanal().includes(info(vendo)) ? info(vendo) : maisNova(), todas = doCanal();
  texto("notasTitulo", lista ? T.todas : v ? T.novidades(nome(v.tag)) : "PowerLoop"); texto("notasData", lista || !v ? "" : dia(v.data));
  $("todas").hidden = todas.length < 2 && !lista; $("todas").textContent = lista ? T.fechar : T.todas;
  const html = lista ? `<div class="versoes">${todas.map(x => `<button class="versao" data-tag="${esc(x.tag)}"><span class="t3">${esc(nome(x.tag))}</span><span class="xs">${dia(x.data)}</span>${x.tag === atual() ? `<span class="dd-tag ok">${T.emUso}</span>` : ""}</button>`).join("")}</div>`
    : v ? partesDasNotas(v.notas).map(p => `<div>${p.titulo ? `<h3 class="t3">${esc(p.titulo)}</h3>` : ""}${p.itens.map(i => `<p class="s">${negrito(i)}</p>`).join("")}</div>`).join("") || `<p class="s">${T.semNotas}</p>`
    : E.buscou ? `<p class="s">${E.erroBusca ? textoDoErro(E.erroBusca) : T.nenhumaVersao}</p>` : "";
  if (html === notasDeAgora) return;
  notasDeAgora = html; $("notas").innerHTML = html; $("notas").scrollTop = 0;
}
$("todas").addEventListener("click", () => { lista = !lista; notas(); });
$("notas").addEventListener("click", e => { const b = e.target.closest("[data-tag]"); if (b) { vendo = b.dataset.tag; lista = false; notas(); $("notas").focus(); } });

// ---------- listas que abrem para cima: canal e opções ----------
function menu(raiz, itens, escolher) {
  const btn = raiz.querySelector(".dd-btn"), painel = raiz.querySelector(".dd-panel");
  let ativo = 0;
  const opcoes = () => [...painel.querySelectorAll(".dd-opt")];
  const ativar = i => { const o = opcoes(); ativo = (i + o.length) % o.length; o.forEach((x, j) => x.classList.toggle("act", j === ativo)); };
  const fechar = focar => { if (painel.hidden) return; painel.hidden = true; raiz.classList.remove("open"); btn.setAttribute("aria-expanded", "false"); if (focar) btn.focus(); };
  function abrir() {
    const { html, escolhida = 0 } = itens();
    painel.innerHTML = html; painel.hidden = false; raiz.classList.add("open"); btn.setAttribute("aria-expanded", "true"); ativar(escolhida);
  }
  btn.addEventListener("click", () => painel.hidden ? abrir() : fechar(true));
  painel.addEventListener("click", e => { const o = e.target.closest(".dd-opt"); if (o) { fechar(true); escolher(o.dataset.valor); } });
  painel.addEventListener("mousemove", e => { const i = opcoes().indexOf(e.target.closest(".dd-opt")); if (i >= 0 && i !== ativo) ativar(i); });
  btn.addEventListener("keydown", e => {
    if (painel.hidden) { if (["ArrowDown", "ArrowUp"].includes(e.key)) { e.preventDefault(); abrir(); } return; }
    const faz = { ArrowDown: () => ativar(ativo + 1), ArrowUp: () => ativar(ativo - 1), Enter: () => opcoes()[ativo].click(), " ": () => opcoes()[ativo].click(), Escape: () => fechar(true), Tab: () => fechar(false) }[e.key];
    if (faz) { if (e.key !== "Tab") e.preventDefault(); faz(); }
  });
  document.addEventListener("pointerdown", e => { if (!raiz.contains(e.target)) fechar(false); });
  return fechar;
}
const opcao = (valor, titulo, sub = "", certa) => `<div class="dd-opt${certa ? " sel" : ""}" role="${certa === undefined ? "menuitem" : "option"}"${certa === undefined ? "" : ` aria-selected="${certa}"`} data-valor="${valor}"><span class="dd-check">${certa ? "✓" : ""}</span><span class="dd-txt"><b>${esc(titulo)}</b>${sub ? `<small>${esc(sub)}</small>` : ""}</span></div>`;
menu($("canal"), () => ({ escolhida: E.canal === "teste" ? 1 : 0, html: ["estavel", "teste"].map(c => { const v = maisNova(c), [n, sub] = T.canais[c]; return opcao(c, n, sub + (v ? ", " + nome(v.tag) : ""), c === E.canal); }).join("") }), c => { vendo = null; lista = false; escolherCanal(c); });
menu($("opcoes"), () => ({ html: opcao("verificar", T.verificar) + opcao("pasta", T.pasta) + (E.launcher ? `<p class="xs rodape-do-menu">${esc(T.launcher(E.launcher))}</p>` : "") }), qual => qual === "pasta" ? cmd("pasta") : verificar());

// ---------- botões ----------
let doAviso = null;
$("abrir").addEventListener("click", usarBotao);
$("cancelar").addEventListener("click", cancelar);
$("avisoNao").addEventListener("click", adiar);
$("avisoSim").addEventListener("click", () => { if (doAviso) doAviso(); });

// ---------- desenho ----------
let carregandoDesde = Date.now(), relogio = 0;
function carregando() {
  const sim = !E.buscou || E.atualizandoLauncher, caixa = $("carregando");
  texto("carregandoTexto", E.atualizandoLauncher ? T.atualizandoLauncher + (E.progresso && E.progresso.total ? `, ${Math.floor(E.progresso.feito / E.progresso.total * 100)}%` : "") : T.carregando);
  clearTimeout(relogio);
  if (sim) { if (caixa.classList.contains("sumiu")) carregandoDesde = Date.now(); }
  else { const falta = carregandoDesde + 600 - Date.now(); if (falta > 0) { relogio = setTimeout(desenhar, falta); return; } }      // no mínimo 0,6 s, para não piscar
  caixa.classList.toggle("sumiu", !sim); document.body.classList.toggle("abrindo", sim);
}
function mostrarAviso() {
  const a = aviso();
  $("aviso").hidden = !a; doAviso = null;
  if (!a) return;
  const m = minima(), erro = E.falha || E.erroBusca, [titulo, sub] = T.avisos[a.tipo]({
    canal: T.canais[E.canal][0], atual: nome(atual()), nova: a.nova && nome(a.nova.tag), tamanho: a.nova && tamanho(a.nova.tamanho), data: m && m.data && new Date(m.data + "T00:00:00").toLocaleDateString("pt-BR"),
    versao: E.concluido && E.concluido.tag && nome(E.concluido.tag), launcher: E.launcher, codigo: erro && erro.codigo, erro: textoDoErro(erro)
  });
  texto("avisoTitulo", titulo); texto("avisoTexto", sub);
  $("aviso").dataset.tipo = a.tipo;
  const botaoDoAviso = { disponivel: [T.atualizar, () => instalar(a.nova)], prazo: [T.atualizar, () => instalar(a.nova)], semVerificar: [T.tentarNovamente, verificar], semInstalacao: [T.tentarNovamente, verificar], falhaInstalar: [T.tentarNovamente, repetir] }[a.tipo];
  $("avisoBotoes").hidden = !botaoDoAviso; $("avisoNao").hidden = !a.adiar;
  if (botaoDoAviso) { texto("avisoSim", botaoDoAviso[0]); doAviso = botaoDoAviso[1]; }
}
function mostrarProgresso() {
  const p = E.progresso, porcento = p && p.total > 0 ? Math.min(100, p.feito / p.total * 100) : 0, X = T.progresso, vai = !!E.baixando;
  $("progresso").hidden = !vai; $("uso").hidden = ocupado();
  if (!vai) return;
  texto("progressoTitulo", (atual() ? X.atualizacao : X.instalacao) + " " + nome(E.baixando)); texto("progressoPorcento", p && p.total > 0 ? Math.floor(porcento) + "%" : "");
  texto("progressoTexto", p ? X.andamento(tamanho(p.feito) || "0 MB", tamanho(p.total)) : X.preparando);
  $("progressoBarra").style.transform = `scaleX(${(porcento / 100).toFixed(3)})`; $("progressoBarra").parentNode.setAttribute("aria-valuenow", Math.floor(porcento));
}
function desenhar() {
  document.body.classList.toggle("pre-release", E.canal === "teste");
  $("canal").querySelector(".dd-value").textContent = T.canais[E.canal][0];
  $("abrir").disabled = !podeUsarBotao(); texto("abrir", E.abrindo ? T.botao.abrindo : T.botao[botao()]);
  texto("instalada", T.instalada(atual() && nome(atual())));
  notas(); mostrarProgresso(); mostrarAviso(); carregando();
}
quandoMudar(desenhar);

document.addEventListener("keydown", e => { if (e.key === "Escape" && lista) { lista = false; notas(); } });
semNavegador(".notas-corpo");
comecar();
