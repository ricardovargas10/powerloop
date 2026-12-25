// Mapa de atalhos: a tecla no app e a global de cada ação.
import { componente, elemento, esc } from "./componente.js";
import { nav, naNavegacao } from "../estado/navegacao.js";
import { ACOES, atalhos, nosAtalhos, nomeDaTecla, esperarTecla, cancelarEspera, restaurarPadrao } from "../estado/atalhos.js";
import { naLista } from "../estado/plugins.js";
import { T } from "../aparencia/textos.js";

const A = T.atalhos;

export function mapaDeAtalhos() {
  const c = componente(`<div class="mapa"><div class="m-new"><p class="s" data-e="keysHint"></p><button class="bt" data-e="keysReset">${A.restaurar}</button></div><div class="m-keys" data-e="keyList"></div></div>`), caixa = c.$("keyList");
  function desenhar() {
    c.$("keysHint").textContent = atalhos.esperando ? A.dicaTecla : A.dica;
    caixa.innerHTML = A.colunas.map(x => `<span class="m-col">${x}</span>`).join("");
    ACOES.filter(a => !a.id || !a.id.startsWith("pedal.") || naLista(a.id.slice(6))).forEach(a => {
      if (a.grupo) { caixa.insertAdjacentHTML("beforeend", `<h2 class="grupo">${a.grupo}</h2>`); return; }
      const l = elemento(`<div class="m-key"><span>${esc(a.nome)}</span><button class="bt" data-tipo="local"></button><button class="bt" data-tipo="global"></button></div>`);
      l.querySelectorAll("button").forEach(b => {
        const tipo = b.dataset.tipo, t = nomeDaTecla(atalhos[tipo][a.id]), e = atalhos.esperando, esperando = !!e && e.acao === a.id && e.tipo === tipo, recusado = tipo === "global" && !!t && atalhos.recusados.has(a.id);
        b.textContent = esperando ? A.pressione : t || A.nenhum; b.title = recusado ? A.emUso : "";
        b.classList.toggle("esperando", esperando); b.classList.toggle("vazio", !t); b.classList.toggle("falha", recusado);
        b.addEventListener("click", () => esperarTecla(a.id, tipo));
      });
      caixa.appendChild(l);
    });
  }
  c.quando(nosAtalhos, desenhar); c.observar("pedais.inativos", desenhar);
  c.quando(naNavegacao, () => { if (nav.pagina !== "ajustes" || nav.secoes.ajustes !== "atalhos") cancelarEspera(); });
  c.ouvir(c.$("keysReset"), "click", restaurarPadrao);
  desenhar();
  return c;
}
