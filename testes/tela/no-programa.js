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
    ok("a tela montou", await ate(() => $$(".track").length === 4 && $$(".knob .k-val").length > 50), $$(".knob .k-val").length);
    ok("versão nos Ajustes", /PowerLoop \d+\.\d+/.test(E("versao").textContent), E("versao").textContent); ok("a letra do programa", (await document.fonts.load("16px Geist")).length === 1 && document.fonts.check("16px Geist"));
    const vai = p => $(`.nav [data-ir="${p}"]`).click();
    if (VEZ === 1) {
      ok("atalho antigo convertido", $(".b-mute").textContent.trim() === "Mudo Q", $(".b-mute").textContent);
      ok("som de fábrica", valor("gate.limite") === "-44 dB", valor("gate.limite"));
      $(".pedals .p-fuzz .fs").click(); E("bpmUp").click(); E("volGeral").value = 35; E("volGeral").dispatchEvent(new Event("input"));
      E("presetSalvar").click(); ok("página de Presets", !$('[data-pagina="presets"]').hidden); E("presetName").value = "Do teste"; E("presetAdd").click();
      E("btnSaveLoop").click();
      ok("lista de loops", await ate(() => $$('[data-e="loopList"] .m-row').length === 5), $$('[data-e="loopList"] .m-row').length);
      $$('[data-e="loopList"] .m-row').find(l => l.textContent.includes("0.2.12 aparado")).querySelector('[data-a="abrir"]').click();
      ok("abriu o loop com 3 faixas e a onda", await ate(() => $$(".track").length === 3 && $$(".track .wave > svg").length === 3), $$(".track .wave > svg").length);
      ok("abrir um loop leva aos Loops", !$('[data-pagina="loops"]').hidden); E("tTocar").click();
      ok("toca: o marcador anda", await ate(() => E("tTocarTxt").textContent === "Parar" && +E("tracks").style.getPropertyValue("--pos") > 0.02), E("tTocarTxt").textContent); ok("posição no transporte", /\d:\d\d \/ \d:\d\d/.test(E("tPosicao").textContent), E("tPosicao").textContent);
      E("tTocar").click(); E("tBateria").click();
      ok("a bateria toca", await ate(() => $(".cell.now")), E("drLed").textContent);
      $$(".b-mute")[1].click(); await new Promise(r => setTimeout(r, 3500));         // tempo de guardar a sessão
      E("abrirSincronia").click(); E("sincronia").querySelector('[data-linha="guitarra"] [data-passo="1"]').click();
      ok("ajuste da sincronia", await ate(() => E("sincronia").querySelector(".sc-valor").textContent === "+1 ms"), E("sincronia").querySelector(".sc-valor").textContent);
      E("calibrar").click(); ok("calibração sem sinal", await ate(() => E("recado").textContent.length > 5), E("recado").textContent);
    } else if (VEZ === 3) {
      ok("o som ligou", await ate(() => /\d+ ms|instrumento|desativada/i.test(E("latencia").textContent)), E("latencia").textContent);
      ok("tem saída", E("ddSaida").textContent.length > 3, E("ddSaida").textContent);
      E("drPlay").click(); ok("a bateria anda com o relógio da placa", await ate(() => $(".cell.now")), E("drLed").textContent);
    } else {
      ok("Fuzz ligado", $(".pedals .p-fuzz").classList.contains("on")); ok("andamento", E("bpm").textContent === "93", E("bpm").textContent);
      ok("Master", +E("volGeral").value === 35, E("volGeral").value); ok("preset", E("presetList").textContent.includes("Do teste"), E("presetList").textContent);
      ok("começa sem loop", $$(".track").length === 4);
      E("btnSaveLoop").click(); await ate(() => $$('[data-e="loopList"] .m-row').length === 6);
      const sessao = $$('[data-e="loopList"] .m-row').find(l => l.textContent.includes("Última sessão")); ok("última sessão na lista", sessao && sessao.textContent.includes("3 faixas"), $$('[data-e="loopList"] .m-row').length);
      if (sessao) { $$('[data-e="loopList"] .m-row').find(l => l.textContent.includes("0.2.11 loop")).querySelector('[data-a="abrir"]').click(); await ate(() => $$(".track").length === 2); await new Promise(r => setTimeout(r, 2600)); $$(".b-mute")[0].click(); await new Promise(r => setTimeout(r, 3200)); }
    }
  } catch (e) { falhas.push("parou: " + e.message); }
  window.RESULTADO = JSON.stringify(falhas);
})();
