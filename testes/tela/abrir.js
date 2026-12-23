// Para as imagens: deixa aberta a janela pedida em abrir=<aba, afinador ou corte> e avisa quando está pronta para a foto.
(() => {
  const op = new URLSearchParams(location.search), qual = op.get("abrir");
  if (!op.get("parado")) return;
  window.addEventListener("load", async () => {
    while (!MOTOR.pronto) await new Promise(r => setTimeout(r, 10));
    const clica = s => document.querySelector(s.replace(/#([A-Za-z]+)/g, '[data-e="$1"]')).click();
    if (qual === "afinador") { clica("#btnAfinador"); MOTOR.emitir("afinador", { ok: true, nota: 9, oitava: 2, cents: -12, freq: 109.2 }); }
    else if (qual === "sincronia") { clica("#ddAtraso .dd-btn"); [...document.querySelectorAll("[data-e=ddAtraso] .dd-opt")].pop().click(); MOTOR.emitir("sincronia", MOTOR.sincronia({ guitarra: { ajuste: 131.6, total: 151.6, medido: 1, aparelho: true }, microfone: { ajuste: 0, total: 71, medido: -1, aparelho: true } })); }
    else if (qual === "corte") clica("#tracks .track .b-cut");
    else if (qual) clica(`#menuPanel [data-tab="${qual}"]`);
    if (document.activeElement) document.activeElement.blur();
    await document.fonts.ready; await new Promise(r => setTimeout(r, 400));
    requestAnimationFrame(() => requestAnimationFrame(() => parent.postMessage("pronta", "*")));
  });
})();
