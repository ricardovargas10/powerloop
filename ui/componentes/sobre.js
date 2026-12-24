// Ajustes, Sobre: versão, backup, diagnóstico e licenças. A linha do diagnóstico também fica na Ajuda.
import { componente } from "./componente.js";
import { ajuste } from "./ajuste.js";
import { noLugar } from "./linha.js";
import { programa, noPrograma } from "../estado/programa.js";
import { backup, noBackup, exportarBackup, abrirBackup, restaurarBackup, desistirDoBackup, salvarDiagnostico } from "../estado/backup.js";
import { abrir } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const B = T.backup, D = T.diagnostico, L = T.licencas;
export const linhaDoDiagnostico = ajuste(D.nome, `<button class="bt" data-e="salvarDiagnostico">${D.salvar}</button>`, { detalhe: D.detalhe, curto: true });
export const ligarDiagnostico = c => c.ouvir(c.$("salvarDiagnostico"), "click", salvarDiagnostico);

const html = () => `
<div>
  ${ajuste(`<span data-e="versao"></span>`, "", { curto: true })}
  ${ajuste(B.nome, `<div class="linha"><button class="bt" data-e="exportarBackup">${T.geral.exportar}</button><button class="bt" data-e="restaurarBackup">${B.botaoRestaurar}</button></div>`, { e: "subBackup", curto: true })}
  ${linhaDoDiagnostico}
  ${ajuste(L.nome, `<button class="bt" data-e="verLicencas">${L.ver}</button>`, { detalhe: L.detalhe, curto: true })}
</div>`;

export function sobre() {
  const c = componente(html()), linha = c.$("subBackup").closest(".ajuste"), pergunta = noLugar(linha), versao = () => { c.$("versao").textContent = T.ajustes.versao(programa.versao); };
  const detalhe = c.$("subBackup"), botoes = [c.$("exportarBackup"), c.$("restaurarBackup")];
  function mostrar() {
    const { fazendo, andou, aberto } = backup;
    detalhe.textContent = fazendo ? B[fazendo === "exportar" ? "exportando" : "restaurando"](Math.round(andou * 100)) : B.detalhe;
    botoes.forEach(b => { b.disabled = !!fazendo; });
    const perguntava = linha.classList.contains("perguntando"); linha.classList.toggle("perguntando", !!aberto);
    if (aberto) pergunta.confirmar(B.confirmar(aberto), B.botaoRestaurar, restaurarBackup, desistirDoBackup);
    else if (perguntava) pergunta.voltar();
  }
  c.quando(noPrograma, versao); c.quando(noBackup, mostrar);
  c.ouvir(botoes[0], "click", exportarBackup); c.ouvir(botoes[1], "click", abrirBackup);
  c.ouvir(c.$("verLicencas"), "click", () => abrir("licencas"));
  ligarDiagnostico(c);
  versao(); mostrar();
  return c;
}
