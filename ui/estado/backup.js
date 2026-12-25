// Backup e diagnóstico. O programa (C++) monta e lê os arquivos; aqui fica o andamento e a troca do que está na tela.
import { cmd, ouvir } from "./ponte.js";
import { sinal } from "./sinal.js";
import { avisar } from "./janelas.js";
import { guardarAgora, lerSalvos } from "./salvos.js";
import { marcarRecebidos } from "./predefinicoes.js";
import { lerAtalhos } from "./atalhos.js";
import { lerPlugins } from "./plugins.js";
import { T } from "../aparencia/textos.js";

const B = T.backup;
export const backup = { fazendo: "", andou: 0, aberto: null };       // fazendo: "exportar" ou "restaurar"; aberto: o arquivo escolhido, à espera da confirmação
export const noBackup = sinal();
const muda = x => { Object.assign(backup, x); noBackup.avisa(); };
const hoje = () => new Date().toLocaleDateString("sv");              // 2026-12-24

export function exportarBackup() { guardarAgora(); cmd("backup.exportar", { titulo: B.exportar, nome: "PowerLoop " + hoje() }); }
export const abrirBackup = () => cmd("backup.abrir", { titulo: B.restaurar });
export const desistirDoBackup = () => muda({ aberto: null });
export function restaurarBackup() { muda({ aberto: null }); cmd("backup.restaurar"); }
export const salvarDiagnostico = () => cmd("diagnostico.salvar", { titulo: T.diagnostico.titulo, nome: "PowerLoop diagnóstico " + hoje() });

ouvir("backupAberto", d => muda({ aberto: d }));
ouvir("backupAndamento", d => muda({ fazendo: d.fazendo, andou: d.andou }));
ouvir("backupExportado", nome => avisar(B.exportado(nome)));
// o que o arquivo não traz volta ao padrão: ele substitui tudo
ouvir("dadosRestaurados", d => {
  d = { atalhos: "{}", atalhosGlobais: "{}", predefinicoes: "[]", ...d };
  if (!d.fabrica) d.fabrica = marcarRecebidos();             // backup de antes da 0.4.13: a lista fica como ele guardou, sem os presets de fábrica
  lerPlugins(d.plugins); lerAtalhos(d); lerSalvos(d);
  avisar(B.restaurado);
});
