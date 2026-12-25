// O programa e o launcher rodam em uma janela do navegador do Windows. Aqui sai o que é do navegador: recarregar, buscar, imprimir,
// salvar a página, zoom, voltar, ferramentas de desenvolvedor e o menu do botão direito, que só aparece onde há texto para copiar.
const SOZINHAS = ["F3", "F5", "F7", "F12", "BrowserBack", "BrowserForward", "BrowserRefresh"], COM_CTRL = "fghjoprsu+-=0", COM_CTRL_E_SHIFT = "ijc";
export function semNavegador(comMenu = "input, pre, .pasta") {
  const barra = e => e.preventDefault();
  addEventListener("keydown", e => {
    const k = e.key.toLowerCase(), ctrl = e.ctrlKey || e.metaKey;
    if (SOZINHAS.includes(e.key) || (ctrl && COM_CTRL.includes(k)) || (ctrl && e.shiftKey && COM_CTRL_E_SHIFT.includes(k)) || (e.altKey && ["arrowleft", "arrowright"].includes(k))) barra(e);
  }, true);
  addEventListener("wheel", e => { if (e.ctrlKey) barra(e); }, { passive: false });
  addEventListener("contextmenu", e => { if (!e.target.closest(comMenu)) barra(e); });
}
