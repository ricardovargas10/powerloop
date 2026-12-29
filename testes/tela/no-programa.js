// Roda dentro do PowerLoop de verdade (PowerLoop.exe --teste-tela <pasta>), com o motor de som em C++.
// VEZ = 1: muda valores, salva uma pré-definição e abre um loop. VEZ = 2: confere se tudo voltou. VEZ = 3: abre os aparelhos de som.
if (VEZ === 1) window.dispatchEvent(new ErrorEvent("error", { message: "erro de teste", filename: "https://x/teste.js", lineno: 7 }));   // tem que ir para o registro
(async () => {
  const falhas = [], ok = (nome, certo, obs = "") => { if (!certo) falhas.push(nome + (obs !== "" ? ` [${obs}]` : "")); };
  const E = nome => document.querySelector(`[data-e="${nome}"]`), $ = s => document.querySelector(s), $$ = s => [...document.querySelectorAll(s)];
  const ate = async f => { for (let i = 0; i < 80 && !f(); i++) await new Promise(r => setTimeout(r, 50)); return !!f(); };
  const valor = p => $(`.knob[data-p="${p}"] .k-val`).textContent;
  window.addEventListener("error", e => falhas.push("erro: " + e.message));
  try {
    ok("a tela montou", await ate(() => $$(".track").length > 1 && $$(".knob .k-val").length > 38), $$(".knob .k-val").length);
    ok("versão nos Ajustes", /PowerLoop \d+\.\d+/.test(E("versao").textContent), E("versao").textContent); ok("a letra do programa", (await document.fonts.load("16px Geist")).length === 1 && document.fonts.check("16px Geist"));
    const vai = p => $(`.nav [data-ir="${p}"]`).click();
    if (VEZ === 1) {
      ok("atalho antigo convertido", $(".track .b-mute").title === "Mudo (Q)", $(".track .b-mute").title);
      ok("som de fábrica", valor("gate.limite") === "-44 dB", valor("gate.limite"));
      $(".tablado .p-fuzz .pisa").click(); $('[data-pedal="comp"]').click(); E("pedalTirar").click(); E("bpmUp").click(); E("volGeral").value = 35; E("volGeral").dispatchEvent(new Event("input"));
      ok("presets de fábrica", $$('[data-e="presetList"] .cartao').length === 8, $$('[data-e="presetList"] .cartao').length); E("presetSalvar").click(); ok("janela de salvar", !E("salvar").hidden); E("presetName").value = "Do teste"; E("presetName").dispatchEvent(new Event("input")); E("presetAdd").click();
      const avisou = texto => ate(() => texto.test(E("toast").textContent)), menu = $('[data-e="presetList"] .cartao:last-child .mais-acoes'); menu.querySelector(".dd-btn").click(); [...menu.querySelectorAll(".dd-opt")].find(o => o.textContent === "Exportar").click();
      ok("exporta um preset, na janela do Windows", await avisou(/Exportado: Do teste\.powerpreset/), E("toast").textContent); E("presetImportar").click(); ok("importa o mesmo arquivo", await avisou(/"Do teste 2" importado/) && $$('[data-e="presetList"] .cartao').length === 10, E("toast").textContent);
      E("btnSaveLoop").click();
      $('[data-ir="biblioteca"]').click(); ok("lista de loops", await ate(() => $$('[data-e="loopList"] .m-row').length === 5), $$('[data-e="loopList"] .m-row').length);
      $$('[data-e="loopList"] .m-row').find(l => l.textContent.includes("0.2.12 aparado")).querySelector('[data-a="abrir"]').click();
      ok("abriu o loop com 3 faixas e a onda", await ate(() => $$(".track").length === 3 && $$(".track .wave > svg").length === 3), $$(".track .wave > svg").length);
      const exportar = async (qual, aviso) => { E("loopExportar").querySelector(".dd-btn").click(); E("loopExportar").querySelectorAll(".dd-opt")[qual].click(); return ate(() => aviso.test(document.body.textContent)); };
      ok("exporta o loop, na janela do Windows", await exportar(0, /Exportado: 0\.2\.12 aparado\.wav/)); ok("exporta as faixas, na janela do Windows", await exportar(1, /Exportado: 0\.2\.12 aparado(?!\.wav)/));
      ok("abrir um loop leva aos Loops", !$('[data-pagina="loops"]').hidden); E("tTocar").click();
      ok("toca: o marcador anda", await ate(() => E("tTocarTxt").textContent === "Parar" && +E("tracks").style.getPropertyValue("--pos") > 0.02), E("tTocarTxt").textContent); ok("posição no transporte", /\d:\d\d \/ \d:\d\d/.test(E("tPosicao").textContent), E("tPosicao").textContent);
      E("tTocar").click(); E("tBateria").click();
      ok("a bateria toca", await ate(() => $(".cell.now")), E("drPlay").textContent);
      $$(".track .b-mute")[1].click(); await new Promise(r => setTimeout(r, 3500));         // tempo de guardar a sessão
      E("abrirSincronia").click(); E("sincronia").querySelector('[data-linha="guitarra"] [data-passo="1"]').click();
      ok("ajuste da sincronia", await ate(() => E("sincronia").querySelector(".sc-valor").textContent === "+1 ms"), E("sincronia").querySelector(".sc-valor").textContent);
      E("calibrar").click(); ok("calibração sem sinal", await ate(() => E("recado").textContent.length > 5), E("recado").textContent);
    } else if (VEZ === 4) {
      ok("a gravação por salvar voltou", await ate(() => $$(".track").length === 2 && !E("loopPorSalvar").hidden)); const pediu = await ate(() => !E("salvarLoop").hidden) || await ate(() => !E("salvarLoop").hidden); ok("o X da janela pede o nome", pediu);
      if (pediu && !falhas.length) { await new Promise(r => setTimeout(r, 1500)); E("loopNao").click(); await new Promise(r => setTimeout(r, 4000)); ok("não fechou depois da resposta", false); }
    } else if (VEZ === 3) {
      ok("o som ligou", await ate(() => /\d+ ms|instrumento|desativada/i.test(E("latencia").textContent)), E("latencia").textContent);
      ok("tem saída", E("ddSaida").textContent.length > 3, E("ddSaida").textContent);
      E("drPlay").click(); ok("a bateria anda com o relógio da placa", await ate(() => $(".cell.now")), E("drPlay").textContent);
    } else {
      ok("Fuzz ligado", $(".tablado .p-fuzz").classList.contains("on")); ok("preset em uso", E("presetNome").textContent.startsWith("Do teste"), E("presetNome").textContent); ok("andamento", E("bpm").textContent === "93", E("bpm").textContent);
      ok("Master", +E("volGeral").value === 35, E("volGeral").value); ok("preset", E("presetList").textContent.includes("Do teste"), E("presetList").textContent);
      const cadeia = $$('[data-e="cadeia"] .mini-nome').map(e => e.textContent).join(", "); ok("cadeia salva", cadeia === "Noise Gate, Fuzz, Distorção, Chorus, Delay, Reverb", cadeia);
      ok("a gravação por salvar volta aberta", await ate(() => $$(".track").length === 3 && $$(".track").every(t => t.dataset.estado !== "vazia") && !E("loopPorSalvar").hidden), $$(".track").length); ok("sem sair da página inicial", !$('[data-pagina="palco"]').hidden && /não salva/.test(E("toast").textContent), E("toast").textContent);
      $('[data-ir="biblioteca"]').click(); ok("a cópia da sessão fica fora da Biblioteca", await ate(() => $$('[data-e="loopList"] .m-row').length === 5), $$('[data-e="loopList"] .m-row').length);
      const espere = ms => new Promise(r => setTimeout(r, ms)), abre = async nome => { $('[data-ir="biblioteca"]').click(); $$('[data-e="loopList"] .m-row').find(l => l.textContent.includes(nome)).querySelector('[data-a="abrir"]').click(); };
      await abre("0.2.11 loop"); ok("pergunta antes de abrir outro", !E("salvarLoop").hidden); E("loopNao").click(); ok("abriu o outro", await ate(() => $$(".track").length === 2 && $$(".track .wave > svg").length === 2)); await espere(2600); E("btnNovo").click(); ok("sem mudança, não pergunta", E("salvarLoop").hidden && await ate(() => E("loopResumo").textContent === "Sem gravações"), E("loopResumo").textContent);
      await abre("0.2.11 loop"); ok("abriu de novo", await ate(() => $$(".track").length === 2 && $$(".track .wave > svg").length === 2)); $$(".track .b-mute")[0].click(); await espere(3200);      // fica por salvar: a cópia tem que estar pronta
      const diz = texto => ate(() => texto.test(E("toast").textContent)), nomes = () => $$('[data-e="presetList"] .cartao').map(e => e.getAttribute("aria-label")).join("|"), eram = nomes(), quantos = $$('[data-e="loopList"] .m-row').length, naAba = s => $('[data-secao="sobre"] ' + s);
      E("salvarDiagnostico").click(); ok("salva o diagnóstico, na janela do Windows", await diz(/Exportado: PowerLoop diagnóstico .*\.txt/), E("toast").textContent);
      E("exportarBackup").click(); ok("exporta o backup, na janela do Windows", await diz(/Exportado: PowerLoop \d{4}-\d\d-\d\d\.powerbackup/), E("toast").textContent);
      E("presetSalvar").click(); E("presetName").value = "Depois do backup"; E("presetName").dispatchEvent(new Event("input")); E("presetAdd").click(); ok("mudou", nomes() !== eram); await new Promise(r => setTimeout(r, 1200));
      E("restaurarBackup").click(); ok("mostra o que o arquivo tem", await ate(() => /Restaurar o backup de .*com 10 presets e \d+ loops/.test($('[data-secao="sobre"]').textContent)), $('[data-secao="sobre"]').textContent); naAba('[data-a="sim"]').click();
      ok("restaura", await diz(/Backup restaurado/), E("toast").textContent); ok("presets do backup", nomes() === eram, nomes()); ok("os loops não se repetem", $$('[data-e="loopList"] .m-row').length === quantos, $$('[data-e="loopList"] .m-row').length + " de " + quantos);
      ok("a configuração inicial não abre", E("inicio").hidden); E("verLicencas").click(); ok("licenças dentro do programa", await ate(() => $$('[data-e="licencasLista"] .topico').length > 15), $$('[data-e="licencasLista"] .topico').length);
    }
  } catch (e) { falhas.push("parou: " + e.message); }
  window.RESULTADO = JSON.stringify(falhas);
})();
