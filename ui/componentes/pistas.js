// Palco, na ordem de uso: presets, pedais da cadeia e as faixas do loop. Das faixas vazias, só a próxima e as de voz aparecem.
import { componente, esc, tecla, marcaDeAlterado } from "./componente.js";
import { miniatura } from "./pedal.js";
import { desenharOnda } from "./onda.js";
import { icone, trocarIcone } from "./icones.js";
import { pressionado } from "./controles.js";
import { tempo } from "./faixa.js";
import { ler } from "../estado/estado.js";
import { INSTRUMENTOS, INSTRUMENTO_VOZ } from "../estado/parametros.js";
import { pedalDe } from "../estado/cadeia.js";
import { loop, armada, naLista, naFaixa, noTransporte, noMarcador, gravar, mudarMudo, novaFaixa } from "../estado/loop.js";
import { predefinicoes, nasPredefinicoes, naAlteracao, usar } from "../estado/predefinicoes.js";
import { loops, nosLoops, porSalvar } from "../estado/salvos.js";
import { nosAtalhos, teclaDe } from "../estado/atalhos.js";
import { ir } from "../estado/navegacao.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const P = T.palco, L = T.loop;
const bloco = (nome, e, texto, link, corpo, antes = "") => `<section class="bloco" aria-label="${nome}"><div class="linha entre"><h2 class="t2 corta" data-e="${e}">${nome}</h2><span class="linha">${antes}<button class="s atalho-da-pagina" data-ir="${link}">${texto}${icone("proximo")}</button></span></div>${corpo}</section>`;
const irAoClicar = c => { const b = c.el.querySelector("[data-ir]"); c.ouvir(b, "click", () => ir(b.dataset.ir)); };

// os presets com atalho; faltando algum, o próximo lugar salva o som atual
export function presetsDoPalco() {
  const c = componente(bloco(P.presets, "tituloPresets", P.verTodos, "presets", `<div class="timbres" data-e="timbres"></div>`)), caixa = c.$("timbres");
  function desenhar() {
    const { lista, emUso } = predefinicoes;
    caixa.innerHTML = lista.slice(0, 4).map((p, i) => {
      const t = teclaDe("som" + (i + 1));
      return `<button class="preset${i === emUso ? " on" : ""}" aria-pressed="${i === emUso}"><span class="t3 corta">${esc(p.nome)}</span>${i === emUso ? marcaDeAlterado : ""}${t ? `<span class="key">${esc(t)}</span>` : ""}</button>`;
    }).join("") + (lista.length < 4 ? `<button class="preset vago" data-novo>${icone("somar")}<span>${T.presets.salvar}</span></button>` : "");
    caixa.querySelectorAll(".preset:not([data-novo])").forEach((b, i) => b.addEventListener("click", () => usar(i)));
    const novo = caixa.querySelector("[data-novo]");
    if (novo) novo.addEventListener("click", () => abrir("salvar"));
    marcar();
  }
  function marcar() { const m = c.$("alterado"); if (m) m.hidden = !predefinicoes.alterado; }
  c.quando(nasPredefinicoes, desenhar); c.quando(nosAtalhos, desenhar); c.quando(naAlteracao, marcar);
  irAoClicar(c); desenhar();
  return c;
}

export function pedaisDoPalco() {
  const c = componente(bloco(P.pedais, "tituloPedais", P.pedaleira, "timbre", `<div class="efeitos" data-e="efeitos"></div>`)), caixa = c.$("efeitos"), minis = new Map();
  c.observar("cadeia", () => {
    const lista = ler("cadeia");
    for (const [id, m] of minis) if (!lista.includes(id)) { m.remover(); minis.delete(id); }
    lista.forEach(id => { if (!minis.has(id)) minis.set(id, miniatura(pedalDe(id))); });
    caixa.append(...lista.map(id => minis.get(id).el));
  });
  c.aoRemover(() => minis.forEach(m => m.remover()));
  irAoClicar(c);
  return c;
}

