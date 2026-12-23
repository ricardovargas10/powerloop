// O que a tela precisa fazer, visto de fora: cliques e teclas de um lado, comandos para o programa do outro.
// Cada caso roda em uma página nova. [nome, opções da URL, função]
(() => {
  // "#nome" procura o elemento data-e="nome": os componentes não têm id, porque podem aparecer em mais de um lugar
  const alvo = s => s.replace(/#([A-Za-z]+)/g, '[data-e="$1"]'), $ = s => document.querySelector(alvo(s)), $$ = s => [...document.querySelectorAll(alvo(s))];
  const espera = ms => new Promise(r => setTimeout(r, ms));
  const tecla = (code, key = "", mods = {}) => (document.activeElement || document.body).dispatchEvent(new KeyboardEvent("keydown", { code, key, bubbles: true, cancelable: true, ...mods }));
  const aponta = (el, tipo, x = 0, y = 0) => el.dispatchEvent(new PointerEvent(tipo, { bubbles: true, cancelable: true, button: 0, pointerId: 1, clientX: x, clientY: y }));
  const escreve = (el, texto) => { el.value = texto; el.dispatchEvent(new Event("input", { bubbles: true })); };
  const faixa = n => $("#tracks").children[n - 1];
  const pisa = id => $(`.pedals .p-${id} .fs`).click();
  const gira = (sel, dy) => { const d = $(sel + " .k-dial"); aponta(d, "pointerdown", 0, 200); aponta(d, "pointermove", 0, 200 - dy); aponta(d, "pointerup", 0, 200 - dy); };
  const vai = pagina => $(`.nav [data-ir="${pagina}"]`).click(), pagina = () => $$(".pagina").filter(p => !p.hidden).map(p => p.dataset.pagina).join();
  const abreLista = (raiz, titulo) => { $(raiz + " .dd-btn").click(); $$(raiz + " .dd-opt").find(o => o.querySelector("b").textContent === titulo).click(); };

  window.CASOS = [
    ["Valores de fábrica: a tela e o motor começam iguais", "", async t => {
      const fab = await (await fetch("/teste/fabrica.json")).json();
      Object.assign(MOTOR.param, { bpm: MOTOR.ultimo["bateria.bpm"], "modo.baixo": MOTOR.ultimo.instrumento === 1 ? 1 : 0 });     // estes dois o programa recebe por outro comando
      const dif = Object.entries(fab).filter(([id, v]) => MOTOR.param[id] !== v).map(([id, v]) => `${id}: tela ${MOTOR.param[id]}, motor ${v}`);
      t.igual("diferenças", dif, []);
      t.ok("conferiu todos os parâmetros", Object.keys(fab).length > 50, Object.keys(fab).length);
    }],

    ["Abre o som guardado pela 0.3.1", "salvos=0.3.1", async t => {
      const st = JSON.parse(EXEMPLOS.salvos["0.3.1"].atual), P = MOTOR.param, U = MOTOR.ultimo;
      const erra = Object.entries(st.knobs).filter(([id, v]) => id !== "bateria.volume" && Math.abs(P[id] - v) > 0.05).map(([id, v]) => `${id}: ${P[id]} em vez de ${v}`);
      t.igual("botões", erra, []);
      t.igual("pedais", Object.entries(st.pedais).filter(([id, on]) => P[id] !== (on ? 1 : 0)).map(([id]) => id), []);
      t.igual("modos", Object.entries(st.grupos).filter(([id, v]) => id.includes(".") && P[id] !== v).map(([id]) => id), []);
      t.igual("volume da bateria", U["bateria.volume"], 41);
      t.igual("modo da bateria", U["bateria.modo"], 1);
      t.igual("andamento", U["bateria.bpm"], 133);
      t.igual("instrumento", U.instrumento, 1);
      t.igual("padrão", U["bateria.padrao"], st.padrao.map(l => [...l].reduce((m, b, i) => m | (b === "1" ? 1 << i : 0), 0)));
      t.igual("o que aparece no botão", $('.knob[data-p="gate.limite"] .k-val').textContent, "-68 dB");
      t.igual("título do amplificador", $("#ampTitle").textContent, "Baixo");
    }],

    ["Preset antigo: pedais que não existiam ficam desligados", "salvos=antigo", async t => {
      t.igual("antes, ligados", ["wah.on", "sat.on", "chorus.on", "eco.on", "mola.on"].map(id => MOTOR.param[id]), [1, 1, 1, 1, 1]);
      tecla("F1", "F1"); await espera(60);
      const P = MOTOR.param;
      t.igual("depois, desligados", ["wah.on", "comp.on", "fuzz.on", "solo.on", "sat.on", "chorus.on", "eco.on", "mola.on"].map(id => P[id]), [0, 0, 0, 0, 0, 0, 0, 0]);
      t.igual("os da pré-definição", ["gate.on", "dist.on", "delay.on", "rev.on", "gate.limite", "dist.nivel"].map(id => P[id]), [1, 1, 0, 1, 33, 77]);
    }],

    ["Salvar um preset, mudar tudo e voltar", "", async t => {
      gira('.knob[data-p="dist.drive"]', 40); pisa("fuzz"); $$('[data-grupo="eco.modo"] button')[2].click(); await espera(60);
      const antes = { ...MOTOR.param };
      $("#presetSalvar").click(); await espera(20); t.igual("abre os Presets, com o campo pronto", [pagina(), document.activeElement.dataset.e], ["presets", "presetName"]); escreve($("#presetName"), "Teste"); $("#presetAdd").click();
      const salvo = MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop();
      t.igual("nome salvo", JSON.parse(salvo.valor).map(p => p.nome), ["Teste"]);
      t.igual("nome na barra", $("#presetNome").textContent, "Teste"); t.ok("o campo solta o teclado", document.activeElement === document.body);
      gira('.knob[data-p="dist.drive"]', -90); gira('.knob[data-p="voz.eco"]', 50); pisa("fuzz"); pisa("mola"); pisa("gate"); $$('[data-grupo="eco.modo"] button')[0].click(); $("#ampPower").click(); await espera(60);
      t.ok("mudou", JSON.stringify(antes) !== JSON.stringify(MOTOR.param));
      tecla("F1", "F1"); await espera(60);
      t.igual("voltou igual", Object.keys(antes).filter(id => Math.abs(antes[id] - MOTOR.param[id]) > 0.05).map(id => `${id}: ${antes[id]} → ${MOTOR.param[id]}`), []);
    }],

    ["O som atual é guardado sozinho", "", async t => {
      await espera(400); pisa("sat"); await espera(1700);
      const v = MOTOR.comandos("dados.salvar").filter(x => x.chave === "atual").pop();
      t.ok("guardou com a Saturação ligada", v && JSON.parse(v.valor).pedais["sat.on"] === true);
    }],

    ["Arrastar um botão manda o valor", "", async t => {
      gira('.knob[data-p="rev.mix"]', 50); await espera(40);
      t.igual("rev.mix", MOTOR.param["rev.mix"], 60);
      t.igual("na tela", $('.knob[data-p="rev.mix"] .k-val').textContent, "60");
    }],

    ["Atalhos do teclado", "", async t => {
      const manda = (code, key, mods) => { MOTOR.limpar(); tecla(code, key, mods); return MOTOR.log.map(c => c.acao); };
      t.igual("1", manda("Digit1", "1"), ["faixa.rec"]); t.igual("faixa do 1", MOTOR.ultimo["faixa.rec"].id, 1);
      t.igual("Shift+2", manda("Digit2", "@", { shiftKey: true }), ["faixa.mudo"]); t.igual("mudo da 2", MOTOR.ultimo["faixa.mudo"], { id: 2, v: true });
      t.igual("Espaço", manda("Space", " "), ["loop.tocarTudo"]);
      t.igual("B", manda("KeyB", "b"), ["bateria.tocar"]);
      t.igual("V", manda("KeyV", "v"), ["bateria.virada"]);
      t.igual("Z", manda("KeyZ", "z"), ["loop.desfazer"]);
      t.igual("M", manda("KeyM", "m"), ["param"]); t.igual("mudo da voz", MOTOR.param["voz.mudo"], 1);
      t.igual("F11", manda("F11", "F11"), ["telaCheia"]);
      t.igual("tecla sem ação", manda("KeyY", "y"), []);
      MOTOR.emitir("transporte", MOTOR.transporte()); t.igual("Espaço tocando", manda("Space", " "), ["loop.pararTudo"]);
    }],

    ["Atalhos parados com o afinador aberto", "salvos=0.3.1&cena=cheia", async t => {
      $("#btnAfinador").click(); t.igual("abriu", MOTOR.ultimo.afinador, true); MOTOR.limpar();
      [["Digit1", "1"], ["Digit1", "!", { shiftKey: true }], ["Space", " "], ["KeyB", "b"], ["KeyZ", "z"], ["KeyV", "v"], ["KeyM", "m"], ["F1", "F1"]].forEach(k => tecla(...k));
      t.igual("nenhum comando", MOTOR.log.map(c => c.acao), []);
      tecla("F11", "F11"); t.igual("tela cheia continua", MOTOR.log.map(c => c.acao), ["telaCheia"]);
      tecla("KeyA", "a"); t.ok("o atalho do afinador fecha", $("#afinador").hidden && MOTOR.ultimo.afinador === false);
      MOTOR.limpar(); tecla("Digit1", "1"); t.igual("fechado: o 1 volta a gravar", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
      tecla("KeyA", "a"); t.ok("o atalho do afinador abre", !$("#afinador").hidden);
      tecla("Escape", "Escape"); t.ok("Esc fecha", $("#afinador").hidden);
    }],

    ["Atalhos em todas as páginas, menos ao digitar; globais sempre", "", async t => {
      for (const p of ["loops", "ritmo", "voz", "presets", "biblioteca", "ajustes"]) { vai(p); MOTOR.limpar(); tecla("Digit1", "1"); t.igual(p, MOTOR.log.map(c => c.acao).filter(a => a !== "loop.lista"), ["faixa.rec"]); }
      vai("presets"); $("#presetName").focus(); MOTOR.limpar(); tecla("Digit1", "1"); tecla("Space", " "); t.igual("digitando um nome", MOTOR.log.map(c => c.acao), []);
      MOTOR.emitir("atalho", "rec1"); t.igual("atalho global", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
      document.activeElement.blur(); $("#volGeral").focus(); MOTOR.limpar(); tecla("Digit1", "1"); t.igual("depois de mexer no Master", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
    }],

    ["Páginas: uma por vez, com o menu marcado", "", async t => {
      t.igual("começa em", pagina(), "timbre");
      for (const p of ["loops", "ritmo", "voz", "presets", "biblioteca", "ajustes", "mais", "timbre"]) { vai(p); t.igual(p, [pagina(), $$(".nav [aria-current]").map(b => b.dataset.ir).join()], [p, p]); }
      const corpo = $(".corpo"); corpo.scrollTop = 200; const altura = corpo.scrollTop; vai("loops"); vai("timbre"); t.ok("volta na mesma altura", altura > 0 && corpo.scrollTop === altura, corpo.scrollTop);
      $("#presetNome").click(); t.igual("nome do preset", pagina(), "presets"); $("#latencia").click(); t.igual("latência", [pagina(), $$('[data-pagina="ajustes"] [data-secao]').filter(x => !x.hidden).map(x => x.dataset.secao).join()], ["ajustes", "desempenho"]);
      $('[data-pagina="mais"] [data-ir="biblioteca"]').click(); t.igual("pelo Mais", pagina(), "biblioteca"); t.igual("na Biblioteca, pede a lista", MOTOR.comandos("loop.lista").length > 0, true);
    }],

    ["Transporte: gravar, encerrar, reproduzir e desfazer", "", async t => {
      const T = MOTOR.transporte, tudo = estado => T({ tocando: false, dur: 0, pos: 0, seg: 0, faixas: T().faixas.map(f => ({ ...f, estado })) }), rec = () => aponta($("#tGravar"), "pointerdown");
      t.igual("parado", [$("#tPosicao").textContent, $("#tTocarTxt").textContent, $("#tGravar").getAttribute("aria-label")], ["0:00", "Reproduzir", "Gravar"]);
      MOTOR.limpar(); rec(); t.igual("primeira vazia", MOTOR.comandos("faixa.rec").map(v => v.id), [1]);
      const g = tudo("vazia"); g.faixas[0] = { ...g.faixas[0], estado: "gravando", gravado: 3 }; MOTOR.emitir("transporte", g); t.igual("gravando", [$("#tPosicao").textContent, $("#tGravar").getAttribute("aria-label")], ["0:03", "Encerrar gravação"]);
      MOTOR.limpar(); rec(); t.igual("encerra a mesma", MOTOR.comandos("faixa.rec").map(v => v.id), [1]);
      MOTOR.emitir("transporte", T({ faixas: T().faixas.map(f => ({ ...f, estado: f.id === 1 ? "tocando" : "vazia" })) })); t.igual("tocando", [$("#tPosicao").textContent, $("#tTocarTxt").textContent, $("#tAndou").style.transform], ["0:02 / 0:08", "Parar", "scaleX(0.25)"]);
      MOTOR.limpar(); rec(); t.igual("próxima vazia", MOTOR.comandos("faixa.rec").map(v => v.id), [2]);
      MOTOR.emitir("transporte", tudo("tocando")); MOTOR.limpar(); rec(); t.igual("sem vazia: faixa nova", [MOTOR.ultimo["faixa.nova"].id, MOTOR.comandos("faixa.rec").map(v => v.id)], [5, [5]]);
      MOTOR.limpar(); $("#tTocar").click(); $("#tDesfazer").click(); $("#tBateria").click(); $("#tMetro").click(); $("#tMais").click(); t.igual("comandos", MOTOR.log.map(c => c.acao), ["loop.tocarTudo", "loop.desfazer", "bateria.tocar", "loop.metronomo", "bateria.bpm"]);
      t.igual("andamento", [$("#tBpm").textContent, $("#bpm").textContent], ["93 BPM", "93"]); t.ok("metrônomo nos dois lugares", $("#tMetro").classList.contains("on") && $("#btnMetro").classList.contains("on"));
      const c = tudo("vazia"); c.faixas[0] = { ...c.faixas[0], estado: "contagem", contagem: 3 }; MOTOR.emitir("transporte", c); t.igual("contagem", $("#tPosicao").textContent, "3");
    }],

    ["Barra superior: presets, latência e instrumento", "salvos=antigo", async t => {
      const nome = () => $("#presetNome").textContent, S = x => { MOTOR.emitir("status", { ...EXEMPLOS.status, ...x }); return $("#latencia").textContent; };
      t.igual("nenhum em uso", nome(), "Selecionar preset"); escreve($("#presetName"), "Solo"); $("#presetAdd").click(); t.igual("o salvo fica em uso", nome(), "Solo");
      $("#presetProximo").click(); t.igual("próximo dá a volta", nome(), "Base"); $("#presetAnterior").click(); t.igual("anterior", nome(), "Solo"); t.igual("marcado na lista", $$("#presetList .m-row").map(l => l.classList.contains("on")), [false, true]);
      t.igual("latência", [S({}), S({ atrasoMs: 38.4 }), S({ ligado: false }), S({ entrada: "" })], ["20 ms", "38 ms", "Saída indisponível", "Sem instrumento"]); t.igual("em Desempenho", $("#latenciaTotal").textContent, "Sem instrumento");
      abreLista("#ddInst", "Baixo"); t.igual("instrumento nos dois lugares", [MOTOR.ultimo.instrumento, $("#ddInstrumento .dd-value").textContent], [1, "Baixo"]);
    }],

    ["Atalho antigo de Play agora é o Mudo da faixa", "salvos=antigo", async t => {
      MOTOR.limpar(); tecla("KeyQ", "q"); t.igual("Q", MOTOR.log, [{ acao: "faixa.mudo", valor: { id: 1, v: true } }]);
    }],

    ["Trocar um atalho", "", async t => {
      vai("ajustes"); $('[data-aba="atalhos"]').click();
      const linha = $$(".m-key").find(l => l.firstElementChild.textContent === "Bateria");
      linha.querySelector('[data-tipo="local"]').click(); tecla("KeyJ", "j");
      const v = MOTOR.comandos("dados.salvar").filter(x => x.chave === "atalhos").pop(); t.igual("salvo", JSON.parse(v.valor).bateria, "KeyJ");
      MOTOR.limpar(); tecla("KeyB", "b"); tecla("KeyJ", "j"); t.igual("só o novo", MOTOR.log.map(c => c.acao), ["bateria.tocar"]);
      t.igual("na tela", $('[data-atalho="bateria"]').textContent, "J");
      linha.isConnected || t.ok("a lista foi redesenhada", true); const g = $$(".m-key").find(l => l.firstElementChild.textContent === "Virada").querySelector('[data-tipo="global"]'); g.click(); tecla("KeyU", "u"); t.igual("global sem Ctrl ou Alt", $("#toastMsg").textContent, "Atalhos globais exigem Ctrl ou Alt"); vai("timbre"); MOTOR.limpar(); tecla("Digit1", "1"); t.igual("sair da página cancela a espera", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
    }],

    ["Faixas: adicionar, apagar, remover e desfazer", "", async t => {
      t.igual("começa com 4", MOTOR.comandos("faixa.nova").map(v => v.id), [1, 2, 3, 4]); MOTOR.limpar();
      $("#addTrack").click(); t.igual("nova", MOTOR.ultimo["faixa.nova"], { id: 5 });
      faixa(2).querySelector(".b-clear").click(); t.igual("apagar", MOTOR.ultimo["faixa.apagar"], { id: 2 });
      aponta(faixa(3).querySelector(".fs-rec"), "pointerdown"); t.igual("rec", MOTOR.ultimo["faixa.rec"].id, 3);
      faixa(1).querySelector(".t-remove").click(); t.igual("remover", MOTOR.ultimo["faixa.remover"], { id: 1 });
      t.igual("renumerou", $$(".t-num").map(e => e.textContent), ["1", "2", "3", "4"]); t.igual("nomes", $$(".t-input").map(e => e.value), ["Faixa 1", "Faixa 2", "Faixa 3", "Faixa 4"]);
      $("#toastBtn").click(); t.igual("desfazer", MOTOR.ultimo["faixa.restaurar"], { id: 1 }); t.igual("voltou no lugar", faixa(1).dataset.id, "1");
      abreLista('.track[data-id="2"] .t-inst', "Baixo"); t.igual("instrumento", MOTOR.ultimo["faixa.instrumento"], { id: 2, v: 1 });
      gira('.track[data-id="2"] .t-vol .knob', 50); await espera(40); t.igual("volume", MOTOR.ultimo["faixa.vol"], { id: 2, v: 80 });
    }],

    ["Salvar o loop", "cena=cheia", async t => {
      escreve(faixa(1).querySelector(".t-input"), "Base"); faixa(2).querySelector(".b-mute").click(); abreLista("#ddInst", "Guitarra");
      $("#btnSaveLoop").click(); t.igual("abre a Biblioteca", pagina(), "biblioteca"); escreve($("#loopName"), "Meu loop"); $("#loopAdd").click(); const v = MOTOR.ultimo["loop.salvar"];
      t.igual("nome", v.nome, "Meu loop"); t.igual("sem sobrescrever", v.sobrescrever, false);
      t.igual("faixas", v.faixas, [{ id: 1, nome: "Base", vol: 50, mudo: false }, { id: 2, nome: "Faixa 2", vol: 50, mudo: true }, { id: 3, nome: "Faixa 3", vol: 50, mudo: false }, { id: 4, nome: "Faixa 4", vol: 50, mudo: false }]);
      t.igual("bateria", v.extra.bateria, { knobs: { "bateria.volume": 60 }, grupos: { bateriaModo: 2, bateriaEstilo: 0 }, padrao: ["1000000010100000", "0000100000001000", "1010101010101010"], bpm: 92 });
    }],

    ["Abrir um loop salvo", "", async t => {
      $("#btnSaveLoop").click(); $$("#loopList .m-row")[0].querySelector('[data-a="abrir"]').click(); t.igual("pede o loop", MOTOR.ultimo["loop.abrir"].nome, "Refrão");
      MOTOR.emitir("loopAberto", { nome: "Refrão", faixas: [{ id: 104, nome: "Base", vol: 65, mudo: false, instrumento: 0 }, { id: 105, nome: "Linha", vol: 30, mudo: true, instrumento: 1 }],
        extra: { bateria: { knobs: { "bateria.volume": 25 }, grupos: { bateriaModo: 2, bateriaEstilo: 2 }, padrao: ["1111000000000000", "0000000000000000", "0000000000000001"], bpm: 71 } } });
      await espera(60);
      t.igual("faixas", $$(".t-input").map(e => e.value), ["Base", "Linha"]); t.igual("mudo", $$(".b-mute").map(e => e.classList.contains("on")), [false, true]);
      t.igual("instrumentos", $$(".t-inst .dd-value").map(e => e.textContent), ["Guitarra", "Baixo"]);
      t.igual("andamento", MOTOR.ultimo["bateria.bpm"], 71); t.igual("padrão", MOTOR.ultimo["bateria.padrao"], [15, 0, 32768]); t.igual("volume da bateria", MOTOR.ultimo["bateria.volume"], 25);
      t.igual("vai para os Loops", pagina(), "loops");
      $("#addTrack").click(); t.ok("faixa nova com número livre", MOTOR.ultimo["faixa.nova"].id > 105, MOTOR.ultimo["faixa.nova"].id);
    }],

    ["Faixas gravadas: entra na primeira vazia", "cena=cheia", async t => {
      MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "vazia" } : f) }));
      $("#btnGravadas").click(); $$("#gravadasList .m-row button")[1].click(); t.igual("pede a faixa", MOTOR.ultimo["faixa.gravada"], { id: 3, loop: "Refrão", indice: 1 });
      $$("#gravadasList .m-row button")[2].click(); t.igual("a próxima vai para a 4", MOTOR.ultimo["faixa.gravada"], { id: 4, loop: "Ideia lenta", indice: 0 });
    }],

    ["Marcador de tempo", "cena=cheia", async t => {
      vai("loops");
      MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "parada" } : f) }));
      const w = faixa(1).querySelector(".wave"), r = w.getBoundingClientRect(), x = r.left + r.width / 2;
      aponta(w, "pointerdown", x, r.top + 10); aponta(w, "pointerup", x, r.top + 10);
      t.ok("clique no meio", Math.abs(MOTOR.ultimo["loop.posicao"] - 0.5) < 0.01, MOTOR.ultimo["loop.posicao"]);
      MOTOR.limpar(); MOTOR.emitir("transporte", MOTOR.transporte()); aponta(w, "pointerdown", x, r.top + 10); aponta(w, "pointerup", x, r.top + 10);
      t.igual("gravando: travado", MOTOR.comandos("loop.posicao"), []);
    }],

    ["Corte: início, aparar e restaurar", "cena=cheia", async t => {
      vai("loops");
      faixa(1).querySelector(".b-cut").click(); t.ok("abriu", faixa(1).classList.contains("cortando"));
      tecla("ArrowRight", "ArrowRight", { shiftKey: true }); t.ok("início andou", MOTOR.ultimo["loop.corte"].ini > 0 && MOTOR.ultimo["loop.corte"].fim === 1, MOTOR.ultimo["loop.corte"].ini);
      faixa(1).querySelector(".b-aparar").click(); t.igual("um trecho", MOTOR.ultimo["loop.corte"].aparos.length, 1);
      const [a, b] = MOTOR.ultimo["loop.corte"].aparos[0]; t.ok("dentro do loop", a > 0 && b < 1 && b > a, `${a} ${b}`);
      faixa(1).querySelector(".w-aparo-x").click(); t.igual("restaurado", MOTOR.ultimo["loop.corte"].aparos, []);
      faixa(1).querySelector(".b-auto").click(); t.ok("automático", MOTOR.log.some(c => c.acao === "loop.corteAuto"));
      faixa(1).querySelector(".b-ok").click(); t.ok("fechou", !faixa(1).classList.contains("cortando"));
    }],

    ["Bateria", "", async t => {
      $("#bpmUp").click(); t.igual("+", MOTOR.ultimo["bateria.bpm"], 93); $("#bpmDown").click(); $("#bpmDown").click(); t.igual("−", MOTOR.ultimo["bateria.bpm"], 91);
      $$("#drStyles .chip")[1].click(); t.igual("estilo Pop", MOTOR.ultimo["bateria.padrao"], [321, 4112, 21845]);
      $$("#steps .cell")[1].click(); t.igual("um passo", MOTOR.ultimo["bateria.padrao"][0], 323);
      $$('[data-grupo="bateria.modo"] button')[1].click(); t.igual("Metrônomo", MOTOR.ultimo["bateria.modo"], 1); $("#drPlay").click(); t.igual("play", MOTOR.log.slice(-1)[0].acao, "bateria.tocar");
      t.igual("delay mostra o andamento", $(".p-delay .sync").textContent.trim(), "91 BPM");
    }],

    ["Voz e amplificador", "", async t => {
      const P = MOTOR.param; $("#vozMudoFs").click(); t.igual("mudo", P["voz.mudo"], 1); $("#vozOuvirFs").click(); t.igual("ouvir no fone", P["voz.fone"], 1); $("#voiceFs").click(); t.igual("efeitos", P["voz.on"], 0);
      $$('[data-grupo="voz.harmonia"] .chip')[3].click(); t.igual("harmonia", P["voz.harmonia"], 3); $$('[data-grupo="voz.zoeira"] .chip')[2].click(); t.igual("modificador", P["voz.zoeira"], 2);
      $("#ampPower").click(); t.igual("amp", P["amp.on"], 0); abreLista("#ddInst", "Violão"); t.igual("instrumento", MOTOR.ultimo.instrumento, 2);
      $("#btnMetro").click(); t.igual("metrônomo", MOTOR.ultimo["loop.metronomo"], true); $("#btnCount").click(); t.igual("contagem", MOTOR.ultimo["loop.contagem"], true);
    }],

    ["Aparelhos e Master", "", async t => {
      const U = MOTOR.ultimo; abreLista("#ddGuitarra", "Nenhuma"); t.igual("guitarra", U.guitarra, ""); abreLista("#ddVoz", "Nenhum"); t.igual("microfone", U.voz, "");
      abreLista("#ddSaida", "Alto-falantes · Placa"); t.igual("saída", U.saida, "Alto-falantes (Placa de som)"); abreLista("#ddChamada", "Cabo virtual · Virtual"); t.igual("transmissão", U.chamada, "Cabo virtual (Virtual Cable)");
      abreLista("#ddDriver", "Exclusivo"); t.igual("driver", U.modo, "Windows Audio (Exclusive Mode)"); abreLista("#ddBuffer", "2,7 ms"); t.igual("buffer", U.buffer, 128);
      escreve($("#volGeral"), 35); await espera(40); t.igual("volume", U.volume, 35); t.igual("Master nos Ajustes", $("#masterAjuste").value, "35");
    }],

    ["Compensação de gravação: calibrar e ajustar à mão", "", async t => {
      const linha = q => $(`[data-linha="${q}"]`), v = q => linha(q).querySelector(".sc-valor").textContent, det = q => linha(q).querySelector("small").textContent;
      $("#abrirSincronia").click(); t.ok("abriu", !$("#sincronia").hidden); t.igual("valores", [v("guitarra"), v("microfone")], ["0 ms", "+12 ms"]);
      MOTOR.limpar(); tecla("Digit1", "1"); tecla("Space", " "); t.igual("atalhos parados", MOTOR.log.map(c => c.acao), []);
      linha("guitarra").querySelector('[data-passo="1"]').click(); t.igual("+1", MOTOR.ultimo["sincronia.ajuste"], { qual: "guitarra", ms: 1 }); linha("microfone").querySelector('[data-passo="-1"]').click(); t.igual("−1", MOTOR.ultimo["sincronia.ajuste"], { qual: "microfone", ms: 11 });
      $("#calibrar").click(); t.igual("calibrar", MOTOR.ultimo["sincronia.calibrar"], true); MOTOR.emitir("sincronia", MOTOR.sincronia({ medindo: true })); t.ok("medindo", $("#calibrar").disabled && $("#calibrar").textContent === "Medindo…");
      MOTOR.emitir("sincronia", MOTOR.sincronia({ guitarra: { ajuste: 131.6, total: 151.6, medido: 1, aparelho: true }, microfone: { ajuste: 0, total: 71, medido: -1, aparelho: true } })); t.igual("mediu", [v("guitarra"), det("guitarra"), det("microfone"), $("#recado").textContent], ["+132 ms", "Total 152 ms · calibrado", "Total 71 ms · sem sinal", ""]);
      MOTOR.emitir("sincronia", MOTOR.sincronia({ guitarra: { ajuste: 0, total: 20, medido: -1, aparelho: true }, microfone: { ajuste: 0, total: 0, medido: 0, aparelho: false } })); t.igual("nada captado", [$("#recado").textContent, det("microfone")], ["Sinal não detectado. Aumente o Master ou aproxime o fone.", "Nenhum microfone detectado"]);
      MOTOR.emitir("sincronia", MOTOR.sincronia({ medindo: true })); tecla("Escape", "Escape"); t.ok("Esc fecha e para de medir", $("#sincronia").hidden && MOTOR.ultimo["sincronia.calibrar"] === false);
    }],

    ["A gravação em andamento é guardada sozinha", "cena=cheia", async t => {
      const G = () => MOTOR.comandos("loop.guardar"), parado = () => MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "tocando" } : f) }));
      await espera(2300); t.igual("gravando: espera", G().length, 0); parado(); await espera(4300); t.igual("parou de gravar: guarda uma vez", G().length, 1);
      const g = G()[0] || {}; t.igual("nome", [g.nome, g.anterior, g.continua, (g.faixas || []).length], ["Última sessão", "Sessão anterior", false, 4]);
      MOTOR.cheia(); parado(); await espera(2400); t.igual("nada mudou: não guarda de novo", G().length, 1); faixa(1).querySelector(".b-mute").click(); await espera(2300); t.igual("mudou: guarda", G().length, 2);
    }],

    ["O mesmo componente em dois lugares mostra sempre o mesmo valor", "", async t => {
      const [{ pedal }, { amplificador }, { voz }, { bateria }, { PEDAIS }] = await Promise.all(["componentes/pedal", "componentes/amplificador", "componentes/voz", "componentes/bateria", "estado/parametros"].map(m => import("/" + m + ".js")));
      const outro = document.createElement("div"); document.body.appendChild(outro);
      const pecas = [...PEDAIS.map(pedal), amplificador(), voz(), bateria()]; outro.append(...pecas.map(p => p.el));
      const tela = document.querySelector(".app"), dupla = s => [tela.querySelector(s), outro.querySelector(s)], iguais = (nome, s, ler) => { const [a, b] = dupla(s).map(ler); t.igual(nome, b, a); return a; };
      const clica = (s, i = 1) => dupla(s)[i].click(), texto = e => e.textContent, ligado = e => e.classList.contains("on");
      MOTOR.limpar(); clica(".p-fuzz .fs"); t.igual("um clique, um comando", MOTOR.log, [{ acao: "param", valor: { id: "fuzz.on", v: 1 } }]); t.ok("Fuzz ligado nos dois", iguais("Fuzz", ".p-fuzz", ligado));
      const d = dupla('.knob[data-p="rev.mix"] .k-dial')[1]; aponta(d, "pointerdown", 0, 200); aponta(d, "pointermove", 0, 150); aponta(d, "pointerup", 0, 150);
      t.igual("botão giratório", iguais("Mix", '.knob[data-p="rev.mix"] .k-val', texto), "60"); iguais("ponteiro", '.knob[data-p="rev.mix"] .k-rot', e => e.style.transform);
      clica('[data-grupo="eco.modo"] button:nth-child(3)'); t.ok("modo", iguais("Reverso", '[data-grupo="eco.modo"] button:nth-child(3)', ligado));
      clica('[data-e="ampPower"]'); t.ok("amplificador desligado", !iguais("Amp", ".amp-head", ligado)); clica('[data-e="vozMudoFs"]', 0); t.ok("mudo da voz", iguais("Mudo", '[data-e="vozMudoFs"]', e => e.classList.contains("ligado")));
      clica('[data-e="bpmUp"]'); t.igual("andamento", iguais("BPM", '[data-e="bpm"]', texto), "93"); iguais("delay", ".p-delay .sync", texto);
      clica('[data-e="steps"] .cell:nth-child(3)'); t.ok("passo da bateria", iguais("passo", '[data-e="steps"] .cell:nth-child(3)', e => e.classList.contains("hit"))); clica('[data-e="drStyles"] .chip:nth-child(3)', 0); t.ok("estilo", iguais("Funk", '[data-e="drStyles"] .chip:nth-child(3)', ligado));
      tecla("F1", "F1"); MOTOR.emitir("transporte", MOTOR.transporte({ bateria: true, passo: 4, instrumento: 1 })); t.igual("título", iguais("Baixo", '[data-e="ampTitle"]', texto), "Baixo"); t.igual("tocando", iguais("luz", '[data-e="drLed"] .led-txt', texto), "Reproduzindo");
      pecas.forEach(p => p.remover()); t.igual("removidos", outro.childElementCount, 0); MOTOR.limpar(); clica(".p-fuzz .fs", 0); t.igual("o que ficou continua funcionando", [MOTOR.log.length, ligado(tela.querySelector(".p-fuzz"))], [1, false]);
    }],

    ["Dois Loop Stations ao mesmo tempo", "cena=cheia", async t => {
      const { loopStation } = await import("/componentes/loop-station.js"), dois = loopStation(); vai("loops"); document.querySelector('[data-pagina="loops"]').appendChild(dois.el);
      const um = document.querySelector(".app .looper"), F = (ls, n) => ls.querySelectorAll(".track")[n - 1], iguais = (nome, ler) => { const a = ler(um); t.igual(nome, ler(dois.el), a); return a; };
      t.igual("faixas", iguais("faixas", ls => [...ls.querySelectorAll(".track")].map(x => x.dataset.id + x.dataset.estado)).length, 4); iguais("onda", ls => F(ls, 1).querySelectorAll(".wave rect").length); iguais("visor", ls => ls.querySelector(".lcd").textContent);
      MOTOR.limpar(); escreve(F(dois.el, 1).querySelector(".t-input"), "Base"); t.igual("nome", iguais("nome", ls => F(ls, 1).querySelector(".t-input").value), "Base");
      F(dois.el, 2).querySelector(".b-mute").click(); t.igual("um comando", MOTOR.log, [{ acao: "faixa.mudo", valor: { id: 2, v: true } }]); t.ok("mudo", iguais("mudo", ls => F(ls, 2).classList.contains("muted")));
      const d = F(dois.el, 1).querySelector(".k-dial"); aponta(d, "pointerdown", 0, 200); aponta(d, "pointermove", 0, 150); aponta(d, "pointerup", 0, 150); t.igual("volume", iguais("volume", ls => F(ls, 1).querySelector(".k-val").textContent), "80");
      F(um, 1).querySelector(".b-cut").click(); t.ok("o corte abre só onde foi pedido", !F(dois.el, 1).classList.contains("cortando")); F(um, 1).querySelector(".b-aparar").click();
      F(dois.el, 1).querySelector(".b-cut").click(); t.igual("trecho aparado nos dois", iguais("aparos", ls => F(ls, 1).querySelectorAll(".w-aparo").length), 1);
      dois.el.querySelector('[data-e="btnMetro"]').click(); t.ok("metrônomo", iguais("metrônomo", ls => ls.querySelector('[data-e="btnMetro"]').classList.contains("on")));
      dois.el.querySelector('[data-e="addTrack"]').click(); t.igual("faixa nova", iguais("faixa nova", ls => ls.querySelectorAll(".track").length), 5); F(um, 4).querySelector(".t-remove").click(); t.igual("faixa removida", iguais("números", ls => [...ls.querySelectorAll(".t-num")].map(x => x.textContent)), ["1", "2", "3", "4"]);
      dois.remover(); MOTOR.emitir("transporte", MOTOR.transporte({ tocando: false })); t.igual("o que ficou continua", um.querySelector('[data-e="lcdTrack"]').textContent, "1");
    }],

    ["Avisos do programa: o código vira texto", "", async t => {
      MOTOR.emitir("aviso", "loop-ja-existe"); t.igual("texto", $("#toastMsg").textContent, "Já existe um loop com este nome"); t.ok("aparece", !$("#toast").hidden);
    }],

    ["Arquivos salvos estragados: o app abre com o som de fábrica", "salvos=estragado", async t => {
      t.igual("som", [MOTOR.param["gate.limite"], MOTOR.param["rev.on"], MOTOR.param["amp.volume"]], [45, 1, 70]);
      MOTOR.limpar(); tecla("Digit1", "1"); t.igual("atalhos", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
    }]
  ];

  // dentro da página do caso: roda e avisa quem abriu
  const n = new URLSearchParams(location.search).get("caso");
  if (n === null) return;
  window.addEventListener("load", async () => {
    const falhas = []; let feitos = 0;
    const t = {
      ok(nome, certo, obs = "") { feitos++; if (!certo) falhas.push(nome + (obs !== "" ? ` [${obs}]` : "")); },
      igual(nome, tem, quer) { const a = JSON.stringify(tem), b = JSON.stringify(quer); this.ok(nome, a === b, `veio ${a}, esperado ${b}`); }
    };
    try { while (!MOTOR.pronto) await espera(10); await espera(60); await CASOS[n][2](t); } catch (e) { falhas.push("parou: " + e.message); }
    MOTOR.erros.forEach(e => falhas.push("erro na página: " + e));
    parent.postMessage({ caso: +n, em_pe: innerHeight > innerWidth, feitos, falhas }, "*");
  });
})();
