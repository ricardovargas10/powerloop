// Entrada do instrumento, microfone e saída: o campo, o aparelho em uso e o nível. Os mesmos nos Ajustes e na configuração inicial.
import { componente } from "./componente.js";
import { lista } from "./lista.js";
import { medidor } from "./medidor.js";
import { icone } from "./icones.js";
import { ajuste, campo } from "./ajuste.js";
import { aparelhos as ap, nosAparelhos, nosNiveis, nomeCurto, partesDoNome, escolherGuitarra, escolherMicrofone, escolherSaida } from "../estado/aparelhos.js";
import { cmd } from "../estado/ponte.js";
import { T } from "../aparencia/textos.js";

const A = T.ajustes, S = T.inicio.sinal;
export const nomes = (l, escolhido) => l.map(n => ({ valor: n, titulo: nomeCurto(n), escolhida: n === escolhido }));
const windows = () => (ap.saidaEscolha || "windows") === "windows";
const entrada = (escolha, detectado, automatica, nenhuma, falta) => ({
  rotulo: () => ap[escolha] === "" ? nenhuma : ap[escolha] === "auto" ? automatica : nomeCurto(ap[escolha]),
  opcoes: () => [{ valor: "auto", titulo: automatica, escolhida: ap[escolha] === "auto" }, ...nomes(ap.entradas, ap[escolha]), { valor: "", titulo: nenhuma, escolhida: ap[escolha] === "" }],
  detalhe: () => ap[escolha] !== "auto" ? "" : ap[detectado] ? nomeCurto(ap[detectado]) : falta,
  falta: () => ap[escolha] === "" ? A.situacao.semEntrada : ap[escolha] === "auto" && !ap[detectado] ? falta : ""
});
const QUAIS = {
  guitarra: { nome: A.entrada, campo: "ddGuitarra", sub: "subGuitarra", nivel: "guitarra", escolher: escolherGuitarra, ...entrada("guitarraEscolha", "guitarraDetectada", A.automatica, A.nenhuma, A.semInstrumento) },
  voz: { nome: A.microfone, campo: "ddVoz", sub: "subVoz", nivel: "voz", escolher: escolherMicrofone, ...entrada("vozEscolha", "vozDetectada", A.automatico, A.nenhum, A.semMicrofone) },
  saida: { nome: A.saida, campo: "ddSaida", sub: "subSaida", nivel: "saida", escolher: escolherSaida, rotulo: () => windows() ? A.padraoDoSistema : nomeCurto(ap.saidaEscolha),
    opcoes: () => [{ valor: "windows", titulo: A.padraoDoSistema, escolhida: windows() }, ...nomes(ap.saidas, ap.saidaEscolha)], detalhe: () => windows() ? partesDoNome(ap.saidaWindows || ap.saida || "")[0] : "" }
};

export const campoDoAparelho = qual => campo(QUAIS[qual].campo, QUAIS[qual].nome);
export function ligarCampoDoAparelho(c, qual) {
  const q = QUAIS[qual];
  c.aoRemover(lista(c.$(q.campo), { sinais: [nosAparelhos], escolher: o => q.escolher(o.valor), rotulo: q.rotulo, opcoes: q.opcoes }).remover);
}
// a linha dos Ajustes, com o aparelho em uso e o medidor
export const linhaDoAparelho = qual => ajuste(QUAIS[qual].nome, campoDoAparelho(qual), { e: QUAIS[qual].sub });
export function ligarLinhaDoAparelho(c, qual) {
  const q = QUAIS[qual], mostrar = () => { c.$(q.sub).textContent = q.detalhe(); };
  ligarCampoDoAparelho(c, qual);
  c.$(q.sub).after(c.usar(medidor(q.nivel)));
  c.quando(nosAparelhos, mostrar);
  mostrar();
}

// teste de saída: esquerdo, depois direito
export const linhaDoTeste = ajuste(A.testar, `<button class="bt" data-e="testarSaida">${icone("tocar")}<span>${A.reproduzirTeste}</span></button>`, { detalhe: A.subTestar, curto: true });
export function ligarTeste(c) {
  const b = c.$("testarSaida");
  c.ouvir(b, "click", () => {
    cmd("saida.teste"); b.disabled = true; b.lastElementChild.textContent = A.reproduzindo;
    setTimeout(() => { b.disabled = false; b.lastElementChild.textContent = A.reproduzirTeste; }, 1500);
  });
}

// quadro com o nível de uma entrada: "guitarra" ou "voz". Sem aparelho, diz o que falta
export function sinalDeEntrada(qual) {
  const c = componente(`<div class="sinal-entrada"><div class="linha entre"><span class="t3"></span><span class="s num"></span></div></div>`), [estado, leitura] = c.el.firstElementChild.children;
  const nome = document.createElement("p"); nome.className = "xs corta";        // com a escolha automática, o aparelho em uso
  c.el.append(c.usar(medidor(qual)), nome);
  let pico = 0, quando = -9999;
  function mostrar() {
    const db = pico > 0 ? 20 * Math.log10(pico) : -100, falta = QUAIS[qual].falta(), tem = !falta && db > -40;
    estado.textContent = falta || (tem ? db > -1 ? S.alto : S.detectado : S.aguardando);
    leitura.textContent = tem ? S.db(Math.min(0, Math.round(db))) : "";
    c.el.classList.toggle("tem", tem); nome.textContent = falta ? "" : tem && db > -1 ? S.reduza : QUAIS[qual].detalhe();
  }
  // o maior nível do último segundo
  c.quando(nosNiveis, d => { const v = d[qual] || 0, agora = performance.now(); if (v >= pico || agora - quando > 1000) { pico = v; quando = agora; mostrar(); } });
  c.quando(nosAparelhos, mostrar);
  mostrar();
  return c;
}
