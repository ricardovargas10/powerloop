// Aviso no rodapé, com ou sem Desfazer.
import { componente } from "./componente.js";
import { nosAvisos } from "../estado/janelas.js";
import { T } from "../aparencia/textos.js";

const HTML = `<div class="toast" data-e="toast" role="status" hidden><span data-e="toastMsg"></span><button data-e="toastBtn">${T.geral.desfazer}</button></div>`;

export function aviso() {
  const c = componente(HTML), botao = c.$("toastBtn");
  let relogio = null, desfazer = null, aoSumir = null;
  const encerrar = () => { const f = aoSumir; aoSumir = desfazer = null; if (f) f(); };
  c.quando(nosAvisos, (texto, voltar, sumir, nome) => {
    encerrar();                                              // o aviso anterior deixa de poder ser desfeito
    c.$("toastMsg").textContent = texto; botao.textContent = nome || T.geral.desfazer;
    desfazer = voltar || null; aoSumir = sumir || null;
    c.el.classList.toggle("sem-botao", !voltar); c.el.hidden = false;
    clearTimeout(relogio);
    relogio = setTimeout(() => { c.el.hidden = true; encerrar(); }, voltar ? 7000 : 3500);
  });
  c.ouvir(botao, "click", () => {
    const f = desfazer;
    c.el.hidden = true; aoSumir = desfazer = null; clearTimeout(relogio);
    if (f) f();
  });
  return c;
}
