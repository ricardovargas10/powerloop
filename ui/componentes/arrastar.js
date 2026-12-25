// Arrastar com o mouse, a caneta ou o dedo. Segue só o ponteiro que começou: outro dedo no mesmo lugar não atrapalha.
// comecar(e) devolve { mover(e), soltar(e, concluido) } ou nada, se o gesto não interessa. concluido é falso quando a rolagem da página toma o gesto.
export function arrastavel(el, comecar) {
  let dedo = null, gesto = null;
  const mover = e => { if (e.pointerId === dedo) gesto.mover(e); };
  const fim = e => {
    if (e.pointerId !== dedo) return;
    const g = gesto;
    dedo = gesto = null; ouvir("removeEventListener");
    if (g.soltar) g.soltar(e, e.type === "pointerup");
  };
  const ouvir = acao => { el[acao]("pointermove", mover); el[acao]("pointerup", fim); el[acao]("pointercancel", fim); };
  const inicio = e => {
    if (dedo !== null || e.button !== 0) return;
    const g = comecar(e), campo = document.activeElement;
    if (!g) return;
    if (campo && campo.matches("input:not([type=range])")) campo.blur();      // sai do nome que estava sendo escrito: as teclas voltam a ser atalhos
    dedo = e.pointerId; gesto = g; el.setPointerCapture(dedo); ouvir("addEventListener");
  };
  el.addEventListener("pointerdown", inicio);
  return () => { el.removeEventListener("pointerdown", inicio); ouvir("removeEventListener"); };
}
