// Para as imagens: vai para a página pedida em abrir=<página>[:seção], ou abre afinador, sincronia, corte ou instrumento, e avisa quando está pronta para a foto.
(() => {
  const op = new URLSearchParams(location.search), [qual, secao] = (op.get("abrir") || "").split(":");
  if (!op.get("parado")) return;
  window.addEventListener("load", async () => {
    while (!MOTOR.pronto) await new Promise(r => setTimeout(r, 10));
    const E = nome => document.querySelector(`[data-e="${nome}"]`), { ir } = await import("/estado/navegacao.js");
    if (qual === "afinador") { E("btnAfinador").click(); MOTOR.emitir("afinador", { ok: true, nota: 9, oitava: 2, cents: -12, freq: 109.2 }); }
    else if (qual === "sincronia") { ir("ajustes", "desempenho"); E("abrirSincronia").click(); MOTOR.emitir("sincronia", MOTOR.sincronia({ guitarra: { ajuste: 131.6, total: 151.6, medido: 1, aparelho: true }, microfone: { ajuste: 0, total: 71, medido: -1, aparelho: true } })); }
    else if (qual === "exportar") { ir("loops"); E("loopExportar").querySelector(".dd-btn").click(); }
    else if (qual === "corte") { ir("loops"); document.querySelector(".track .b-cut").click(); document.querySelector(".track .b-aparar").click(); }
    else if (qual === "instrumento") E("ddInst").querySelector(".dd-btn").click();
    else if (qual === "timbre") { ir("timbre"); if (secao) (secao === "amp" ? document.querySelector(".elo-amp") : document.querySelector(`[data-pedal="${secao}"]`)).click(); }
    else if (qual) ir(qual, secao);
    if (document.activeElement) document.activeElement.blur();
    await document.fonts.ready; await new Promise(r => setTimeout(r, 400));
    requestAnimationFrame(() => requestAnimationFrame(() => parent.postMessage("pronta", "*")));
  });
})();
