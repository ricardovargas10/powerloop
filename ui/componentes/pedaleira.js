// Página Timbre: a cadeia, só com pedais, o pedal escolhido em destaque e a lista para adicionar pedais. O amplificador abre no lugar do pedal, por um botão.
import { componente } from "./componente.js";
import { pedal, miniatura, cores } from "./pedal.js";
import { nosPlugins, naLista } from "../estado/plugins.js";
import { ir } from "../estado/navegacao.js";
import { amplificador } from "./amplificador.js";
import { icone, trocarIcone } from "./icones.js";
import { ler, observar } from "../estado/estado.js";
import { PEDAIS, GRUPOS_DE_PEDAIS } from "../estado/parametros.js";
import { selecao, naSelecao, selecionar, adicionar, tirar, restaurar, pedalDe, temPedal } from "../estado/cadeia.js";
import { T } from "../aparencia/textos.js";

const B = T.timbre;
const opcoes = () => GRUPOS_DE_PEDAIS.map(([nome, ...ids]) => [nome, ids.filter(naLista)]).filter(([, ids]) => ids.length).map(([nome, ids]) => `
      <div class="grupo-de-pedais"><h3 class="xs">${nome}</h3>${ids.map(id => `<button class="opcao p-${id}"${cores(pedalDe(id))} data-pedal="${id}"><i class="ponto"></i><span>${pedalDe(id).nome}</span>${icone("somar")}</button>`).join("")}</div>`).join("");
const html = () => `
<div class="timbre">
  <div class="cadeia" data-e="cadeia"></div>
  <div class="duas">
    <div class="destaque" data-e="destaque">
      <div class="tablado" data-e="tablado"><i class="cabo c-e"></i><i class="cabo c-d"></i><button class="bt do-amp" data-e="abrirAmp">${T.amplificador.nome}</button>
        <div class="do-pedal"><button class="bt" data-e="pedalRestaurar">${icone("restaurar")}${B.restaurar}</button><button class="bt" data-e="pedalTirar">${icone("remover")}${B.remover}</button></div></div>
    </div>
    <aside class="lista-de-pedais" aria-label="${B.adicionar}"><h2 class="t2">${B.adicionar}</h2><div class="grupos" data-e="grupos">${opcoes()}</div><button class="bt" data-e="maisPedais">${icone("plugins")}${B.mais}</button></aside>
  </div>
</div>`;

export function pedaleira() {
  const c = componente(html()), fila = c.$("cadeia"), tablado = c.$("tablado"), elos = new Map();
  const grandes = new Map();
  function completar() {                                       // um plugin põe e tira pedais com a página montada
    for (const [id, g] of grandes) if (!pedalDe(id)) { g.remover(); grandes.delete(id); }
    PEDAIS.forEach(p => { if (!grandes.has(p.id)) { const g = pedal(p); tablado.append(g.el); grandes.set(p.id, g); } });
  }
  completar(); c.aoRemover(() => grandes.forEach(g => g.remover()));
  const amp = amplificador();
  c.$("destaque").append(c.usar(amp));
  const volta = componente(`<button class="bt sobre-cor" data-e="fecharAmp">${T.paginas.pedais}</button>`);
  amp.$("ampAcoes").prepend(c.usar(volta));
  let ultimo = selecao.id;                                     // o pedal que estava aberto antes do amplificador
  c.ouvir(c.$("abrirAmp"), "click", () => selecionar("amp"));
  c.ouvir(volta.el, "click", () => selecionar(temPedal(ultimo) ? ultimo : ler("cadeia")[0]));

  function montar() {
    const lista = ler("cadeia");
    for (const [id, m] of elos) if (!lista.includes(id)) { m.remover(); elos.delete(id); }
    lista.forEach(id => { if (!elos.has(id)) elos.set(id, miniatura(pedalDe(id), selecionar)); });
    fila.append(...lista.map(id => elos.get(id).el)); fila.hidden = volta.el.hidden = !lista.length;
    c.el.querySelectorAll("[data-pedal]").forEach(b => { const tem = temPedal(b.dataset.pedal); b.classList.toggle("tem", tem); trocarIcone(b.lastElementChild, tem ? "certo" : "somar"); b.title = tem ? B.naCadeia : B.incluir; b.setAttribute("aria-label", b.children[1].textContent + ", " + b.title); });
    mostrar();
  }
  function mostrar() {
    const id = selecao.id;
    if (id !== "amp") ultimo = id;
    grandes.forEach((g, x) => { g.el.hidden = x !== id; });
    tablado.hidden = id === "amp"; amp.el.hidden = id !== "amp";
    elos.forEach((m, x) => { m.el.classList.toggle("sel", x === id); m.el.firstElementChild.setAttribute("aria-current", String(x === id)); });
    const atual = elos.get(id) && elos.get(id).el;
    if (atual) fila.scrollLeft = atual.offsetLeft - fila.offsetLeft - (fila.clientWidth - atual.offsetWidth) / 2;      // na tela estreita, a cadeia anda até ele
  }
  c.aoRemover(() => elos.forEach(m => m.remover()));
  const listar = () => { completar(); c.$("grupos").innerHTML = opcoes(); montar(); };
  c.quando(nosPlugins, listar); c.observar("pedais.inativos", listar);
  c.ouvir(c.$("maisPedais"), "click", () => ir("pedais", "catalogo"));
  c.observar("cadeia", montar); c.quando(naSelecao, mostrar);
  c.ouvir(c.$("grupos"), "click", e => { const b = e.target.closest("[data-pedal]"); if (b) temPedal(b.dataset.pedal) ? selecionar(b.dataset.pedal) : adicionar(b.dataset.pedal); });
  c.ouvir(c.$("pedalRestaurar"), "click", () => restaurar(selecao.id));
  c.ouvir(c.$("pedalTirar"), "click", () => tirar(selecao.id));
  return c;
}
