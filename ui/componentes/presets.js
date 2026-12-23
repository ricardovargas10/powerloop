// Presets: carregar, substituir, ordenar, renomear, excluir e salvar o som atual.
import { componente } from "./componente.js";
import { linha, listaVazia, campoNovo, ligarCampo } from "./linha.js";
import { icone } from "./icones.js";
import { predefinicoes, nasPredefinicoes, usar, salvarSom, atualizarSom, moverSom, renomearSom, excluirSom } from "../estado/salvos.js";
import { nav, naNavegacao } from "../estado/navegacao.js";
import { nosAtalhos, teclaDe } from "../estado/atalhos.js";
import { T } from "../aparencia/textos.js";

const P = T.presets, G = T.geral;

export function presets() {
  const c = componente(`<div class="lista-de-presets">${campoNovo("presetName", P.exemplo, "presetAdd", P.salvar)}<div class="m-list" data-e="presetList"></div></div>`), caixa = c.$("presetList");
  function desenhar() {
    const { lista, emUso } = predefinicoes;
    caixa.innerHTML = lista.length ? "" : listaVazia(P.listaVazia);
    lista.forEach((p, i) => {
      const t = i < 4 ? teclaDe("som" + (i + 1)) : "", on = i === emUso;
      const l = linha({ nome: p.nome, detalhe: [on ? P.emUso : "", t || P.semAtalho].filter(Boolean).join(" · "), marcada: on, botoes: [["usar", P.usar, on ? "" : "forte"], ["atualizar", P.atualizar, "", P.dicaAtualizar],
        ["subir", icone("subir"), "q", P.subir, i === 0], ["descer", icone("descer"), "q", P.descer, i === lista.length - 1], ["renomear", G.renomear], ["excluir", G.excluir, "perigo"]] });
      l.ao("usar", () => usar(i)); l.ao("subir", () => moverSom(i, -1)); l.ao("descer", () => moverSom(i, 1));
      l.ao("atualizar", () => l.confirmar(P.trocar(p.nome), G.substituir, () => atualizarSom(i)));
      l.ao("renomear", () => l.renomear(p.nome, v => renomearSom(i, v)));
      l.ao("excluir", () => l.confirmar(P.excluir(p.nome), G.excluir, () => excluirSom(i)));
      caixa.appendChild(l.el);
    });
  }
  c.quando(nasPredefinicoes, desenhar); c.quando(nosAtalhos, desenhar);
  c.quando(naNavegacao, () => { if (nav.pagina === "presets" && nav.digitar) setTimeout(() => c.$("presetName").focus()); });
  ligarCampo(c, "presetName", "presetAdd", () => { const campo = c.$("presetName"); salvarSom(campo.value); campo.value = ""; campo.blur(); });
  desenhar();
  return c;
}
