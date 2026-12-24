// Guardar e ler textos no computador da pessoa (dados\<chave>.json) e em arquivos que ela escolhe.
import { cmd, ouvir } from "./ponte.js";

export const VERSAO = 1;
export const guardar = (chave, dado) => cmd("dados.salvar", { chave, valor: JSON.stringify(dado) });
export const abrirTexto = t => { try { return t ? JSON.parse(t) : undefined; } catch (e) { return undefined; } };
export const casa = v => Math.round(v * 10) / 10;

// janelas de salvar e abrir do Windows. O conteúdo volta para quem pediu, pelo nome em "para"
const esperam = {};
export const salvarArquivo = (titulo, nome, extensao, texto) => cmd("arquivo.salvar", { titulo, nome, extensao, texto });
export function abrirArquivos(titulo, extensao, para, receber) { esperam[para] = receber; cmd("arquivo.abrir", { titulo, extensao, para }); }
ouvir("arquivosAbertos", d => { if (esperam[d.para]) esperam[d.para](d.arquivos || []); });
