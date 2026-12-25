// Ajuda: guia, solução de problemas e suporte. Os assuntos ficam em textos.js; cada um pode levar à página de que fala.
import { componente } from "./componente.js";
import { topico } from "./topico.js";
import { ajuste } from "./ajuste.js";
import { campoDeBusca, ligarBusca, vazio } from "./linha.js";
import { linhaDoDiagnostico, ligarDiagnostico } from "./sobre.js";
import { ir } from "../estado/navegacao.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const H = T.ajuda, GRUPOS = ["guia", "problemas"];
const html = () => `
<div class="pilha">
  ${campoDeBusca("ajudaBusca", H.buscar)}
  <div class="colunas ajuda">${GRUPOS.map(g => `<section class="caixa" data-grupo-ajuda="${g}"><h2 class="t2">${H.grupos[g]}</h2></section>`).join("")}</div>
  <div data-e="ajudaNada" hidden>${vazio(H.nada, H.limpar)}</div>
  <section class="caixa">
    ${ajuste(H.configuracao, `<button class="bt" data-e="abrirInicio">${H.iniciar}</button>`, { detalhe: H.subConfiguracao, curto: true })}
    ${ajuste(T.ajustes.secoes.atalhos, `<button class="bt" data-e="abrirAtalhos">${T.geral.abrir}</button>`, { detalhe: H.subAtalhos, curto: true })}
    ${ajuste(T.feedback.titulo, `<button class="bt" data-e="abrirFeedback">${T.geral.abrir}</button>`, { detalhe: T.feedback.detalhe, curto: true })}
    ${linhaDoDiagnostico}
  </section>
</div>`;
const corpo = ({ passos, vai, abre, botao }) => `<ol class="passos">${passos.map(p => `<li>${p}</li>`).join("")}</ol>${botao ? `<button class="bt" ${abre ? `data-abre="${abre}"` : `data-vai="${vai}"`}>${botao}</button>` : ""}`;

export function ajuda() {
  const c = componente(html()), assuntos = [];
  GRUPOS.forEach(g => H.assuntos[g].forEach(a => {
    const t = topico(a.titulo, corpo(a)), b = t.el.querySelector("[data-vai], [data-abre]");
    if (b) c.ouvir(b, "click", () => b.dataset.abre ? abrir(b.dataset.abre) : ir(...b.dataset.vai.split(":")));
    c.el.querySelector(`[data-grupo-ajuda="${g}"]`).append(c.usar(t));
    assuntos.push([t, a, g]);
  }));
  const busca = ligarBusca(c, "ajudaBusca", mostrar);
  function mostrar() {
    const acha = assuntos.filter(([, a]) => busca.acha(a.titulo, ...a.passos));
    assuntos.forEach(([t, a, g]) => { t.el.hidden = !acha.some(x => x[1] === a); });
    c.el.querySelectorAll("[data-grupo-ajuda]").forEach(s => { s.hidden = !acha.some(x => x[2] === s.dataset.grupoAjuda); });
    c.$("ajudaNada").hidden = acha.length > 0;
  }
  c.ouvir(c.$("ajudaNada").querySelector("button"), "click", busca.limpar);
  c.ouvir(c.$("abrirInicio"), "click", () => abrir("inicio")); c.ouvir(c.$("abrirAtalhos"), "click", () => ir("ajustes", "atalhos"));
  c.ouvir(c.$("abrirFeedback"), "click", () => abrir("feedback"));
  ligarDiagnostico(c);
  mostrar();
  return c;
}
