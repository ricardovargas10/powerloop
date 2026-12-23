// Biblioteca: loops salvos e as gravações de cada um.
import { componente, esc } from "./componente.js";
import { linha, listaVazia, campoNovo, ligarCampo } from "./linha.js";
import { loops, nosLoops, pedirLoops, salvarLoop, abrirLoop, renomearLoop, excluirLoop } from "../estado/salvos.js";
import { temSom, adicionarGravada } from "../estado/loop.js";
import { nav, naNavegacao, ir } from "../estado/navegacao.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { T } from "../aparencia/textos.js";

const B = T.biblioteca, L = T.loops, G = T.geral;
const html = () => `
<div class="biblioteca">
  <div class="abas" role="tablist">${Object.entries(B.abas).map(([aba, nome]) => `<button role="tab" data-aba="${aba}">${nome}</button>`).join("")}</div>
  <div data-secao="loops">${campoNovo("loopName", L.exemplo, "loopAdd", L.salvar)}<div class="m-list" data-e="loopList"></div><p class="xs pasta" data-e="loopsPath"></p></div>
  <div data-secao="gravadas"><div class="m-list" data-e="gravadasList"></div></div>
</div>`;

export function biblioteca() {
  const c = componente(html()), abas = [...c.el.querySelectorAll("[data-aba]")], secoes = [...c.el.querySelectorAll("[data-secao]")];
  const quando = d => d.toLocaleDateString("pt-BR") + ", " + d.toLocaleTimeString("pt-BR", { hour: "2-digit", minute: "2-digit" });
  const desenhar = {
    loops() {
      const caixa = c.$("loopList");
      c.$("loopsPath").textContent = loops.pasta ? L.pasta + ": " + loops.pasta : "";
      caixa.innerHTML = loops.lista.length ? "" : listaVazia(L.vazio);
      loops.lista.forEach(x => {
        const aberto = x.nome === loops.aberto;
        const l = linha({ nome: x.nome, detalhe: [aberto ? L.abertoAgora : "", L.faixas(x.faixas), quando(new Date(x.data))].filter(Boolean).join(" · "), marcada: aberto,
          botoes: [["abrir", L.botaoAbrir, aberto ? "" : "forte"], ["sobre", L.salvarPorCima, "", L.dicaPorCima], ["renomear", G.renomear], ["excluir", G.excluir, "perigo"]] });
        l.ao("abrir", () => temSom() ? l.confirmar(L.abrir(x.nome), G.abrir, () => abrirLoop(x.nome)) : abrirLoop(x.nome));
        l.ao("sobre", () => l.confirmar(L.trocar(x.nome), G.substituir, () => salvarLoop(x.nome, true)));
        l.ao("renomear", () => l.renomear(x.nome, v => renomearLoop(x.nome, v)));
        l.ao("excluir", () => l.confirmar(L.excluir(x.nome), G.excluir, () => excluirLoop(x.nome)));
        caixa.appendChild(l.el);
      });
    },
    gravadas() {
      const caixa = c.$("gravadasList"), com = loops.lista.filter(l => (l.gravadas || []).length);
      caixa.innerHTML = com.length ? "" : listaVazia(T.gravadas.vazio);
      com.forEach(x => {
        caixa.insertAdjacentHTML("beforeend", `<h2 class="grupo">${esc(x.nome)}</h2>`);
        x.gravadas.forEach(f => {
          const l = linha({ nome: f.nome, detalhe: [INSTRUMENTOS[f.instrumento] || INSTRUMENTOS[0], ...(x.seg > 0 ? [x.seg.toFixed(1).replace(".", ",") + " s"] : [])].join(" · "), botoes: [["adicionar", T.gravadas.adicionar, "", T.gravadas.dicaAdicionar]] });
          l.ao("adicionar", () => adicionarGravada(x.nome, f.indice));
          caixa.appendChild(l.el);
        });
      });
    }
  };
  const naTela = () => nav.pagina === "biblioteca" ? nav.secoes.biblioteca : null;
  let antes = null;
  function mostrar() {
    const agora = naTela(), aba = nav.secoes.biblioteca;
    abas.forEach(b => { const on = b.dataset.aba === aba; b.classList.toggle("on", on); b.setAttribute("aria-selected", String(on)); });
    secoes.forEach(s => { s.hidden = s.dataset.secao !== aba; });
    if (agora && agora !== antes) { desenhar[agora](); pedirLoops(); }
    if (agora === "loops" && nav.digitar) setTimeout(() => c.$("loopName").focus());
    antes = agora;
  }
  c.quando(naNavegacao, mostrar);
  c.quando(nosLoops, motivo => { if (motivo === "salvo") { c.$("loopName").value = ""; c.$("loopName").blur(); } if (naTela()) desenhar[naTela()](); });
  abas.forEach(b => c.ouvir(b, "click", () => ir("biblioteca", b.dataset.aba)));
  ligarCampo(c, "loopName", "loopAdd", () => salvarLoop(c.$("loopName").value, false));
  mostrar();
  return c;
}
