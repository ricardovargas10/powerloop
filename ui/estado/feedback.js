// Problemas e sugestões de quem usa. O programa (C++) envia para o formulário do PowerLoop; a pessoa não precisa de conta nem de navegador.
import { cmd, ouvir } from "./ponte.js";
import { aparelhos, latencia, situacao } from "./aparelhos.js";
import { programa } from "./programa.js";
import { avisar } from "./janelas.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

export const TIPOS = ["problema", "sugestao"];
export const feedback = { enviando: false };
export const noFeedback = sinal();                           // (enviou): true ou false quando termina; sem valor quando começa

// só o que ajuda a entender um problema de som: nenhum nome de aparelho, de pasta ou da pessoa
const dadosTecnicos = () => [`PowerLoop ${programa.versao}`, `Driver: ${aparelhos.tipo}`, `Buffer: ${aparelhos.buffer} / ${aparelhos.taxa} Hz`, `Latência: ${latencia().texto}`, `CPU: ${Math.round((situacao.cpu || 0) * 100)}%`, `Falhas de áudio: ${situacao.falhas || 0}`].join("\n");

export function enviarFeedback(tipo, texto, comDados) {
  if (feedback.enviando || !texto) return;
  feedback.enviando = true; noFeedback.avisa();
  cmd("feedback.enviar", { tipo: T.feedback.tipos[tipo], mensagem: texto.slice(0, 3000), dados: comDados ? dadosTecnicos() : `PowerLoop ${programa.versao}` });
}
ouvir("feedbackEnviado", ok => {
  feedback.enviando = false; noFeedback.avisa(!!ok);
  avisar(ok ? T.feedback.enviado : T.feedback.falhou);
});
