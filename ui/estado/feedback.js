// Problemas e sugestões de quem usa. O destino é a página de relatos do projeto; o programa (C++) abre o endereço no navegador da pessoa.
import { cmd } from "./ponte.js";
import { aparelhos, latencia, situacao } from "./aparelhos.js";
import { programa } from "./programa.js";
import { avisar } from "./janelas.js";
import { T } from "../aparencia/textos.js";

export const TIPOS = ["problema", "sugestao"];
const DESTINO = "https://github.com/ricardovargas10/powerloop/issues/new", ETIQUETA = { problema: "bug", sugestao: "enhancement" };

// só o que ajuda a entender um problema de som: nenhum nome de aparelho, de pasta ou da pessoa
const dadosTecnicos = () => [`PowerLoop ${programa.versao}`, `Driver: ${aparelhos.tipo}`, `Buffer: ${aparelhos.buffer} / ${aparelhos.taxa} Hz`, `Latência: ${latencia().texto}`, `CPU: ${Math.round((situacao.cpu || 0) * 100)}%`, `Falhas de áudio: ${situacao.falhas || 0}`].join("\n");

export function enviarFeedback(tipo, texto, comDados) {
  const primeira = texto.split("\n")[0], titulo = `${T.feedback.tipos[tipo]}: ${primeira.length > 70 ? primeira.slice(0, 70) + "…" : primeira}`;
  const corpo = texto.slice(0, 3000) + (comDados ? "\n\n---\n" + dadosTecnicos() : "");
  cmd("link.abrir", `${DESTINO}?${new URLSearchParams({ title: titulo, body: corpo, labels: ETIQUETA[tipo] })}`);
  avisar(T.feedback.aberto);
}
