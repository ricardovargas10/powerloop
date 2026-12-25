// Configuração inicial em 3 etapas: instrumento, saída e microfone. Abre na primeira vez e pela Ajuda.
import { janela } from "./janela.js";
import { ligarGrupos } from "./componente.js";
import { opcoes, regua, ligarReguas } from "./controles.js";
import { campoDoAparelho, ligarCampoDoAparelho, linhaDoTeste, ligarTeste, sinalDeEntrada } from "./aparelho.js";
import { ler, mudar } from "../estado/estado.js";
import { INSTRUMENTOS } from "../estado/parametros.js";
import { fechar, avisar } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const I = T.inicio, ETAPAS = Object.keys(I.etapas);
const html = () => `
<p class="xs" data-e="etapa"></p>
<h2 class="t1" data-e="etapaNome"></h2>
<p class="s" data-e="etapaTexto"></p>
<div class="in-corpo">
  <div data-etapa="instrumento">${opcoes("instrumento", INSTRUMENTOS.slice(0, 3))}<div data-entrada="guitarra">${campoDoAparelho("guitarra")}<p class="xs">${I.ligacao}</p>${regua("geral.ganho", T.ajustes.ganho)}</div><div data-entrada="voz">${campoDoAparelho("voz")}</div></div>
  <div data-etapa="saida">${campoDoAparelho("saida")}${linhaDoTeste}${regua("geral.volume", T.ajustes.master)}</div>
  <div data-etapa="microfone"><div data-entrada="mic">${campoDoAparelho("voz")}</div></div>
</div>
<div class="linha entre"><button class="bt liso" data-e="fechar">${I.depois}</button><button class="bt liso" data-e="voltar">${I.voltar}</button><button class="bt forte" data-e="continuar"></button></div>`;

export function janelaInicio() {
  const c = janela({ nome: "inicio", rotulo: I.titulo, classes: "in-box", html: html(), fixa: true });
  let etapa = 0;
  const lugares = [...c.el.querySelectorAll("[data-entrada]")];
  // cada lugar é uma peça à parte: o microfone aparece em duas etapas
  lugares.forEach(el => { const qual = el.dataset.entrada === "guitarra" ? "guitarra" : "voz"; ligarCampoDoAparelho({ ...c, $: nome => el.querySelector(`[data-e="${nome}"]`) }, qual); el.append(c.usar(sinalDeEntrada(qual))); });
  ligarCampoDoAparelho(c, "saida"); ligarTeste(c); ligarReguas(c); ligarGrupos(c);
  c.observar("instrumento", () => { const violao = ler("instrumento") === 2; lugares[0].hidden = violao; lugares[1].hidden = !violao; });      // o violão entra pelo microfone

  function mostrar() {
    const id = ETAPAS[etapa], ultima = etapa === ETAPAS.length - 1;
    c.$("etapa").textContent = I.etapa(etapa + 1, ETAPAS.length); [c.$("etapaNome").textContent, c.$("etapaTexto").textContent] = I.etapas[id];
    c.el.querySelectorAll("[data-etapa]").forEach(el => { el.hidden = el.dataset.etapa !== id; });
    c.$("fechar").hidden = etapa > 0; c.$("voltar").hidden = etapa === 0; c.$("continuar").textContent = ultima ? I.concluir : I.continuar;
  }
  const irPara = n => { etapa = n; mostrar(); c.$("continuar").focus(); };
  c.ouvir(c.$("voltar"), "click", () => irPara(etapa - 1));
  c.ouvir(c.$("continuar"), "click", () => { if (etapa < ETAPAS.length - 1) return irPara(etapa + 1); const texto = ler("geral.configurado") ? I.concluida : I.primeira; fechar(); avisar(texto); });
  c.aoMostrar((aberta, estava) => { if (aberta && !estava) irPara(0); else if (!aberta && estava) mudar("geral.configurado", 1); });
  mostrar();
  return c;
}
