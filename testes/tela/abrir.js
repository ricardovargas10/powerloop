// Para as imagens: vai para a página pedida em abrir=<página>[:seção], ou abre afinador, sincronia, salvar[:preset em uso], corte, instrumento, inicio[:etapa], licencas, restaurar ou assunto, e avisa quando está pronta para a foto.
(() => {
  const op = new URLSearchParams(location.search), [qual, secao] = (op.get("abrir") || "").split(":");
  if (!op.get("parado")) return;
  window.addEventListener("load", async () => {
    while (!MOTOR.pronto) await new Promise(r => setTimeout(r, 10));
    const E = nome => document.querySelector(`[data-e="${nome}"]`), { ir } = await import("/estado/navegacao.js");
    const inicio = E("inicio"); if (qual && qual !== "inicio" && !inicio.hidden) inicio.querySelector('[data-e="fechar"]').click();      // salvos=novo abre a configuração inicial
    if (qual === "afinador") { E("btnAfinador").click(); MOTOR.emitir("afinador", { ok: true, nota: 9, oitava: 2, cents: -12, freq: 109.2 }); }
    else if (qual === "sincronia") { ir("ajustes", "desempenho"); E("abrirSincronia").click(); MOTOR.emitir("sincronia", MOTOR.sincronia({ guitarra: { ajuste: 131.6, total: 151.6, medido: 1, aparelho: true }, microfone: { ajuste: 0, total: 71, medido: -1, aparelho: true } })); }
    else if (qual === "inicio") { E("abrirInicio").click(); for (let i = 1; i < +secao; i++) E("continuar").click(); MOTOR.emitir("nivel", { guitarra: .2, voz: .1, saida: 0 }); }
    else if (qual === "salvar") { ir("palco"); if (secao) { document.querySelectorAll("#timbres .preset, [data-e=timbres] .preset")[+secao].click(); (await import("/estado/estado.js")).mudar("rev.mix", 80); } E("presetSalvar").click(); E("toast").hidden = true; }
    else if (qual === "feedback") E("abrirFeedback").click();
    else if (qual === "menu") E("abrirMenu").click();
    else if (qual === "licencas") { ir("ajustes", "sobre"); E("verLicencas").click(); await new Promise(r => setTimeout(r, 200)); E("licencasLista").querySelector(".topico-nome").click(); }
    else if (qual === "restaurar") { ir("ajustes", "sobre"); MOTOR.emitir("backupAberto", { nome: "x", criado: 1766000000000, presets: 12, loops: 34 }); }
    else if (qual === "assunto") { ir("ajuda"); document.querySelector(".ajuda .topico-nome").click(); }
    else if (qual === "exportar") { ir("loops"); E("loopExportar").querySelector(".dd-btn").click(); }
    else if (qual === "fechado") { ir("loops"); (await import("/estado/salvos.js")).loops.alterado = false; E("btnFechar").click(); if (!E("salvarLoop").hidden) E("loopNao").click(); }
    else if (qual === "corte") { ir("loops"); document.querySelector(".track .b-cut").click(); document.querySelector(".track .b-aparar").click(); }
    else if (qual === "instrumento") E("ddInst").querySelector(".dd-btn").click();
    else if (qual === "timbre") { ir("timbre"); if (secao) (secao === "amp" ? E("abrirAmp") : document.querySelector(`[data-pedal="${secao}"]`)).click(); }
    else if (qual === "pedais" && secao === "catalogo") { ir("pedais", "catalogo"); for (let i = 0; i < 300 && !document.querySelector("[data-plugin]"); i++) await new Promise(r => setTimeout(r, 10)); }
    else if (qual) ir(qual, secao);
    if (document.activeElement) document.activeElement.blur();
    await document.fonts.ready; await new Promise(r => setTimeout(r, 400));
    requestAnimationFrame(() => requestAnimationFrame(() => parent.postMessage("pronta", "*")));
  });
})();
