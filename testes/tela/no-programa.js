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
    ok("versão no menu", /\d+\.\d+/.test(E("menuVer").textContent), E("menuVer").textContent);
    if (VEZ === 1) {
      ok("atalho antigo convertido", $(".b-mute").textContent.trim() === "Mudo Q", $(".b-mute").textContent);
      ok("som de fábrica", valor("gate.limite") === "-44 dB", valor("gate.limite"));
      $(".pedals .p-fuzz .fs").click(); E("bpmUp").click(); E("volGeral").value = 35; E("volGeral").dispatchEvent(new Event("input"));
      E("presetSave").click(); E("presetName").value = "Do teste"; E("presetAdd").click();
      E("menu").querySelector('[data-e="fechar"]').click(); E("btnSaveLoop").click();
      ok("lista de loops", await ate(() => $$('[data-e="loopList"] .m-row').length === 5), $$('[data-e="loopList"] .m-row').length);
      $$('[data-e="loopList"] .m-row').find(l => l.textContent.includes("0.2.12 aparado")).querySelector('[data-a="abrir"]').click();
      ok("abriu o loop com 3 faixas e a onda", await ate(() => $$(".track").length === 3 && $$(".track .wave svg").length === 3), $$(".track .wave svg").length);
      E("btnStopAll").click();
      ok("toca: o marcador anda", await ate(() => E("stopAllTxt").textContent === "Parar tudo" && +E("tracks").style.getPropertyValue("--pos") > 0.02), E("stopAllTxt").textContent);
      E("btnStopAll").click(); E("drPlay").click();
      ok("a bateria toca", await ate(() => $(".cell.now")), E("drLed").textContent);
      await new Promise(r => setTimeout(r, 1500));
    } else if (VEZ === 3) {
      ok("o som ligou", await ate(() => /\d+ ms|guitarra/i.test(E("atraso").textContent)), E("atraso").textContent);
      ok("tem saída", E("ddSaida").textContent.length > 3, E("ddSaida").textContent);
      E("drPlay").click(); ok("a bateria anda com o relógio da placa", await ate(() => $(".cell.now")), E("drLed").textContent);
    } else {
      ok("Fuzz ligado", $(".pedals .p-fuzz").classList.contains("on")); ok("andamento", E("bpm").textContent === "93", E("bpm").textContent);
      ok("volume geral", +E("volGeral").value === 35, E("volGeral").value); ok("pré-definição", $('[data-e="presetChips"]').textContent.includes("Do teste"), $('[data-e="presetChips"]').textContent);
      ok("começa sem loop", $$(".track").length === 4);
    }
  } catch (e) { falhas.push("parou: " + e.message); }
  window.RESULTADO = JSON.stringify(falhas);
})();
