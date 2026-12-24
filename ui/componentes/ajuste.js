// Uma linha dos Ajustes: o nome, o detalhe e o controle ao lado. curto: o controle ocupa só o espaço dele.
import { campoLista } from "./lista.js";

export const ajuste = (nome, controle, { detalhe = "", e = "", curto } = {}) => `<div class="ajuste${curto ? " curto" : ""}"><div><p class="t3">${nome}</p><p class="xs"${e ? ` data-e="${e}"` : ""}>${detalhe}</p></div>${controle}</div>`;
export const campo = (e, rotulo) => campoLista({ e, rotulo, classes: "dd-campo", botao: "campo" });
