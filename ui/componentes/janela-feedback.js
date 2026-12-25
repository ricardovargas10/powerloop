// Enviar feedback: problema ou sugestão. Vai direto para o formulário do PowerLoop; se não enviar, o texto continua aqui.
import { janela, topoDaJanela } from "./janela.js";
import { pressionado } from "./controles.js";
import { fechar } from "../estado/janelas.js";
import { enviarFeedback, feedback, noFeedback, TIPOS } from "../estado/feedback.js";
import { T } from "../aparencia/textos.js";

const F = T.feedback;
const html = () => `
${topoDaJanela(F.titulo)}
<div class="seg" data-e="feedbackTipo">${TIPOS.map(t => `<button data-tipo-de-feedback="${t}">${F.tipos[t]}</button>`).join("")}</div>
<textarea class="escreve" data-e="feedbackTexto" rows="6" maxlength="3000" aria-label="${F.titulo}"></textarea>
<div class="ajuste curto"><div><p class="t3">${F.dados}</p><p class="xs">${F.subDados}</p></div><button class="chave on" role="switch" aria-checked="true" data-e="feedbackDados" aria-label="${F.dados}"></button></div>
<div class="linha entre fb-pe"><p class="xs">${F.nota}</p><button class="bt forte" data-e="feedbackEnviar">${F.enviar}</button></div>`;

export function janelaFeedback() {
  const c = janela({ nome: "feedback", rotulo: F.titulo, classes: "fb-box", html: html() }), texto = c.$("feedbackTexto"), dados = c.$("feedbackDados"), enviar = c.$("feedbackEnviar");
  const tipos = [...c.$("feedbackTipo").children];
  let tipo = TIPOS[0];
  function escolher(t) { tipo = t; tipos.forEach(b => pressionado(b, b.dataset.tipoDeFeedback === t)); texto.placeholder = F.exemplos[t]; }
  const conferir = () => { enviar.disabled = feedback.enviando || !texto.value.trim(); enviar.textContent = feedback.enviando ? F.enviando : F.enviar; };
  tipos.forEach(b => c.ouvir(b, "click", () => { escolher(b.dataset.tipoDeFeedback); texto.focus(); }));
  c.ouvir(texto, "input", conferir);
  c.ouvir(dados, "click", () => { const on = dados.classList.toggle("on"); dados.setAttribute("aria-checked", String(on)); });
  c.ouvir(enviar, "click", () => { enviarFeedback(tipo, texto.value.trim(), dados.classList.contains("on")); });
  c.quando(noFeedback, ok => { if (ok) { texto.value = ""; if (!c.el.hidden) fechar(); } conferir(); });
  c.aoMostrar((aberta, estava) => { if (aberta && !estava) { conferir(); texto.focus(); } });
  escolher(tipo); conferir();
  return c;
}