// uma faixa: nome, onda, situação e Gravar
function pista(f) {
  const c = componente(`<article class="pista"><div class="linha entre"><div class="nome-da-pista"><h3 class="t3 corta"></h3><p class="xs corta"></p></div><button class="grava"></button></div><p class="convite"><b class="t2">${P.primeira}</b><span class="s">${P.sobreAPrimeira}</span></p><div class="onda"><div class="empty"></div><i class="agulha"></i></div><div class="linha entre baixo"><span class="s corta situacao"></span><span class="linha"><span class="tecla-da-faixa"></span><button class="bt q liso b-mute" aria-label="${T.faixa.mudo}">${icone("volume")}</button></span></div></article>`);
  const q = s => c.el.querySelector(s), rec = q(".grava"), onda = q(".onda"), mudo = q(".b-mute");
  c.ouvir(mudo, "click", () => mudarMudo(f, !f.mudo));
  c.ouvir(rec, "pointerdown", e => { if (e.button === 0) gravar(f, e); });
  c.ouvir(rec, "keydown", e => { if (e.key === "Enter") gravar(f, e); });
  function dados() { q("h3").textContent = f.nome; q(".nome-da-pista p").textContent = INSTRUMENTOS[f.inst] || INSTRUMENTOS[0]; c.el.classList.toggle("muted", f.mudo); pressionado(mudo, f.mudo); trocarIcone(mudo.firstElementChild, f.mudo ? "mudo" : "volume"); mudo.title = T.faixa.mudo; }
  function numero() { const n = loop.faixas.indexOf(f) + 1; if (n) q(".tecla-da-faixa").innerHTML = n <= 9 ? tecla("rec" + n) : ""; dados(); }
  function situacao() {
    q(".situacao").textContent = f.estado === "contagem" ? L.contando(f.contagem) : f.estado === "gravando" ? L.gravando(tempo(f.gravado)) : f.mudo && f.estado !== "vazia" ? T.faixa.mudo : L.estados[f.estado];
  }
  function estado() {
    c.el.dataset.estado = f.estado; c.el.classList.toggle("rec", armada(f)); rec.classList.toggle("on", armada(f));
    rec.setAttribute("aria-label", (armada(f) ? T.transporte.encerrar : f.estado === "vazia" ? T.transporte.gravar : P.camada) + ", " + f.nome);
    q(".empty").hidden = desenharOnda(onda, f.onda && f.onda.picos, f.onda && f.onda.picosRec);
    situacao();
  }
  c.quando(naLista, numero); c.quando(noTransporte, situacao);
  c.quando(naFaixa, (x, qual) => { if (x !== f) return; if (qual === "dados") { dados(); situacao(); } else if (qual === "estado" || qual === "onda") estado(); });
  numero(); estado();
  return c;
}
export function pistasDoPalco() {
  const c = componente(bloco("", "nomeDoLoop", P.faixas, "loops", `<div class="pistas" data-e="pistas"></div>`, `<button class="s atalho-da-pagina salva" data-e="palcoSalvar" hidden>${T.loops.salvar}</button>`)), caixa = c.$("pistas"), minhas = new Map();
  c.el.setAttribute("aria-label", T.paginas.loops);
  const nova = componente(`<button class="pista vago">${icone("somar")}<span>${L.botoes.adicionar}</span></button>`);
  c.usar(nova); c.ouvir(nova.el, "click", () => novaFaixa());
  function montar() {
    for (const [f, x] of minhas) if (!loop.faixas.includes(f)) { x.remover(); minhas.delete(f); }
    loop.faixas.forEach(f => { if (!minhas.has(f)) minhas.set(f, pista(f)); });
    mostrar();
  }
  function mostrar() {
    const proxima = loop.faixas.find(f => f.estado === "vazia"), gravou = loop.faixas.some(f => f.estado !== "vazia");
    const a_vista = [...loop.faixas.filter(f => f.estado !== "vazia" || f === proxima || (gravou && f.inst === INSTRUMENTO_VOZ)).map(f => minhas.get(f).el), ...(proxima ? [] : [nova.el])];
    a_vista.forEach((el, i) => { if (caixa.children[i] !== el) caixa.insertBefore(el, caixa.children[i] || null); });      // o que já está no lugar não é tocado: pode estar sendo pressionado
    while (caixa.children.length > a_vista.length) caixa.lastElementChild.remove();
    caixa.classList.toggle("primeira", loop.faixas.length > 0 && !gravou);
    nome();
  }
  const nome = () => { c.$("nomeDoLoop").textContent = loops.aberto || L.atual; c.$("palcoSalvar").hidden = !porSalvar() || loop.faixas.some(armada); };
  c.ouvir(c.$("palcoSalvar"), "click", () => abrir("salvarLoop"));
  const marcar = () => { caixa.classList.toggle("com-loop", loop.existe); caixa.style.setProperty("--pos", loop.pos); };
  c.quando(naLista, montar); c.quando(nosLoops, nome); c.quando(noMarcador, marcar); c.quando(naFaixa, (f, qual) => { if (qual === "estado" || qual === "dados") mostrar(); });
  c.aoRemover(() => minhas.forEach(x => x.remover()));
  irAoClicar(c); montar(); marcar();
  return c;
}
