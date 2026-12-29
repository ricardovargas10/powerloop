// O que a tela precisa fazer, visto de fora: cliques e teclas de um lado, comandos para o programa do outro.
// Cada caso roda em uma página nova. [nome, opções da URL, função]
(() => {
  // "#nome" procura o elemento data-e="nome": os componentes não têm id, porque podem aparecer em mais de um lugar
  const alvo = s => s.replace(/#([A-Za-z]+)/g, '[data-e="$1"]'), $ = s => document.querySelector(alvo(s)), $$ = s => [...document.querySelectorAll(alvo(s))];
  const espera = ms => new Promise(r => setTimeout(r, ms));
  // o campo recebe o teclado logo depois do clique. Confere na hora: outra página de teste, ao mesmo tempo, pode ficar com o teclado do navegador
  const teclado = async nome => { for (let i = 0; i < 200 && document.activeElement.dataset.e !== nome; i++) await espera(0); };
  const tecla = (code, key = "", mods = {}) => (document.activeElement || document.body).dispatchEvent(new KeyboardEvent("keydown", { code, key, bubbles: true, cancelable: true, ...mods }));
  const aponta = (el, tipo, x = 0, y = 0) => el.dispatchEvent(new PointerEvent(tipo, { bubbles: true, cancelable: true, button: 0, pointerId: 1, clientX: x, clientY: y }));
  const escreve = (el, texto) => { el.value = texto; el.dispatchEvent(new Event("input", { bubbles: true })); };
  const faixa = n => $("#tracks").children[n - 1];
  const pisa = id => $(`.tablado .p-${id} .pisa`).click(), regua = (id, v) => escreve($(`[data-regua="${id}"]`), v), aba = (g, v) => $(`[data-grupo="${g}"] [data-v="${v}"]`);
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
      t.igual("voz de antes da 0.5.1: reverb ligado, sem harmonia nem efeito", [P["voz.reverb"], P["voz.harmonia"], P["voz.zoeira"]], [66, 0, 0]);
      t.igual("modos", Object.entries(st.grupos).filter(([id, v]) => id.includes(".") && !id.startsWith("voz.") && P[id] !== v).map(([id]) => id), []);
      t.igual("volume da bateria", U["bateria.volume"], 41);
      t.igual("modo da bateria", U["bateria.modo"], 1);
      t.igual("andamento", U["bateria.bpm"], 133);
      t.igual("instrumento", U.instrumento, 1);
      t.igual("padrão", U["bateria.padrao"], st.padrao.map(l => [...l].reduce((m, b, i) => m | (b === "1" ? 1 << i : 0), 0)));
      t.igual("o que aparece no botão", $('.knob[data-p="gate.limite"] .k-val').textContent, "-68 dB");
      t.igual("título do amplificador", $("#ampSub").textContent, "Baixo, uma oitava abaixo, caixa 2x10");
      t.igual("pedaleira: os que estavam ligados", $$("#cadeia .mini-nome").map(e => e.textContent), ["Wah Wah", "Compressor", "Fuzz", "Distorção Solo", "Distorção", "Saturação", "Chorus", "Eco", "Reverb de Mola"]);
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
      $("#presetSalvar").click(); await teclado("presetName"); t.igual("abre a janela, com o campo pronto", [$("#salvar").hidden, document.activeElement.dataset.e], [false, "presetName"]); escreve($("#presetName"), "Teste"); $("#presetAdd").click();
      const salvo = MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop();
      t.igual("nome salvo", JSON.parse(salvo.valor).map(p => p.nome), ["Teste"]);
      t.igual("nome na barra", $("#presetNome").textContent, "Teste"); t.ok("o campo solta o teclado", document.activeElement === document.body);
      gira('.knob[data-p="dist.drive"]', -90); regua("voz.eco", 40); pisa("fuzz"); pisa("mola"); pisa("gate"); $$('[data-grupo="eco.modo"] button')[0].click(); $("#ampPower").click(); await espera(60);
      t.ok("mudou", JSON.stringify(antes) !== JSON.stringify(MOTOR.param)); antes["voz.eco"] = MOTOR.param["voz.eco"];
      tecla("F1", "F1"); await espera(60);
      t.igual("voltou igual", Object.keys(antes).filter(id => Math.abs(antes[id] - MOTOR.param[id]) > 0.05).map(id => `${id}: ${antes[id]} → ${MOTOR.param[id]}`), []);
    }],

    ["Presets: cartões, filtros, busca e favoritos", "salvos=presets", async t => {
      vai("presets"); const nomes = () => $$("#presetList h2").map(e => e.textContent), filtro = a => $(`[data-pagina="presets"] [data-aba="${a}"]`).click(), busca = x => escreve($("#presetBusca input"), x), C = () => $$("#presetList .cartao");
      t.igual("todos", nomes().length, 8); t.igual("primeiro", [C()[0].querySelector(".xs").textContent, C()[0].querySelector(".key").textContent, C()[0].querySelectorAll(".peca").length, C()[0].querySelector('[data-a="favorito"]').getAttribute("aria-pressed")], ["Guitarra, 3 pedais", "F1", 3, "true"]); t.igual("quinto", C()[4].querySelector(".key").textContent, "Sem atalho");
      filtro("favoritos"); t.igual("favoritos", nomes(), ["Base limpa", "Solo"]); filtro("baixo"); t.igual("baixo", nomes(), ["Baixo com compressão", "Direto"]); filtro("violao"); t.igual("violão", nomes(), ["Ambiente"]);
      filtro("todos"); busca("COMPRESSAO"); t.igual("sem acento e em maiúsculas", nomes(), ["Baixo com compressão"]); busca("wah"); t.igual("pelo nome do pedal", nomes(), ["Funk com wah", "Todos os pedais ligados, com um nome bem comprido"]);
      filtro("violao"); t.igual("filtro e busca juntos", [nomes(), $("#presetVazio .t2").textContent], [[], "Nenhum preset encontrado"]); $('#presetVazio [data-a="limpar"]').click(); t.igual("limpou", [nomes().length, $("#presetBusca input").value, $("#presetVazio").textContent], [8, "", ""]);
      MOTOR.limpar(); C()[1].querySelector('[data-a="favorito"]').click(); const salvo = JSON.parse(MOTOR.comandos("dados.salvar")[0].valor); t.igual("favorito salvo", salvo.map(p => !!p.favorito), [true, true, true, false, false, false, false, false]); t.ok("com a hora da mudança", salvo[1].alterado > salvo[0].alterado); t.igual("mesma identificação", salvo[1].id, "exemplo-1");
      C()[5].querySelector('[data-a="usar"]').click(); await espera(20); t.igual("carregou", [MOTOR.param["comp.on"], MOTOR.param["dist.on"], MOTOR.ultimo.instrumento, C()[5].querySelector('[data-a="usar"]').textContent, $("#presetNome").textContent], [1, 0, 1, "Em uso", "Baixo com compressão"]);
      filtro("setups"); t.igual("Setups: só a prévia", [$("#presetList").hidden, $("#presetBusca").hidden, $('[data-pagina="presets"] .selo').textContent, $$('[data-pagina="presets"] .previa button').length], [true, true, "Em breve", 0]);
    }],

    ["Presets: menu de cada cartão", "salvos=presets", async t => {
      vai("presets"); const nomes = () => $$("#presetList h2").map(e => e.textContent), menu = (n, titulo) => { const c = $$("#presetList .cartao")[n]; c.querySelector(".dd-btn").click(); const o = [...c.querySelectorAll(".dd-opt")]; if (!titulo) { c.querySelector(".dd-btn").click(); return o.map(x => x.querySelector("b").textContent); } o.find(x => x.querySelector("b").textContent === titulo).click(); return c; };
      t.igual("primeiro", menu(0), ["Substituir", "Renomear", "Mover depois", "Exportar", "Excluir"]); t.igual("do meio", menu(3), ["Substituir", "Renomear", "Mover antes", "Mover depois", "Exportar", "Excluir"]); escreve($("#presetBusca input"), "solo"); t.igual("com busca, sem mover", menu(0), ["Substituir", "Renomear", "Exportar", "Excluir"]); escreve($("#presetBusca input"), "");
      menu(2, "Mover antes"); t.igual("ordem", nomes().slice(0, 3), ["Base limpa", "Solo", "Base com drive"]); const c = menu(1, "Renomear"), campo = c.querySelector("input"); t.ok("o campo fica com o teclado", document.activeElement === campo); escreve(campo, "Solo <b>1</b>"); tecla("Enter", "Enter"); t.igual("nome", nomes()[1], "Solo <b>1</b>");
      MOTOR.limpar(); menu(1, "Exportar"); const x = MOTOR.ultimo["arquivo.salvar"], d = JSON.parse(x.texto); t.igual("exportou", [x.nome, x.extensao, x.titulo, d.powerloop, d.versao, d.presets.length, d.presets[0].nome, Object.keys(d.presets[0]).join()], ["Solo <b>1</b>", "powerpreset", "Exportar preset", "presets", 1, 1, "Solo <b>1</b>", "nome,estado"]); MOTOR.emitir("arquivoSalvo", "Solo.powerpreset"); t.ok("avisa", $("#toast").textContent.includes("Exportado: Solo.powerpreset"));
      pisa("dist"); menu(3, "Substituir").querySelector('[data-a="sim"]').click(); const s = JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop().valor)[3]; t.igual("substituiu pelo som atual", [s.nome, s.estado.pedais["dist.on"], s.estado.pedais["chorus.on"], s.id], ["Ambiente", false, false, "exemplo-3"]);
      menu(0, "Excluir").querySelector('[data-a="nao"]').click(); t.igual("cancelar mantém", nomes().length, 8); menu(0, "Excluir").querySelector('[data-a="sim"]').click(); t.igual("excluiu", [nomes().length, nomes()[0]], [7, "Solo <b>1</b>"]);
    }],

    ["Importar presets: confere o arquivo antes", "salvos=presets", async t => {
      vai("presets"); const nomes = () => $$("#presetList h2").map(e => e.textContent), aviso = () => $("#toast").textContent, traz = (...arquivos) => { $("#presetImportar").click(); MOTOR.emitir("arquivosAbertos", { para: "presets", arquivos: arquivos.map(([nome, texto]) => ({ nome, texto: typeof texto === "string" ? texto : JSON.stringify(texto) })) }); };
      const bom = (nome, estado = {}) => ({ powerloop: "presets", versao: 1, presets: [{ nome, estado: { versao: 1, knobs: { "wah.sens": 12 }, grupos: { instrumento: 1 }, pedais: { "wah.on": true }, cadeia: ["wah"], ...estado } }] });
      traz(["a.powerpreset", bom("Novo")]); t.igual("pediu os arquivos", MOTOR.ultimo["arquivo.abrir"], { titulo: "Importar presets", extensao: "powerpreset", para: "presets" }); t.igual("entrou no fim, sem trocar o som", [nomes().length, nomes()[8], MOTOR.param["wah.on"], $("#presetNome").textContent], [9, "Novo", 0, "Selecionar preset"]); t.ok("aviso", aviso().includes('"Novo" importado'));
      traz(["b.powerpreset", bom("Novo")], ["c.powerpreset", bom("Solo")]); t.igual("nomes repetidos ganham número", nomes().slice(9), ["Novo 2", "Solo 2"]); t.ok("aviso de vários", aviso().includes("2 presets importados"));
      const salvo = JSON.parse(MOTOR.comandos("dados.salvar").pop().valor); t.igual("cada um com a sua identificação", new Set(salvo.map(p => p.id)).size, 11);
      for (const [nome, texto] of [["vazio", ""], ["texto", "oi"], ["lista", "[]"], ["outro.json", { a: 1 }], ["sem som", { powerloop: "presets", versao: 1, presets: [{ nome: "x" }, null, 3] }]]) { traz([nome, texto]); t.igual(nome, [nomes().length, aviso().includes("Arquivo de preset inválido: " + nome)], [11, true]); }
      traz(["novo.powerpreset", { ...bom("Futuro"), versao: 2 }]); t.igual("de uma versão mais nova", [nomes().length, aviso().includes("Arquivo de uma versão mais recente do PowerLoop: novo.powerpreset")], [11, true]);
      traz(["d.powerpreset", bom("<img src=x onerror=erro()>" + "a".repeat(90), { knobs: { "wah.sens": "muito", "rev.mix": 999, inventado: 5 }, grupos: { instrumento: 77, "wah.modo": -4, bateriaEstilo: "x" }, padrao: ["1"], bpm: 99999, cadeia: ["nada", "wah"] })]);
      t.igual("texto, e não código", [nomes().length, nomes()[11].length, $$("#presetList img").length], [12, 60, 0]); $$("#presetList .cartao")[11].querySelector('[data-a="usar"]').click(); await espera(60); t.igual("valores fora da faixa são corrigidos", [MOTOR.param["rev.mix"], MOTOR.param["wah.modo"], MOTOR.ultimo["bateria.bpm"], MOTOR.param["wah.on"]], [100, 0, 92, 1]); t.igual("sem erros", MOTOR.erros, []);
    }],

    ["Presets antigos ganham identificação, sem mudar o resto", "salvos=antigo", async t => {
      const v = MOTOR.comandos("dados.salvar").filter(x => x.chave === "predefinicoes"), p = JSON.parse(v[0].valor); t.igual("salvo uma vez", v.length, 1); t.ok("identificação", /^[0-9a-f-]{36}$/.test(p[0].id), p[0].id); delete p[0].id; t.igual("o resto", p, JSON.parse(EXEMPLOS.salvos.antigo.predefinicoes));
    }],

    ["Biblioteca: busca, datas e menu", "cena=cheia", async t => {
      const dia = 864e5, hoje = new Date(); hoje.setHours(0, 30, 0, 0); const L = (nome, data, mais = {}) => ({ nome, data, faixas: 1, seg: 8, gravadas: [{ indice: 0, nome: "Base", instrumento: 0 }], ...mais });
      vai("biblioteca"); MOTOR.emitir("loops", { pasta: "C:\\Loops", lista: [L("Refrão", +hoje), L("Introdução", +hoje - dia, { faixas: 3, seg: 12.5 }), L("Antiga", +new Date(2024, 2, 5)), L("Última sessão", +hoje + 1000)] });
      const linhas = () => $$("#loopList .m-row"), nomes = () => linhas().map(l => l.querySelector(".m-name span").textContent), menu = (n, titulo) => { linhas()[n].querySelector(".dd-btn").click(); [...linhas()[n].querySelectorAll(".dd-opt")].find(x => x.querySelector("b").textContent === titulo).click(); return linhas()[n]; };
      t.igual("mais recente primeiro, só o que tem nome dado pela pessoa", nomes(), ["Refrão", "Introdução", "Antiga"]); t.igual("datas", linhas().map(l => l.querySelector(".m-lado").textContent), ["Hoje, 00:30", "Ontem, 00:30", "05/03/2024"]); t.igual("detalhe", linhas()[1].querySelector("small").textContent, "3 faixas, 12,5 s");
      escreve($("#bibliotecaBusca input"), "introducao"); t.igual("busca", nomes(), ["Introdução"]); escreve($("#bibliotecaBusca input"), "zzz"); t.igual("nada", $("#loopList .t2").textContent, "Nenhum resultado"); $('#loopList [data-a="limpar"]').click(); t.igual("limpou", nomes().length, 3);
      MOTOR.limpar(); linhas()[0].querySelector('[data-a="abrir"]').click(); t.igual("com gravação por salvar, pergunta", [$("#salvarLoop").hidden, $("#loopNao").hidden, MOTOR.comandos("loop.abrir").length], [false, false, 0]); $("#loopNao").click(); t.igual("abre", [$("#salvarLoop").hidden, MOTOR.ultimo["loop.abrir"].nome], [true, "Refrão"]);
      menu(1, "Substituir").querySelector('[data-a="sim"]').click(); t.igual("por cima", [MOTOR.ultimo["loop.salvar"].nome, MOTOR.ultimo["loop.salvar"].sobrescrever], ["Introdução", true]); const c = menu(2, "Renomear").querySelector("input"); escreve(c, "Nova"); tecla("Enter", "Enter"); t.igual("renomeia", MOTOR.ultimo["loop.renomear"], { de: "Antiga", para: "Nova" });
      MOTOR.emitir("loops", { pasta: "", lista: [L("Refrão", +hoje)] }); menu(0, "Excluir").querySelector('[data-a="sim"]').click(); t.igual("exclui", MOTOR.ultimo["loop.excluir"].nome, "Refrão");
      $('[data-pagina="biblioteca"] [data-aba="gravadas"]').click(); t.igual("gravações", $$("#gravadasList .m-row").map(l => [l.querySelector(".m-name span").textContent, l.querySelector("small").textContent, l.querySelector(".m-lado").textContent]), [["Base", "Guitarra, 8 s", "Refrão"]]); escreve($("#bibliotecaBusca input"), "refrao"); t.igual("acha pelo loop", $$("#gravadasList .m-row").length, 1);
      $('[data-pagina="biblioteca"] [data-aba="musicas"]').click(); t.igual("músicas", [$("#bibliotecaBusca").hidden, $('[data-pagina="biblioteca"] .breve-vazio h2').textContent, $('[data-pagina="biblioteca"] .breve-vazio .selo').textContent], [true, "Músicas", "Em breve"]);
      $("#loopNovo").click(); await teclado("loopName"); t.igual("abre a janela, com o campo pronto, e sem nome não salva", [$("#salvarLoop").hidden, document.activeElement.dataset.e, $("#loopAdd").disabled, $("#loopNao").hidden], [false, "loopName", true, true]); escreve($("#loopName"), "Meu"); tecla("Enter", "Enter"); t.igual("salva", [MOTOR.ultimo["loop.salvar"].nome, MOTOR.ultimo["loop.salvar"].sobrescrever], ["Meu", false]); MOTOR.emitir("aviso", "loop-ja-existe"); t.ok("nome repetido: a janela fica", !$("#salvarLoop").hidden); MOTOR.emitir("loopSalvo", { nome: "Meu" }); t.ok("salvo: a janela fecha, e não há mais o que salvar", $("#salvarLoop").hidden && $("#loopNovo").hidden);
      vai("estudio"); t.igual("Estúdio", [$('[data-pagina="estudio"] h1').textContent, $('[data-pagina="estudio"] .selo').textContent, $$('[data-pagina="estudio"] button').length], ["Estúdio", "Em breve", 0]);
    }],

    ["Transmissão: ligar, dispositivo, conteúdo e nível", "", async t => {
      const U = MOTOR.ultimo, chave = $("#transmissaoLigada"), ligada = () => chave.getAttribute("aria-checked"), rotulo = () => $("#ddChamada .dd-value").textContent, liga = id => $(`[data-chave="transmissao.${id}"]`); vai("ajustes"); $('[data-aba="transmissao"]').click();
      t.igual("começa desligada, sem dispositivo", [ligada(), rotulo()], ["false", "Selecionar"]); chave.click(); t.igual("ligar usa o cabo virtual", [U.chamada, ligada(), rotulo()], ["Cabo virtual (Virtual Cable)", "true", "Cabo virtual · Virtual"]);
      chave.click(); t.igual("desligar mantém a escolha na tela", [U.chamada, ligada(), rotulo()], ["", "false", "Cabo virtual · Virtual"]); abreLista("#ddChamada", "Alto-falantes · Placa"); t.igual("escolher liga", [U.chamada, ligada()], ["Alto-falantes (Placa de som)", "true"]); chave.click(); chave.click(); t.igual("volta ao último", U.chamada, "Alto-falantes (Placa de som)");
      liga("voz").click(); t.igual("sem a voz", [U.transmissao, liga("voz").getAttribute("aria-checked")], [{ qual: "voz", v: 0 }, "false"]); liga("loops").click(); liga("loops").click(); t.igual("loops de volta", U.transmissao, { qual: "loops", v: 1 }); escreve($('[data-regua="transmissao.nivel"]'), 30); await espera(40); t.igual("nível", U.transmissao, { qual: "nivel", v: 30 });
      MOTOR.emitir("nivel", { guitarra: 0, voz: 0, saida: 0, transmissao: 0.5 }); t.ok("medidor", parseFloat($('[data-secao="transmissao"] .nivel i').style.transform.slice(7)) > 0.8, $('[data-secao="transmissao"] .nivel i').style.transform);
      await espera(1100); const d = JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "app").pop().valor); t.igual("guardado nos ajustes", [d["transmissao.voz"], d["transmissao.loops"], d["transmissao.nivel"], d["transmissao.aparelho"]], [0, 1, 30, "Alto-falantes (Placa de som)"]);
      chave.click(); MOTOR.emitir("dispositivos", { ...EXEMPLOS.dispositivos, saidas: ["Fones de ouvido (Placa de som)"], chamadaEscolha: "" }); t.igual("sem cabo virtual", $("#subChamada").textContent, "Nenhum cabo virtual detectado"); MOTOR.limpar(); chave.click(); t.igual("sem dispositivo: avisa e não liga", [MOTOR.comandos("chamada").length, ligada(), $("#toast").textContent.includes("Selecione o dispositivo de transmissão")], [0, "false", true]);
    }],

    ["Áudio: teste de saída e volume ao iniciar", "", async t => {
      vai("ajustes"); const b = $("#testarSaida"); MOTOR.limpar(); b.click(); b.click(); t.igual("um teste por vez", [MOTOR.comandos("saida.teste").length, b.textContent, b.disabled], [1, "Reproduzindo", true]); await espera(1600); t.igual("pronto de novo", [b.textContent, b.disabled], ["Reproduzir teste", false]);
      const { lerSalvos } = await import("/estado/salvos.js"); escreve($("#volGeral"), 30); await espera(30); lerSalvos({ app: JSON.stringify({ versao: 1, volume: 90, volumeAoIniciar: 0 }) }); await espera(30); t.igual("não restaura", [MOTOR.ultimo.volume, $('[data-chave="geral.volumeAoIniciar"]').getAttribute("aria-checked")], [30, "false"]); lerSalvos({ app: JSON.stringify({ versao: 1, volume: 90, volumeAoIniciar: 1 }) }); await espera(30); t.igual("restaura", MOTOR.ultimo.volume, 90);
    }],

    ["Desempenho: CPU, falhas de áudio e compensação", "", async t => {
      const S = x => { MOTOR.emitir("status", { ...EXEMPLOS.status, ...x }); return ["#cpu", "#falhas"].map(e => $(e).textContent + ["medio", "alto"].filter(c => $(e).classList.contains(c)).map(c => " " + c).join("")); };
      vai("ajustes"); $('[data-aba="desempenho"]').click(); t.igual("normal", S({}), ["6%", "0"]); t.igual("cheio", S({ cpu: 0.72, falhas: 3 }), ["72% medio", "3 medio"]); t.igual("no limite", S({ cpu: 1.4, falhas: 120 }), ["100% alto", "120 medio"]); t.igual("sem o dado", S({ cpu: undefined, falhas: undefined }), ["0%", "0"]);
      MOTOR.emitir("sincronia", MOTOR.sincronia({ guitarra: { ajuste: 131.6, total: 151, medido: 1, aparelho: true }, microfone: { ajuste: -4.2, total: 60, medido: 0, aparelho: true } })); t.igual("ajuste de agora", $("#subSincronia").textContent, "Instrumento +132 ms, voz −4 ms"); MOTOR.emitir("sincronia", MOTOR.sincronia({ microfone: { ajuste: 0, total: 60, medido: 0, aparelho: true } })); t.igual("sem ajuste", $("#subSincronia").textContent, "Alinha as gravações ao que você ouve");
    }],

    ["Interface: página inicial, tamanho e animações", "salvos=ajustes&cena=cheia", async t => {
      const app = () => $(".app").getBoundingClientRect(), H = document.documentElement; t.igual("abre na página escolhida", pagina(), "loops"); t.igual("volume não restaurado", MOTOR.ultimo.volume, 60); t.ok("sem animações", H.classList.contains("sem-animacao"));
      t.igual("ocupa a janela inteira", [Math.round(app().width), Math.round(app().height)], [innerWidth, innerHeight]); t.ok("maior", Math.abs($("#tGravar").getBoundingClientRect().height - 65) < 1, $("#tGravar").getBoundingClientRect().height);
      const w = faixa(1).querySelector(".wave"), r = w.getBoundingClientRect(); MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "parada" } : f) })); aponta(w, "pointerdown", r.left + r.width * .75, r.top + 5); aponta(w, "pointerup", r.left + r.width * .75, r.top + 5); t.ok("o ponteiro acerta o lugar", Math.abs(MOTOR.ultimo["loop.posicao"] - .75) < .005, MOTOR.ultimo["loop.posicao"]);
      $("#btnAfinador").click(); await espera(20); const j = $("#afinador .modal-box").getBoundingClientRect(); t.ok("janela no centro", Math.abs((j.left + j.right) / 2 - innerWidth / 2) < 1 && Math.abs((j.top + j.bottom) / 2 - innerHeight / 2) < 1, JSON.stringify(j)); tecla("Escape", "Escape");
      vai("ajustes"); $('[data-aba="interface"]').click(); t.igual("nas listas", [$("#ddInicio .dd-value").textContent, $("#ddTamanho .dd-value").textContent], ["Loops", "125%"]); abreLista("#ddTamanho", "100%"); t.ok("volta ao normal", Math.abs($("#tGravar").getBoundingClientRect().height - 52) < 1); t.igual("e continua ocupando a janela", Math.round(app().height), innerHeight);
      abreLista("#ddInicio", "Timbre"); t.igual("não troca de página agora", pagina(), "ajustes"); $('[data-chave="interface.semAnimacao"]').click(); t.ok("animações de volta", !H.classList.contains("sem-animacao")); await espera(1100); const d = JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "app").pop().valor); t.igual("guardado", [d.inicio, d.tamanho, d.semAnimacao, d["transmissao.voz"], d["transmissao.nivel"]], ["timbre", 100, 0, 0, 35]);
      const { lerSalvos } = await import("/estado/salvos.js"); lerSalvos({ app: JSON.stringify({ versao: 1, inicio: "inventada", tamanho: 9000 }) }); t.igual("valores estranhos não valem", [$("#ddInicio .dd-value").textContent, $("#ddTamanho .dd-value").textContent, pagina()], ["Timbre", "100%", "ajustes"]);
    }],

    ["Configuração inicial: abre na primeira vez, em 3 etapas", "salvos=novo", async t => {
      const J = $("#inicio"), q = s => J.querySelector(alvo(s)), ve = s => { const e = q(s); return !!(e && e.offsetParent); }, titulo = () => q("#etapa").textContent + ": " + q("#etapaNome").textContent, segue = () => q("#continuar").click(), sinal = i => J.querySelectorAll(".sinal-entrada .linha")[i].textContent;
      t.ok("abre sozinha", !J.hidden); t.igual("etapa 1", titulo(), "Etapa 1 de 3: Conecte o instrumento"); t.igual("botões", [ve("#fechar"), ve("#voltar"), q("#continuar").textContent], [true, false, "Continuar"]);
      MOTOR.emitir("nivel", { guitarra: .002, voz: 0, saida: 0 }); t.igual("só ruído", sinal(0), "Aguardando sinal"); MOTOR.emitir("nivel", { guitarra: .2, voz: 0, saida: 0 }); t.igual("tocando", sinal(0), "Sinal detectado−14 dB"); t.igual("o aparelho em uso", q(".sinal-entrada .xs").textContent, "Entrada · Placa"); MOTOR.emitir("nivel", { guitarra: 1, voz: 0, saida: 0 }); t.igual("no máximo", sinal(0), "Sinal alto0 dB");
      MOTOR.emitir("dispositivos", { ...structuredClone(EXEMPLOS.dispositivos), guitarraDetectada: "" }); t.igual("sem instrumento", sinal(0), "Nenhum instrumento detectado"); MOTOR.emitir("dispositivos", structuredClone(EXEMPLOS.dispositivos));
      q('[data-grupo="instrumento"] [data-v="2"]').click(); t.ok("violão: entra pelo microfone", !ve('[data-entrada="guitarra"]') && ve('[data-entrada="voz"]')); q('[data-grupo="instrumento"] [data-v="1"]').click(); t.igual("baixo", MOTOR.ultimo.instrumento, 1); t.ok("de volta à entrada", ve('[data-entrada="guitarra"]'));
      aponta(J, "mousedown"); J.dispatchEvent(new MouseEvent("mousedown", { bubbles: true })); t.ok("um clique fora não fecha", !J.hidden); MOTOR.limpar(); tecla("Digit1", "1"); t.igual("sem atalhos com a janela aberta", MOTOR.log, []);
      segue(); t.igual("etapa 2", titulo(), "Etapa 2 de 3: Selecione a saída"); q("#ddSaida .dd-btn").click(); [...J.querySelectorAll(alvo("#ddSaida .dd-opt"))][2].click(); t.igual("saída", MOTOR.ultimo.saida, "Alto-falantes (Placa de som)"); t.ok("a mesma nos Ajustes", $('[data-secao="audio"] #ddSaida').textContent.includes("Alto-falantes"));
      q("#testarSaida").click(); t.igual("teste de saída", MOTOR.comandos("saida.teste").length, 1); escreve(q('[data-regua="geral.volume"]'), 45); t.igual("Master", $("#volGeral").value, "45"); q("#voltar").click(); t.igual("volta", titulo().slice(0, 7), "Etapa 1"); segue(); segue();
      t.igual("etapa 3", titulo(), "Etapa 3 de 3: Conecte o microfone"); t.igual("fim", [ve("#fechar"), ve("#voltar"), q("#continuar").textContent], [false, true, "Concluir"]); MOTOR.emitir("nivel", { guitarra: 0, voz: .1, saida: 0 }); t.igual("voz", sinal(2), "Sinal detectado−20 dB");
      segue(); t.ok("fechou", J.hidden); t.igual("aviso", $("#toastMsg").textContent, "Configuração concluída. Escolha um preset no Palco."); await espera(1100); t.igual("não abre de novo", JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "app").pop().valor).configurado, 1);
    }],

    ["Configuração inicial: dispensada, interrompida ou de quem já usava", "salvos=novo", async t => {
      const { lerSalvos } = await import("/estado/salvos.js"), { ler } = await import("/estado/estado.js"); t.ok("aberta", !$("#inicio").hidden); t.igual("interrompida: fica por fazer", ler("geral.configurado"), 0);
      $("#inicio").querySelector(alvo("#fechar")).click(); t.ok("dispensada", $("#inicio").hidden); t.igual("não insiste", ler("geral.configurado"), 1);
      lerSalvos({ app: JSON.stringify({ versao: 1, volume: 70 }) }); t.ok("de outra versão: não abre", $("#inicio").hidden && ler("geral.configurado") === 1);
      vai("ajuda"); $("#abrirInicio").click(); t.igual("pela Ajuda, na primeira etapa", [$("#inicio").hidden, $("#etapa").textContent], [false, "Etapa 1 de 3"]); tecla("Escape", "Escape"); t.ok("Esc fecha", $("#inicio").hidden);
    }],

    ["Ajuda: assuntos, busca e caminhos", "", async t => {
      vai("ajuda"); const lista = () => $$(".ajuda .topico").filter(e => e.offsetParent).map(e => e.querySelector(".t3").textContent), abre = nome => { const e = $$(".ajuda .topico").find(x => x.querySelector(".t3").textContent === nome); e.querySelector(".topico-nome").click(); return e; };
      t.igual("página", pagina(), "ajuda"); t.igual("assuntos", lista().length, 16); const um = abre("Gravar um loop"); t.igual("aberto", [um.querySelector(".topico-nome").getAttribute("aria-expanded"), um.querySelectorAll("li").length], ["true", 5]); um.querySelector(".topico-nome").click(); t.ok("fecha", um.querySelector(".topico-corpo").hidden);
      escreve($("#ajudaBusca input"), "latencia"); t.ok("busca sem acento, no título e no texto", lista().includes("Latência alta") && lista().includes("Migrar para outro computador") && !lista().includes("Sem som"), lista().join()); escreve($("#ajudaBusca input"), "xyz"); t.igual("nada", [lista().length, !!$("#ajudaNada").offsetParent, $$(".ajuda .caixa").filter(e => e.offsetParent).length], [0, true, 0]); $("#ajudaNada button").click(); t.igual("limpar", lista().length, 16);
      const T = (await import("/aparencia/textos.js")).T.ajuda.assuntos, { PAGINAS } = await import("/telas/paginas.js"); for (const a of [...T.guia, ...T.problemas]) { vai("ajuda"); const e = abre(a.titulo); e.querySelector(".topico-corpo .bt").click(); if (a.abre) { t.ok(a.titulo + ": abre a janela", !$("#" + a.abre).hidden); tecla("Escape", "Escape"); } else { const [p, s] = a.vai.split(":"); t.ok(a.titulo + ": leva à página", p in PAGINAS && pagina() === p && (!s || $(`[data-pagina="${p}"] [data-aba="${s}"]`).classList.contains("on"))); } }
      vai("ajuda"); $("#abrirAtalhos").click(); t.ok("atalhos", pagina() === "ajustes" && $('[data-secao="atalhos"]').offsetParent); t.ok("dentro de Mais no telefone", $('[data-pagina="mais"] [data-ir="ajuda"]'));
    }],

    ["Backup: exportar, restaurar e avisos", "salvos=presets", async t => {
      vai("ajustes"); $('[data-aba="sobre"]').click(); const linha = $("#subBackup").closest(".ajuste"), hoje = new Date().toLocaleDateString("sv"), diz = () => $("#toastMsg").textContent; MOTOR.limpar();
      const { mudar, ler } = await import("/estado/estado.js"); mudar("rev.mix", 77); $("#exportarBackup").click(); const l = MOTOR.log.map(c => c.acao === "dados.salvar" ? c.valor.chave : c.acao).filter(x => x !== "param"); t.igual("guarda o que mudou antes de exportar", l.slice(-2), ["atual", "backup.exportar"]); t.igual("nome do arquivo", MOTOR.ultimo["backup.exportar"], { titulo: "Exportar backup", nome: "PowerLoop " + hoje });
      MOTOR.emitir("backupAndamento", { fazendo: "exportar", andou: .456 }); t.igual("andamento", [$("#subBackup").textContent, $("#exportarBackup").disabled, $("#restaurarBackup").disabled], ["Exportando, 46%", true, true]); MOTOR.emitir("backupAndamento", { fazendo: "", andou: 1 }); MOTOR.emitir("backupExportado", "PowerLoop.powerbackup"); t.igual("pronto", [$("#subBackup").textContent, $("#exportarBackup").disabled, diz()], ["Presets, loops, atalhos e configurações", false, "Exportado: PowerLoop.powerbackup"]);
      $("#restaurarBackup").click(); t.igual("escolher o arquivo", MOTOR.ultimo["backup.abrir"], { titulo: "Restaurar backup" }); const ficha = { nome: "x.powerbackup", criado: new Date(2026, 10, 5).getTime(), presets: 1, loops: 3 }; MOTOR.emitir("backupAberto", ficha);
      t.ok("pede confirmação", /Restaurar o backup de 05\/11\/2026, com 1 preset e 3 loops\?.*serão substituídos.*serão mantidos/.test(linha.textContent), linha.textContent); linha.querySelector('[data-a="nao"]').click(); t.ok("cancelar volta", linha.contains($("#exportarBackup"))); t.igual("nada restaurado", MOTOR.comandos("backup.restaurar").length, 0);
      MOTOR.emitir("backupAberto", ficha); linha.querySelector('[data-a="sim"]').click(); t.igual("restaura", MOTOR.comandos("backup.restaurar").length, 1); t.ok("a linha volta", linha.contains($("#restaurarBackup"))); MOTOR.emitir("backupAndamento", { fazendo: "restaurar", andou: .5 }); t.igual("restaurando", $("#subBackup").textContent, "Restaurando, 50%"); MOTOR.emitir("backupAndamento", { fazendo: "", andou: 1 });
      const { atalhos } = await import("/estado/atalhos.js"), { predefinicoes, usar } = await import("/estado/predefinicoes.js"); usar(0); atalhos.local.tap = "KeyX";
      MOTOR.emitir("dadosRestaurados", { atual: JSON.stringify({ knobs: { "rev.mix": 12 }, grupos: {}, pedais: { "fuzz.on": true }, bpm: 140 }), predefinicoes: JSON.stringify([{ nome: "Do backup", estado: { knobs: {}, grupos: {}, pedais: {} } }]), app: JSON.stringify({ versao: 1, volume: 33, tamanho: 110 }) });
      t.igual("som, presets, ajustes e atalhos", [ler("rev.mix"), ler("fuzz.on"), ler("bateria.bpm"), predefinicoes.lista.map(p => p.nome), predefinicoes.emUso, ler("geral.volume"), ler("interface.tamanho"), atalhos.local.tap], [12, 1, 140, ["Do backup"], -1, 33, 110, "KeyT"]); t.igual("backup sem os de fábrica: não entram depois", JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "fabrica").pop().valor).length, 8); t.igual("aviso", diz(), "Backup restaurado"); t.igual("continua na página", pagina(), "ajustes");
      MOTOR.emitir("aviso", "backup-invalido"); t.igual("arquivo inválido", diz(), "Arquivo de backup inválido");
    }],

    ["Diagnóstico e licenças", "", async t => {
      const hoje = new Date().toLocaleDateString("sv"), quer = { titulo: "Salvar diagnóstico", nome: "PowerLoop diagnóstico " + hoje }; vai("ajustes"); $('[data-aba="sobre"]').click(); $("#salvarDiagnostico").click(); t.igual("diagnóstico em Sobre", MOTOR.comandos("diagnostico.salvar"), [quer]); vai("ajuda"); $('[data-pagina="ajuda"] #salvarDiagnostico').click(); t.igual("e na Ajuda", MOTOR.comandos("diagnostico.salvar"), [quer, quer]); MOTOR.emitir("arquivoSalvo", "d.txt"); t.igual("aviso", $("#toastMsg").textContent, "Exportado: d.txt");
      vai("ajustes"); $("#verLicencas").click(); const J = $("#licencas.modal"), itens = () => [...J.querySelectorAll(".topico")]; for (let i = 0; i < 100 && !itens().length; i++) await espera(10); t.ok("lista", !J.hidden && itens().length > 15, itens().length); t.ok("cada uma com licença e texto", itens().every(e => e.querySelector(".xs").textContent && e.querySelector("pre").textContent.length > 500)); const g = itens()[0]; g.querySelector("button").click(); t.ok("Geist", g.textContent.includes("SIL Open Font License") && !g.querySelector(".topico-corpo").hidden);
      tecla("Escape", "Escape"); $("#verLicencas").click(); await espera(30); t.igual("abrir de novo não repete", itens().length, new Set(itens().map(e => e.querySelector(".t3").textContent)).size);
    }],

    ["Afinador: a corda mais próxima fica marcada", "", async t => {
      const cordas = () => $$("#afCordas > *").map(e => e.textContent + (e.classList.contains("on") ? "*" : "")).join(" "), le = (nota, oitava, cents) => MOTOR.emitir("afinador", { ok: true, nota, oitava, cents, freq: 100 });
      $("#btnAfinador").click(); await espera(20); t.igual("sem som, nenhuma", cordas(), "E2 A2 D3 G3 B3 E4"); le(9, 2, -12); t.igual("lá", cordas(), "E2 A2* D3 G3 B3 E4"); le(0, 3, 0); t.igual("dó: a mais perto é a ré", cordas(), "E2 A2 D3* G3 B3 E4"); le(4, 5, 0); t.igual("acima da última", cordas(), "E2 A2 D3 G3 B3 E4*");
      tecla("Escape", "Escape"); abreLista("#ddInst", "Baixo"); $("#btnAfinador").click(); await espera(20); t.igual("baixo", cordas(), "E1 A1 D2 G2"); le(7, 2, 3); t.igual("sol", cordas(), "E1 A1 D2 G2*"); for (let i = 0; i < 9; i++) MOTOR.emitir("afinador", { ok: false }); t.igual("o som parou", cordas(), "E1 A1 D2 G2");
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
      vai("presets"); $("#presetNovo").click(); await teclado("presetName"); t.igual("campo do nome", document.activeElement.dataset.e, "presetName"); MOTOR.limpar(); tecla("Digit1", "1"); tecla("Space", " "); t.igual("digitando um nome", MOTOR.log.map(c => c.acao), []);
      MOTOR.emitir("atalho", "rec1"); t.igual("atalho global", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
      tecla("Escape", "Escape"); t.ok("Esc fecha o campo", !$("#presetName").offsetParent); $("#volGeral").focus(); MOTOR.limpar(); tecla("Digit1", "1"); t.igual("depois de mexer no Master", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
    }],

    ["Páginas: uma por vez, com o menu marcado", "", async t => {
      t.igual("começa em", pagina(), "palco"); vai("timbre");
      for (const p of ["palco", "loops", "ritmo", "voz", "presets", "biblioteca", "estudio", "ajustes", "mais", "timbre"]) { vai(p); t.igual(p, [pagina(), $$(".nav [aria-current]").map(b => b.dataset.ir).join()], [p, p]); }
      const corpo = $(".corpo"); vai("ajustes"); $('[data-aba="atalhos"]').click(); corpo.scrollTop = 200; const altura = corpo.scrollTop; vai("loops"); vai("ajustes"); t.ok("volta na mesma altura", altura > 0 && corpo.scrollTop === altura, corpo.scrollTop);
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
      MOTOR.limpar(); $("#tTocar").click(); $("#tDesfazer").click(); $("#tBateria").click(); $("#tMetro").click(); $("#tMais").click(); t.igual("compasso e tempo", $$("#tBatidas > *").map(e => e.tagName === "B" ? e.textContent : +e.classList.contains("on")), ["1", 0, 0, 1, 0]); t.igual("comandos", MOTOR.log.map(c => c.acao), ["loop.tocarTudo", "loop.desfazer", "bateria.tocar", "loop.metronomo", "bateria.bpm"]);
      t.igual("andamento", [$("#tBpm").textContent, $("#bpm").textContent], ["93 BPM", "93"]); t.ok("metrônomo nos dois lugares", $("#tMetro").classList.contains("on") && $("#btnMetro").classList.contains("on"));
      const c = tudo("vazia"); c.faixas[0] = { ...c.faixas[0], estado: "contagem", contagem: 3 }; MOTOR.emitir("transporte", c); t.igual("contagem", $("#tPosicao").textContent, "3");
    }],

    ["Barra superior: presets, latência e instrumento", "salvos=antigo", async t => {
      const nome = () => $("#presetNome").textContent, S = x => { MOTOR.emitir("status", { ...EXEMPLOS.status, ...x }); return $("#latencia").textContent; };
      t.igual("nenhum em uso", nome(), "Selecionar preset"); escreve($("#presetName"), "Solo"); $("#presetAdd").click(); t.igual("o salvo fica em uso", nome(), "Solo");
      $("#presetProximo").click(); t.igual("próximo dá a volta", nome(), "Base"); $("#presetAnterior").click(); t.igual("anterior", nome(), "Solo"); t.igual("marcado na lista", $$("#presetList .cartao").map(l => l.classList.contains("on")), [false, true]);
      t.igual("latência", [S({}), S({ atrasoMs: 38.4 }), S({ ligado: false }), S({ entrada: "" })], ["20 ms", "38 ms", "Saída indisponível", "Sem instrumento"]); t.igual("em Desempenho", $("#latenciaTotal").textContent, "Sem instrumento");
      abreLista("#ddInst", "Baixo"); t.igual("instrumento nos dois lugares", [MOTOR.ultimo.instrumento, $("#ddInstrumento .dd-value").textContent], [1, "Baixo"]);
    }],

    ["Atalho antigo de Play agora é o Mudo da faixa", "salvos=antigo", async t => {
      MOTOR.limpar(); tecla("KeyQ", "q"); t.igual("Q", MOTOR.log, [{ acao: "faixa.mudo", valor: { id: 1, v: true } }]);
    }],

    ["Trocar um atalho", "", async t => {
      vai("ajustes"); $('[data-aba="atalhos"]').click();
      const linha = $$(".m-key").find(l => l.firstElementChild.textContent === "Gravar faixa 1");
      linha.querySelector('[data-tipo="local"]').click(); tecla("KeyJ", "j");
      const v = MOTOR.comandos("dados.salvar").filter(x => x.chave === "atalhos").pop(); t.igual("salvo", JSON.parse(v.valor).rec1, "KeyJ");
      MOTOR.limpar(); tecla("Digit1", "1"); tecla("KeyJ", "j"); t.igual("só o novo", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
      t.igual("na tela", $('#pistas [data-atalho="rec1"]').textContent, "J");
      linha.isConnected || t.ok("a lista foi redesenhada", true); const g = $$(".m-key").find(l => l.firstElementChild.textContent === "Virada").querySelector('[data-tipo="global"]'); g.click(); tecla("KeyU", "u"); t.igual("global sem Ctrl ou Alt", $("#toastMsg").textContent, "Atalhos globais exigem Ctrl ou Alt"); vai("timbre"); MOTOR.limpar(); tecla("KeyJ", "j"); t.igual("sair da página cancela a espera", MOTOR.log.map(c => c.acao), ["faixa.rec"]);
    }],

    ["Faixas: adicionar, apagar, remover e desfazer", "", async t => {
      t.igual("começa com 4", MOTOR.comandos("faixa.nova").map(v => v.id), [1, 2, 3, 4]); MOTOR.limpar();
      $("#addTrack").click(); t.igual("nova", MOTOR.ultimo["faixa.nova"], { id: 5 });
      MOTOR.emitir("transporte", MOTOR.transporte({ faixas: [1, 2, 3, 4, 5].map(id => ({ id, estado: id === 2 ? "tocando" : "vazia", instrumento: 0, gravado: 0, contagem: 0 })) })); abreLista('.track[data-id="2"] .mais-acoes', "Apagar gravação"); t.igual("apagar", MOTOR.ultimo["faixa.apagar"], { id: 2 });
      aponta(faixa(3).querySelector(".grava"), "pointerdown"); t.igual("rec", MOTOR.ultimo["faixa.rec"].id, 3);
      faixa(1).querySelector(".mais-acoes .dd-btn").click(); t.igual("vazia: nada para apagar", [...faixa(1).querySelectorAll(".mais-acoes .dd-opt b")].map(e => e.textContent), ["Remover faixa"]); faixa(1).querySelector(".mais-acoes .dd-opt").click(); t.igual("remover", MOTOR.ultimo["faixa.remover"], { id: 1 });
      t.igual("renumerou", $$(".t-num").map(e => e.textContent), ["1", "2", "3", "4"]); t.igual("nomes", $$(".t-input").map(e => e.value), ["Faixa 1", "Faixa 2", "Faixa 3", "Faixa 4"]);
      $("#toastBtn").click(); t.igual("desfazer", MOTOR.ultimo["faixa.restaurar"], { id: 1 }); t.igual("voltou no lugar", faixa(1).dataset.id, "1");
      abreLista('.track[data-id="2"] .t-inst', "Baixo"); t.igual("instrumento", MOTOR.ultimo["faixa.instrumento"], { id: 2, v: 1 });
      escreve($('.track[data-id="2"] .t-vol input'), 80); await espera(40); t.igual("volume", MOTOR.ultimo["faixa.vol"], { id: 2, v: 80 });
    }],

    ["Salvar o loop", "cena=cheia", async t => {
      escreve(faixa(1).querySelector(".t-input"), "Base"); faixa(2).querySelector(".b-mute").click(); abreLista("#ddInst", "Guitarra");
      $("#btnSaveLoop").click(); t.igual("abre a janela, na mesma página", [pagina(), $("#salvarLoop").hidden], ["palco", false]); $("#loopAdd").click(); escreve($("#loopName"), "última sessão"); $("#loopAdd").click(); t.igual("sem nome ou com o nome da cópia do programa: não salva", MOTOR.comandos("loop.salvar").length, 0); escreve($("#loopName"), "Meu loop"); $("#loopAdd").click(); const v = MOTOR.ultimo["loop.salvar"];
      t.igual("nome", v.nome, "Meu loop"); t.igual("sem sobrescrever", v.sobrescrever, false);
      t.igual("faixas", v.faixas, [{ id: 1, nome: "Base", vol: 50, mudo: false }, { id: 2, nome: "Faixa 2", vol: 50, mudo: true }, { id: 3, nome: "Faixa 3", vol: 50, mudo: false }, { id: 4, nome: "Faixa 4", vol: 50, mudo: false }]);
      t.igual("bateria", v.extra.bateria, { knobs: { "bateria.volume": 60 }, grupos: { bateriaModo: 2, bateriaEstilo: 0 }, padrao: ["1000000010100000", "0000100000001000", "1010101010101010"], bpm: 92 });
    }],

    ["Abrir um loop salvo", "", async t => {
      vai("biblioteca"); $$("#loopList .m-row")[0].querySelector('[data-a="abrir"]').click(); t.igual("pede o loop", MOTOR.ultimo["loop.abrir"].nome, "Refrão");
      MOTOR.emitir("loopAberto", { nome: "Refrão", faixas: [{ id: 104, nome: "Base", vol: 65, mudo: false, instrumento: 0 }, { id: 105, nome: "Linha", vol: 30, mudo: true, instrumento: 1 }],
        extra: { bateria: { knobs: { "bateria.volume": 25 }, grupos: { bateriaModo: 2, bateriaEstilo: 2 }, padrao: ["1111000000000000", "0000000000000000", "0000000000000001"], bpm: 71 } } });
      await espera(60);
      t.igual("faixas", $$(".t-input").map(e => e.value), ["Base", "Linha"]); t.igual("mudo", $$(".track .b-mute").map(e => e.classList.contains("on")), [false, true]);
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

    ["Toque: rolar a página não leva o marcador, e um segundo dedo não atrapalha", "cena=cheia", async t => {
      const dedo = (el, tipo, x, y, id = 1) => el.dispatchEvent(new PointerEvent(tipo, { bubbles: true, cancelable: true, button: 0, pointerId: id, pointerType: "touch", clientX: x, clientY: y }));
      vai("loops"); MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "parada" } : f) }));
      const w = faixa(1).querySelector(".wave"), r = w.getBoundingClientRect(), pos = () => +$("#tracks").style.getPropertyValue("--pos"), em = x => r.left + r.width * x, y = r.top + 10; MOTOR.limpar();
      dedo(w, "pointerdown", em(.8), y); t.igual("encostar não move", pos(), .25); dedo(w, "pointercancel", em(.8), y + 40); t.igual("rolou: nada mudou", [pos(), MOTOR.comandos("loop.posicao")], [.25, []]);
      dedo(w, "pointerdown", em(.8), y); dedo(w, "pointerup", em(.8), y); t.ok("tocar leva até ali", Math.abs(MOTOR.ultimo["loop.posicao"] - .8) < .01, MOTOR.ultimo["loop.posicao"]);
      dedo(w, "pointerdown", em(.2), y); dedo(w, "pointerdown", em(.9), y, 2); dedo(w, "pointermove", em(.95), y, 2); dedo(w, "pointermove", em(.4), y); dedo(w, "pointerup", em(.95), y, 2); dedo(w, "pointerup", em(.4), y); t.ok("arrastar segue o primeiro dedo", Math.abs(MOTOR.ultimo["loop.posicao"] - .4) < .01, MOTOR.ultimo["loop.posicao"]);
      const d = $('.knob[data-p="rev.mix"] .k-dial'), antes = MOTOR.param["rev.mix"]; dedo(d, "pointerdown", 0, 200); dedo(d, "pointerdown", 0, 400, 2); dedo(d, "pointermove", 0, 390, 2); dedo(d, "pointermove", 0, 190); dedo(d, "pointerup", 0, 190); await espera(40); t.ok("botão giratório também", Math.abs(MOTOR.param["rev.mix"] - antes - 6) < .1, MOTOR.param["rev.mix"] - antes);
      t.ok("alças mais largas com o dedo", document.documentElement.classList.contains("toque")); aponta(d, "pointerdown"); aponta(d, "pointerup"); t.ok("e normais com o mouse", !document.documentElement.classList.contains("toque"));
      const menu = el => { const e = new MouseEvent("contextmenu", { bubbles: true, cancelable: true }); el.dispatchEvent(e); return e.defaultPrevented; }; t.igual("segurar o dedo não abre o menu do navegador, só em texto", [menu(w), menu($("#presetNome")), menu(faixa(1).querySelector(".t-input"))], [true, true, false]);
      $("#ddInst .dd-btn").click(); dedo(w, "pointerdown", em(.5), y); dedo(w, "pointercancel", em(.5), y); t.ok("tocar fora fecha a lista", $("#ddInst .dd-panel").hidden);
    }],

    ["Corte com zoom: as alças fora da vista não alargam a página", "cena=cheia", async t => {
      vai("loops"); const c = $(".corpo"), sobra = () => c.scrollWidth - c.clientWidth; faixa(1).querySelector(".b-cut").click(); for (let i = 0; i < 5; i++) faixa(1).querySelector(".b-zin").click(); await espera(20);
      t.igual("alça do fim escondida, página na largura certa", [faixa(1).querySelector(".w-fim").hidden, sobra()], [true, 0]); faixa(1).querySelector(".b-ztudo").click(); t.igual("volta com a gravação inteira", faixa(1).querySelector(".w-fim").hidden, false);
      const nome = faixa(2).querySelector(".t-input"), w = faixa(2).querySelector(".wave"); MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "parada" } : f) })); nome.focus(); aponta(w, "pointerdown", 400, 300); aponta(w, "pointerup", 400, 300); t.ok("tocar na onda sai do nome que estava sendo escrito", document.activeElement !== nome);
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
      $$("#drStyles .estilo")[1].click(); t.igual("estilo Pop", MOTOR.ultimo["bateria.padrao"], [321, 4112, 21845]);
      $$("#steps .cell")[1].click(); t.igual("um passo", MOTOR.ultimo["bateria.padrao"][0], 323);
      aba("bateria.modo", 1).click(); t.igual("Metrônomo", MOTOR.ultimo["bateria.modo"], 1); $("#drPlay").click(); t.igual("play", MOTOR.log.slice(-1)[0].acao, "bateria.tocar");
      t.igual("delay mostra o andamento", $(".p-delay .sync").textContent.trim(), "91 BPM");
    }],

    ["Voz e amplificador", "", async t => {
      const P = MOTOR.param; $("#vozMudoFs").click(); t.igual("mudo", P["voz.mudo"], 1); $("#vozOuvirFs").click(); t.igual("ouvir no fone", P["voz.fone"], 1); $("#voiceFs").click(); t.igual("efeitos", P["voz.on"], 0);
      aba("voz.harmonia", 3).click(); t.igual("harmonia", P["voz.harmonia"], 3); aba("voz.zoeira", 2).click(); regua("voz.volume", 20); await espera(40); t.igual("régua", P["voz.volume"], 20); t.igual("modificador", P["voz.zoeira"], 2);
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

    ["Pedaleira: adicionar, abrir, restaurar e remover", "", async t => {
      const nomes = () => $$("#cadeia > *").map(e => e.querySelector(".mini-nome").textContent), aberto = () => $$(".tablado > .pedal").filter(e => !e.hidden).map(e => e.querySelector("h2").textContent).join() || ($(".amp").hidden ? "" : "amp"), item = id => $(`[data-pedal="${id}"]`), P = MOTOR.param;
      vai("timbre"); t.igual("começa com", nomes(), ["Noise Gate", "Compressor", "Distorção", "Chorus", "Delay", "Reverb"]); t.igual("aberto", aberto(), "Noise Gate");
      item("wah").click(); await espera(30); t.igual("adicionou no lugar certo, ligado e aberto", [nomes().slice(0, 3), P["wah.on"], aberto(), item("wah").title], [["Noise Gate", "Wah Wah", "Compressor"], 1, "Wah Wah", "Na cadeia"]);
      gira('.knob[data-p="wah.sens"]', 50); aba("wah.modo", 1).click(); await espera(30); t.ok("mudou", P["wah.sens"] !== 60 && P["wah.modo"] === 1); $("#pedalRestaurar").click(); await espera(30); t.igual("restaurou", [P["wah.sens"], P["wah.modo"], P["wah.on"]], [60, 0, 1]);
      $("#pedalTirar").click(); await espera(30); t.igual("removeu e desligou", [nomes().includes("Wah Wah"), P["wah.on"], aberto()], [false, 0, "Compressor"]);
      $("#cadeia .p-chorus .mini-corpo").click(); t.igual("clicar abre, sem ligar", [aberto(), P["chorus.on"]], ["Chorus", 0]); $("#cadeia .p-chorus .pisa").click(); t.igual("pisar liga", P["chorus.on"], 1);
      $("#abrirAmp").click(); t.igual("amplificador, fora da fila", [aberto(), $$("#cadeia .sel").length], ["amp", 0]); $("#fecharAmp").click(); t.igual("volta para o pedal que estava aberto", aberto(), "Chorus"); $("#abrirAmp").click(); MOTOR.emitir("atalho", "pedal.fuzz"); await espera(20); t.ok("ligar por atalho põe na cadeia", nomes().includes("Fuzz") && P["fuzz.on"] === 1); MOTOR.emitir("atalho", "pedal.fuzz"); t.ok("desligar por atalho não tira", nomes().includes("Fuzz") && P["fuzz.on"] === 0);
      const d = $('.knob[data-p="amp.ganho"] .k-dial'); d.focus(); tecla("ArrowUp", "ArrowUp"); tecla("ArrowUp", "ArrowUp", { shiftKey: true }); await espera(30); t.igual("pelo teclado", [P["amp.ganho"], $('.knob[data-p="amp.ganho"] .k-val').textContent], [63.1, "63"]);
      escreve($("#presetName"), "Com fuzz"); $("#presetAdd").click(); item("rev").click(); $("#pedalTirar").click(); item("eco").click(); await espera(20); tecla("F1", "F1"); await espera(60); t.igual("o preset guarda a cadeia, ligados ou não", nomes(), ["Noise Gate", "Compressor", "Fuzz", "Distorção", "Chorus", "Delay", "Reverb"]); t.igual("e desliga o que saiu", P["eco.on"], 0);
    }],

    ["Palco: presets, pedais e faixas", "salvos=antigo&cena=cheia", async t => {
      const P = MOTOR.param, cartoes = () => $$("#timbres .preset"); t.igual("presets", [cartoes().length, cartoes()[0].querySelector(".t3").textContent, cartoes()[0].querySelector(".key").textContent], [2, "Base", "F1"]);
      cartoes()[0].click(); await espera(60); t.igual("carregou", [P["dist.on"], P["wah.on"], $("#presetNome").textContent, cartoes()[0].classList.contains("on")], [1, 0, "Base", true]); t.igual("pedais do preset", $$("#efeitos .mini-nome").map(e => e.textContent), ["Noise Gate", "Distorção", "Reverb"]);
      $("#efeitos .p-dist .pisa").click(); t.igual("pisou", [P["dist.on"], $("#efeitos .p-dist").classList.contains("off"), $("#cadeia .p-dist").classList.contains("off")], [0, true, true]); $("#efeitos .p-dist").click(); t.igual("clicar no corpo também liga", P["dist.on"], 1);
      t.igual("faixas", $$("#pistas .pista:not(.vago)").map(e => [e.querySelector("h3").textContent, e.querySelector(".situacao").textContent]), [["Faixa 1", "Reproduzindo"], ["Faixa 2", "Reproduzindo"], ["Faixa 3", "Gravando 0:03"], ["Faixa 4", "Vazia"]]); t.ok("onda", $("#pistas .pista .onda > svg"));
      MOTOR.limpar(); aponta($$("#pistas .grava")[3], "pointerdown"); t.igual("gravar na 4", MOTOR.comandos("faixa.rec").map(v => v.id), [4]); cartoes()[1].click(); await teclado("presetName"); t.igual("lugar vago salva um preset", [$("#salvar").hidden, document.activeElement.dataset.e], [false, "presetName"]); tecla("Escape", "Escape");
      vai("palco"); $$('[data-pagina="palco"] [data-ir]').forEach((b, i) => { b.click(); t.igual("atalho " + i, pagina(), ["presets", "timbre", "loops"][i]); });
    }],

    ["Exportar o loop em WAV", "cena=cheia", async t => {
      vai("loops"); MOTOR.limpar(); $("#loopExportar .dd-btn").click(); t.igual("opções", $$("#loopExportar .dd-opt b").map(e => e.textContent), ["Loop completo", "Faixas separadas"]); $$("#loopExportar .dd-opt")[0].click();
      escreve(faixa(1).querySelector(".t-input"), "Base"); abreLista("#loopExportar", "Faixas separadas");
      t.igual("comandos", MOTOR.comandos("loop.exportar").map(v => [v.nome, v.separadas, v.titulo, v.faixas.map(f => f.id + f.nome)]), [["Loop atual", false, "Exportar loop", ["1Faixa 1", "2Faixa 2", "3Faixa 3", "4Faixa 4"]], ["Loop atual", true, "Pasta de destino", ["1Base", "2Faixa 2", "3Faixa 3", "4Faixa 4"]]]);
      t.igual("o botão não muda de nome", $("#loopExportar .dd-value").textContent, "Exportar"); MOTOR.emitir("loopExportado", "Refrão.wav"); t.ok("avisa", document.body.textContent.includes("Exportado: Refrão.wav"));
      MOTOR.emitir("loopAberto", { nome: "Refrão", faixas: [{ id: 21, nome: "Riff", vol: 50, mudo: false, instrumento: 0 }] }); await espera(20); MOTOR.limpar(); MOTOR.emitir("transporte", MOTOR.transporte({ dur: 4, faixas: [{ id: 21, estado: "tocando", instrumento: 0, gravado: 0, contagem: 0 }] })); abreLista("#loopExportar", "Loop completo"); t.igual("nome do loop aberto", MOTOR.comandos("loop.exportar")[0].nome, "Refrão");
      $("#btnNovo").click(); if (!$("#salvarLoop").hidden) $("#loopNao").click(); MOTOR.emitir("transporte", MOTOR.transporte({ dur: 0, faixas: [] })); t.ok("sem gravação: desligado", $("#loopExportar .dd-btn").disabled);
    }],

    ["Volume do metrônomo: próprio, fora dos presets e guardado com os ajustes", "salvos=0.3.1", async t => {
      vai("ritmo"); t.igual("de fábrica", [$('[data-regua="metronomo.volume"]').value, MOTOR.ultimo["metronomo.volume"]], ["80", 80]); MOTOR.limpar();
      regua("metronomo.volume", 30); await espera(40); t.igual("comando", [MOTOR.ultimo["metronomo.volume"], MOTOR.ultimo["bateria.volume"]], [30, 41]);
      await espera(1100); const d = Object.fromEntries(MOTOR.comandos("dados.salvar").map(x => [x.chave, JSON.parse(x.valor)])); t.igual("guardado nos ajustes", [d.app && d.app.metronomo, JSON.stringify(d.atual || {}).includes("metronomo")], [30, false]);
      const { lerSalvos } = await import("/estado/salvos.js"); lerSalvos({ app: JSON.stringify({ versao: 1, volume: 50, metronomo: 62 }) }); await espera(40); t.igual("volta ao abrir", MOTOR.ultimo["metronomo.volume"], 62);
      lerSalvos({ app: JSON.stringify({ versao: 1, volume: 50 }) }); await espera(40); t.igual("ajustes da 0.4.2: fica como está", MOTOR.ultimo["metronomo.volume"], 62);
    }],

    ["Loop novo: com gravação por salvar, pergunta antes", "cena=cheia", async t => {
      const J = $("#salvarLoop"), limpas = () => $$(".track").map(e => e.dataset.estado); vai("loops"); t.ok("avisa que falta salvar", !$("#loopPorSalvar").hidden && $("#btnSaveLoop").classList.contains("forte")); MOTOR.limpar(); $("#btnNovo").click(); t.igual("pergunta, com a cópia de segurança já pedida", [J.hidden, $("#loopNao").hidden, MOTOR.log.map(c => c.acao).filter(a => a.startsWith("loop."))], [false, false, []]); tecla("Escape", "Escape"); t.igual("cancelou", [J.hidden, $$(".track").length], [true, 4]);
      $("#btnNovo").click(); $("#loopNao").click(); t.igual("não salvar: começa outro", [J.hidden, MOTOR.log.map(c => c.acao).filter(a => a !== "faixa.vol"), limpas(), $("#loopNome").textContent], [true, ["loop.reiniciar", "faixa.nova", "faixa.nova", "faixa.nova", "faixa.nova", "loop.lista"], ["vazia", "vazia", "vazia", "vazia"], "Loop atual"]); t.ok("vazio: nada para salvar", $("#btnSaveLoop").disabled && $("#loopPorSalvar").hidden);
      MOTOR.limpar(); $("#btnNovo").click(); t.igual("vazio: não pergunta", [J.hidden, MOTOR.log[0].acao], [true, "loop.reiniciar"]);
    }],

    ["Salvar antes de começar outro loop, e o que muda depois de salvar", "cena=cheia", async t => {
      const J = $("#salvarLoop"), falta = () => !$("#loopPorSalvar").hidden, parado = () => MOTOR.emitir("transporte", MOTOR.transporte({ faixas: MOTOR.transporte().faixas.map(f => f.id === 3 ? { ...f, estado: "tocando" } : f) })); parado(); vai("loops"); MOTOR.emitir("loopSalvo", { nome: "Outra" }); t.igual("salvo: sem aviso", [falta(), $("#loopNome").textContent], [false, "Outra"]); faixa(1).querySelector(".b-mute").click(); await espera(2300); t.ok("mudou depois de salvar: avisa", falta()); $("#btnSaveLoop").click(); t.igual("oferece substituir", [$("#linhaDoLoop").hidden, $("#loopEmUso").textContent], [false, "Outra"]); $("#loopTrocar").click(); t.igual("substitui", [MOTOR.ultimo["loop.salvar"].nome, MOTOR.ultimo["loop.salvar"].sobrescrever], ["Outra", true]); MOTOR.emitir("loopSalvo", { nome: "Outra" }); t.igual("salvou", [J.hidden, falta()], [true, false]);
      faixa(1).querySelector(".b-mute").click(); $("#btnNovo").click(); escreve($("#loopName"), "Ideia"); $("#loopAdd").click(); t.igual("novo loop: salva com o nome e espera a resposta", [MOTOR.ultimo["loop.salvar"].nome, J.hidden, $$(".track").every(e => e.dataset.estado === "vazia")], ["Ideia", false, false]); MOTOR.emitir("loopSalvo", { nome: "Ideia" }); t.igual("salvou: segue para o loop novo", [J.hidden, $("#loopNome").textContent, $$(".track").every(e => e.dataset.estado === "vazia")], [true, "Loop atual", true]);
    }],

    ["Fechar loop: pergunta, mostra os salvos e começa ou abre outro", "cena=cheia", async t => {
      const S = nome => ({ nome, data: 3, faixas: 3, seg: 4.8, gravadas: [] }), ve = e => e.getClientRects().length > 0, titulo = () => $("#loopNome").textContent, aVista = () => ["tracks", "addTrack", "btnSaveLoop", "btnFechar", "btnNovo", "salvos"].filter(x => ve($("#" + x)));
      vai("loops"); MOTOR.emitir("loops", { pasta: "", lista: [S("Refrão"), S("Ponte")] }); t.igual("aberto", aVista(), ["tracks", "addTrack", "btnSaveLoop", "btnFechar", "btnNovo"]);
      $("#btnFechar").click(); t.igual("por salvar: pergunta", [$("#salvarLoop").hidden, titulo()], [false, "Loop atual"]); MOTOR.limpar(); $("#loopNao").click(); t.igual("fechou", [titulo(), $("#loopResumo").textContent, aVista(), MOTOR.log[0].acao], ["Loops", "Nenhum loop aberto", ["btnNovo", "salvos"], "loop.reiniciar"]);
      t.igual("os salvos", $$("#salvosList .m-name span").map(e => e.textContent), ["Refrão", "Ponte"]); $$('#salvosList [data-a="abrir"]')[1].click(); t.igual("abre outro, sem perguntar", [MOTOR.ultimo["loop.abrir"].nome, $("#salvarLoop").hidden], ["Ponte", true]);
      const abriu = { nome: "Ponte", faixas: [{ id: 91, nome: "Base", vol: 50, mudo: false, instrumento: 0 }] }, toca = () => MOTOR.emitir("transporte", MOTOR.transporte({ dur: 4, faixas: [{ id: 91, estado: "tocando", instrumento: 0, gravado: 0, contagem: 0 }] })); MOTOR.emitir("loopAberto", abriu); toca(); t.igual("aberto", [titulo(), aVista().includes("salvos"), aVista().includes("tracks")], ["Ponte", false, true]);
      $("#btnFechar").click(); t.igual("salvo: fecha direto", [$("#salvarLoop").hidden, titulo()], [true, "Loops"]); $("#btnNovo").click(); t.igual("novo loop", [titulo(), $$(".track").length, aVista()], ["Loop atual", 4, ["tracks", "addTrack", "btnSaveLoop", "btnNovo"]]);
      MOTOR.emitir("loopAberto", abriu); toca(); vai("loops"); $("#btnFechar").click(); const id = MOTOR.ultimo["faixa.nova"].id - 3; MOTOR.emitir("transporte", MOTOR.transporte({ dur: 0, faixas: [{ id, estado: "gravando", instrumento: 0, gravado: .2, contagem: 0 }] })); t.igual("gravar com o loop fechado começa outro", [titulo(), aVista().includes("tracks")], ["Loop atual", true]);
    }],

    ["Faixa de voz: nome, instrumento, Palco e microfone", "", async t => {
      const A = MOTOR.ultimo, nomes = () => $$(".track .t-input").map(e => e.value), F = i => ({ id: i, estado: i === 1 ? "tocando" : "vazia", instrumento: i > 4 ? 3 : 0, gravado: 0, contagem: 0 }); vai("loops"); $("#addVoz").click(); $("#addVoz").click();
      t.igual("nomes", nomes().slice(4), ["Voz", "Voz 2"]); t.igual("no motor", MOTOR.comandos("faixa.instrumento"), [{ id: 5, v: 3 }, { id: 6, v: 3 }]); t.igual("na faixa", faixa(5).querySelector(".t-inst .dd-value").textContent, "Voz");
      t.igual("Palco antes de gravar: um convite só", $$("#pistas .pista").length, 1); MOTOR.emitir("transporte", MOTOR.transporte({ dur: 4, faixas: [1, 2, 3, 4, 5, 6].map(F) })); t.igual("depois: a próxima e as de voz", $$("#pistas .pista h3").map(e => e.textContent), ["Faixa 1", "Faixa 2", "Voz", "Voz 2"]);
      const rec = () => aponta(faixa(5).querySelector(".grava"), "pointerdown"), quantas = () => MOTOR.comandos("faixa.rec").length; rec(); t.igual("grava", A["faixa.rec"].id, 5); $("#vozMudoFs").click(); rec(); t.igual("em mudo: avisa e não grava", [quantas(), $("#toastMsg").textContent, $("#toastBtn").textContent], [1, "Microfone em mudo", "Ativar"]); $("#toastBtn").click(); rec(); t.igual("ativou: grava", [quantas(), MOTOR.param["voz.mudo"]], [2, 0]);
      abreLista('[data-pagina="voz"] #ddVoz', "Nenhum"); rec(); t.igual("sem microfone: avisa e não grava", [quantas(), $("#toastMsg").textContent], [2, "Nenhum microfone selecionado"]); $("#toastBtn").click(); t.igual("leva à página Voz", pagina(), "voz"); aponta(faixa(2).querySelector(".grava"), "pointerdown"); t.igual("a guitarra grava sem microfone", quantas(), 3);
    }],

    ["Fechar o programa: com gravação por salvar, pede o nome antes", "cena=cheia", async t => {
      const J = $("#salvarLoop"), F = () => MOTOR.comandos("programa.fechar"); MOTOR.limpar(); MOTOR.emitir("fechar"); t.igual("pergunta", [J.hidden, F()], [false, []]); tecla("Escape", "Escape"); t.igual("desistiu: continua aberto", [J.hidden, F()], [true, [false]]);
      MOTOR.limpar(); MOTOR.emitir("fechar"); escreve($("#loopName"), "Ideia"); $("#loopAdd").click(); t.igual("espera salvar", [MOTOR.ultimo["loop.salvar"].nome, F()], ["Ideia", []]); MOTOR.emitir("loopSalvo", { nome: "Ideia" }); t.igual("salvou: fecha", F(), [true]);
      MOTOR.limpar(); MOTOR.emitir("fechar"); t.igual("tudo salvo: fecha sem perguntar", [J.hidden, F()], [true, [true]]);
      MOTOR.limpar(); faixa(1).querySelector(".b-mute").click(); MOTOR.emitir("fechar"); $("#loopNao").click(); t.igual("não salvar: fecha", F(), [true]);
    }],

    ["Gravação sem nome: nunca em uma lista, e volta aberta na próxima vez", "", async t => {
      const { loops } = await import("/estado/salvos.js"), S = (nome, data, seg = 4.8) => ({ nome, data, faixas: 1, seg, gravadas: [{ indice: 0, nome: "Base", instrumento: 0 }] }), chega = lista => MOTOR.emitir("loops", { pasta: "", lista }), so = (id, estado) => MOTOR.emitir("transporte", MOTOR.transporte({ dur: 4, faixas: [{ id, estado, instrumento: 0, gravado: 0, contagem: 0 }] }));
      chega([S("Última sessão", 9), S("Sessão anterior", 5), S("Refrão", 3)]); vai("biblioteca"); t.igual("fora da Biblioteca", $$("#loopList .m-name span").map(e => e.textContent), ["Refrão"]); $('[data-pagina="biblioteca"] [data-aba="gravadas"]').click(); t.igual("e das Gravações", $$("#gravadasList .m-row").length, 1); vai("loops"); $("#btnNovo").click(); t.ok("e da página Loops", !/sessão|Recuperar/.test($('[data-pagina="loops"]').textContent)); vai("palco");
      MOTOR.emitir("loopAberto", { nome: "Última sessão", faixas: [{ id: 31, nome: "Riff", vol: 50, mudo: false, instrumento: 0 }] }); so(31, "tocando"); t.igual("volta por salvar, sem trocar de página", [$("#loopNome").textContent, $("#loopPorSalvar").hidden, pagina(), $("#toastMsg").textContent, $("#toastBtn").textContent], ["Loop atual", false, "palco", "Gravação não salva da última sessão", "Salvar"]);
      $("#toastBtn").click(); t.ok("o aviso abre a janela", !$("#salvarLoop").hidden); MOTOR.limpar(); escreve($("#loopName"), "Riff"); $("#loopAdd").click(); MOTOR.emitir("loopSalvo", { nome: "Riff" }); t.igual("ganhou nome: a cópia sai", MOTOR.comandos("loop.descartar"), [{ nomes: ["Última sessão"], lixeira: false }]); t.igual("e o loop também", [$("#loopNome").textContent, $("#loopPorSalvar").hidden], ["Riff", true]);
      MOTOR.limpar(); faixa(1).querySelector(".b-mute").click(); await espera(2100); t.igual("mudou: cópia nova", MOTOR.comandos("loop.guardar").length, 1); $("#btnNovo").click(); $("#loopNao").click(); t.igual("não salvar: a cópia vai para a Lixeira", MOTOR.comandos("loop.descartar"), [{ nomes: ["Última sessão"], lixeira: true }]);
    }],

    ["Abertura: um botão de gravar, e o resto aparece com a primeira gravação", "salvos=novo", async t => {
      const ve = e => e.getClientRects().length > 0 && getComputedStyle(e).visibility !== "hidden", P = $('[data-pagina="palco"]'), pistas = () => $$("#pistas .pista"), T = MOTOR.transporte; tecla("Escape", "Escape"); t.igual("quem acabou de instalar já tem um som", [$("#presetNome").textContent, $("#timbres .preset").classList.contains("on"), $("#presetSalvar").hidden], ["Limpo", true, true]);
      t.igual("uma faixa, com o convite", [pistas().length, [...P.querySelectorAll(".grava")].filter(ve).length, P.querySelector(".convite").textContent], [1, 1, "Gravar loopA primeira gravação define a duração"]); t.igual("transporte: só gravar e ritmo", ["tTocar", "tDesfazer", "tPosicao", "tBpm", "tMetro"].map(x => ve($("#" + x))), [false, false, false, innerWidth > 0, ve($("#tMetro"))]); $("#tMetro").click(); MOTOR.emitir("transporte", T({ dur: 0, compasso: 1, batida: 1, faixas: T().faixas.map(f => ({ ...f, estado: "vazia" })) })); t.ok("com o metrônomo, o compasso aparece", $("#tBatidas").classList.contains("marca"));
      const so = n => MOTOR.emitir("transporte", T({ faixas: T().faixas.map((f, i) => ({ ...f, estado: i < n ? "tocando" : "vazia" })) })); so(1); t.igual("gravou uma: aparece a próxima", [pistas().length, $("#pistas").classList.contains("primeira"), ve($("#tTocar"))], [2, false, true]); t.ok("e o Salvar loop", ve($("#palcoSalvar"))); so(4); t.igual("todas gravadas: Nova faixa", [pistas().length, pistas()[4].classList.contains("vago")], [5, true]); $("#palcoSalvar").click(); t.ok("salvar pelo Palco", !$("#salvarLoop").hidden);
    }],

    ["Pedais: por pacote, ativar e desativar", "salvos=presets", async t => {
      const P = MOTOR.param, S = id => $(`[data-pacote="${id}"]`), L = id => $(`[data-da-colecao="${id}"]`), chave = el => el.querySelector('[role="switch"]'), ligada = el => chave(el).getAttribute("aria-checked"), opcoes = () => $$("[data-pedal]").map(e => e.dataset.pedal), cadeia = () => $$("#cadeia .mini-nome").map(e => e.textContent), marca = () => $('.topo [data-e="alterado"]').getClientRects().length > 0, diz = () => $("#toastMsg").textContent, { predefinicoes } = await import("/estado/predefinicoes.js"), { plugins, lerPlugins } = await import("/estado/plugins.js"), { lerSalvos } = await import("/estado/salvos.js");
      vai("pedais"); t.igual("base e pacote", [$$("[data-pacote]").map(e => e.dataset.pacote), S("base").querySelectorAll("[data-da-colecao]").length, [...S("classicos").querySelectorAll("[data-da-colecao]")].map(e => e.dataset.daColecao), $("#pedaisResumo").textContent], [["base", "classicos"], 14, ["solo", "sat", "flanger", "eco", "mola"], "19 pedais"]);
      tecla("F3", "F3"); await espera(30); t.igual("no preset em uso", [L("rev").querySelector('[data-a="usar"]').textContent, L("wah").querySelector('[data-a="usar"]').textContent, cadeia().includes("Reverb")], ["Abrir", "Adicionar", true]); chave(L("rev")).click(); await espera(30);
      t.igual("desativou: sai da cadeia, da lista e dos atalhos", [ligada(L("rev")), P["rev.on"], cadeia().includes("Reverb"), opcoes().includes("rev"), $$("#keyList .m-key span").some(e => e.textContent === "Reverb"), L("rev").classList.contains("off"), $("#pedaisResumo").textContent], ["false", 0, false, false, false, true, "19 pedais, 18 ativos"]); t.igual("o preset não conta como alterado", [$("#presetNome").textContent, marca()], ["Solo", false]); MOTOR.emitir("atalho", "pedal.rev"); t.igual("o atalho não liga", P["rev.on"], 0);
      tecla("F2", "F2"); await espera(30); t.igual("preset que usa o pedal: toca sem ele e avisa", [P["rev.on"], marca(), diz(), $("#toastBtn").textContent], [0, false, "Pedal desativado: Reverb", "Pedais"]); vai("palco"); $("#toastBtn").click(); t.igual("leva aos Pedais", pagina(), "pedais"); chave(L("rev")).click(); await espera(30); t.igual("ativou: o preset volta inteiro", [P["rev.on"], opcoes().includes("rev"), marca()], [1, true, false]);
      chave(S("classicos")).click(); await espera(30); t.igual("pacote desativado", [ligada(S("classicos")), S("classicos").querySelector(".resumo").textContent, chave(L("eco")).disabled, opcoes().some(id => ["sat", "solo", "flanger", "eco", "mola"].includes(id)), P["sat.on"]], ["false", "Desativado", true, false, 0]); await espera(1100); const salvo = JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "app").pop().valor); t.igual("guardado", salvo.pedaisInativos, ["pacote:classicos"]);
      chave(S("classicos")).click(); await espera(30); t.igual("pacote ativo", [opcoes().includes("eco"), P["sat.on"], marca()], [true, 1, false]); lerSalvos({ ...EXEMPLOS.salvos.presets, app: JSON.stringify({ versao: 1, preset: "exemplo-2", pedaisInativos: ["rev", "sumiu"] }) }); t.igual("ao abrir de novo", [ligada(L("rev")), opcoes().includes("rev"), $("#pedaisResumo").textContent], ["false", false, "19 pedais, 18 ativos"]);
      escreve($("#pedaisBusca input"), "modulacao"); t.ok("busca", $$("[data-da-colecao]").length >= 4 && $$("[data-da-colecao]").every(e => /Modulação/.test(e.textContent))); escreve($("#pedaisBusca input"), "zzz"); $('#meusPedais [data-a="limpar"]').click(); t.igual("limpou", $$("[data-da-colecao]").length, 19); L("wah").querySelector('[data-a="usar"]').click(); await espera(30); t.igual("Adicionar leva à pedaleira", [pagina(), P["wah.on"], cadeia().includes("Wah Wah")], ["timbre", 1, true]);
      const plugin = { powerloop: "plugin", id: "xis", nome: "Xis", versao: 1, presets: [{ id: "xis-um", nome: "Do Xis", pedais: ["x-um"], valores: {} }], pedais: ["um", "dois"].map(n => ({ id: "x-" + n, nome: "X " + n, sub: "Teste", grupo: "Drive", controles: [["ganho", "Drive", 50]], receita: { tipo: "drive" } })) }, tem = () => predefinicoes.lista.some(p => p.id === "xis-um"); MOTOR.emitir("plugin", { arquivo: "xis", texto: JSON.stringify(plugin) }); vai("pedais"); t.igual("pacote baixado", [S("xis").querySelectorAll("[data-da-colecao]").length, tem()], [2, true]);
      chave(S("xis")).click(); t.igual("desativado: os presets dele saem", [tem(), opcoes().includes("x-um"), plugins.instalados.some(p => p.id === "xis")], [false, false, true]); chave(S("xis")).click(); t.ok("e voltam", tem() && opcoes().includes("x-um")); chave(L("x-dois")).click(); S("xis").querySelector('[data-a="desinstalar"]').click(); t.igual("removido", [S("xis"), tem()], [null, false]); $("#toastBtn").click(); t.igual("Desfazer: volta como estava", [!!S("xis"), ligada(L("x-dois")), ligada(L("x-um"))], [true, "false", "true"]);
      MOTOR.emitir("plugin", { arquivo: "avulso", texto: JSON.stringify({ ...plugin, id: "avulso", nome: "Avulso", presets: [], pedais: [{ ...plugin.pedais[0], id: "a-um" }] }) }); t.ok("um pedal só: em Pedais avulsos, com Remover", S("avulsos").querySelector("[data-da-colecao]").dataset.daColecao === "a-um"); L("a-um").querySelector('[data-a="remover"]').click(); t.ok("removeu", !L("a-um") && !S("avulsos"));
    }],

    ["O mesmo componente em dois lugares mostra sempre o mesmo valor", "", async t => {
      const [{ pedal }, { amplificador }, { voz }, { bateria }, { PEDAIS }, { pedais }] = await Promise.all(["componentes/pedal", "componentes/amplificador", "componentes/voz", "componentes/bateria", "estado/parametros", "componentes/pedais"].map(m => import("/" + m + ".js")));
      const outro = document.createElement("div"); document.body.appendChild(outro);
      const pecas = [...PEDAIS.map(pedal), amplificador(), voz(), bateria(), pedais()]; outro.append(...pecas.map(p => p.el));
      const tela = document.querySelector(".app"), dupla = s => [tela.querySelector(s), outro.querySelector(s)], iguais = (nome, s, ler) => { const [a, b] = dupla(s).map(ler); t.igual(nome, b, a); return a; };
      const clica = (s, i = 1) => dupla(s)[i].click(), texto = e => e.textContent, ligado = e => e.classList.contains("on"), P = ".pedal.p-";
      { const F = '[data-da-colecao="fuzz"] [role="switch"]'; clica(F); t.ok("pedal desativado nos dois", !iguais("Pedais", F, ligado)); clica(F, 0); t.ok("e ativado", iguais("Pedais", F, ligado)); }
      MOTOR.limpar(); clica(P + "comp .pisa"); t.igual("um clique, um comando", MOTOR.log, [{ acao: "param", valor: { id: "comp.on", v: 1 } }]); t.ok("Compressor ligado nos dois", iguais("Compressor", P + "comp", ligado));
      const d = dupla('.knob[data-p="rev.mix"] .k-dial')[1]; aponta(d, "pointerdown", 0, 200); aponta(d, "pointermove", 0, 150); aponta(d, "pointerup", 0, 150);
      t.igual("botão giratório", iguais("Mix", '.knob[data-p="rev.mix"] .k-val', texto), "60"); iguais("ponteiro", '.knob[data-p="rev.mix"] .k-rot', e => e.style.transform); iguais("anel", '.knob[data-p="amp.ganho"] .k-cheio', e => e.getAttribute("stroke-dasharray"));
      clica('[data-grupo="eco.modo"] [data-v="2"]'); t.ok("modo", iguais("Reverso", '[data-grupo="eco.modo"] [data-v="2"]', ligado)); escreve(dupla('[data-regua="voz.reverb"]')[1], 44); t.igual("régua", iguais("Reverb da voz", '[data-regua="voz.reverb"]', e => e.value), "44");
      clica('[data-e="ampPower"]'); t.ok("amplificador desligado", !iguais("Amp", ".amp", ligado)); clica('[data-e="vozMudoFs"]', 0); t.ok("mudo da voz", iguais("Mudo", '[data-e="vozMudoFs"]', ligado));
      clica('[data-e="bpmUp"]'); t.igual("andamento", iguais("BPM", '[data-e="bpm"]', texto), "93"); iguais("delay", P + "delay .sync", texto);
      clica('[data-e="steps"] .cell:nth-child(3)'); t.ok("passo da bateria", iguais("passo", '[data-e="steps"] .cell:nth-child(3)', e => e.classList.contains("hit"))); clica('[data-e="drStyles"] .estilo:nth-child(3)', 0); t.ok("estilo", iguais("Funk", '[data-e="drStyles"] .estilo:nth-child(3)', ligado));
      MOTOR.emitir("transporte", MOTOR.transporte({ bateria: true, passo: 4, instrumento: 1 })); t.igual("título", iguais("Baixo", '[data-e="ampSub"]', texto), "Baixo, uma oitava abaixo, caixa 2x10"); t.igual("tocando", iguais("botão", '[data-e="drPlay"]', texto), "Parar"); t.ok("passo de agora", iguais("agora", '[data-e="steps"] .cell:nth-child(6)', e => e.classList.contains("now")));
      pecas.forEach(p => p.remover()); t.igual("removidos", outro.childElementCount, 0); MOTOR.limpar(); clica(P + "comp .pisa", 0); t.igual("o que ficou continua funcionando", [MOTOR.log.length, ligado(tela.querySelector(P + "comp"))], [1, false]);
    }],

    ["Duas páginas de Loops ao mesmo tempo", "cena=cheia", async t => {
      const { loopStation } = await import("/componentes/loop-station.js"), dois = loopStation(); vai("loops"); document.querySelector('[data-pagina="loops"]').appendChild(dois.el);
      const um = document.querySelector(".app .loops"), F = (ls, n) => ls.querySelectorAll(".track")[n - 1], iguais = (nome, ler) => { const a = ler(um); t.igual(nome, ler(dois.el), a); return a; };
      t.igual("faixas", iguais("faixas", ls => [...ls.querySelectorAll(".track")].map(x => x.dataset.id + x.dataset.estado)).length, 4); iguais("onda", ls => F(ls, 1).querySelectorAll(".wave rect").length); t.igual("resumo", iguais("resumo", ls => ls.querySelector('[data-e="loopResumo"]').textContent), "8 s, 3 faixas gravadas");
      MOTOR.limpar(); escreve(F(dois.el, 1).querySelector(".t-input"), "Base"); t.igual("nome", iguais("nome", ls => F(ls, 1).querySelector(".t-input").value), "Base"); t.igual("nome no Palco", $("#pistas h3").textContent, "Base");
      F(dois.el, 2).querySelector(".b-mute").click(); t.igual("um comando", MOTOR.log, [{ acao: "faixa.mudo", valor: { id: 2, v: true } }]); t.ok("mudo", iguais("mudo", ls => F(ls, 2).classList.contains("muted")));
      escreve(F(dois.el, 1).querySelector(".t-vol input"), 80); t.igual("volume", iguais("volume", ls => F(ls, 1).querySelector(".t-vol input").value), "80");
      F(um, 1).querySelector(".b-cut").click(); t.ok("o corte abre só onde foi pedido", !F(dois.el, 1).classList.contains("cortando")); F(um, 1).querySelector(".b-aparar").click();
      F(dois.el, 1).querySelector(".b-cut").click(); t.igual("trecho aparado nos dois", iguais("aparos", ls => F(ls, 1).querySelectorAll(".w-aparo").length), 1); F(dois.el, 1).querySelector(".b-cut").click(); t.ok("Editar de novo fecha", !F(dois.el, 1).classList.contains("cortando"));
      dois.el.querySelector('[data-e="btnMetro"]').click(); t.ok("metrônomo", iguais("metrônomo", ls => ls.querySelector('[data-e="btnMetro"]').classList.contains("on")));
      dois.el.querySelector('[data-e="addTrack"]').click(); t.igual("faixa nova", iguais("faixa nova", ls => ls.querySelectorAll(".track").length), 5); F(um, 4).querySelector(".mais-acoes .dd-btn").click(); F(um, 4).querySelector(".mais-acoes .dd-opt").click(); t.igual("faixa removida", iguais("números", ls => [...ls.querySelectorAll(".t-num")].map(x => x.textContent)), ["1", "2", "3", "4"]);
      dois.remover(); escreve(F(um, 1).querySelector(".t-input"), "Outra"); t.igual("o que ficou continua", $("#pistas h3").textContent, "Outra");
    }],

    ["Nada do navegador: recarregar, imprimir, zoom, voltar e ferramentas", "", async t => {
      const barrada = (key, mods = {}) => { const e = new KeyboardEvent("keydown", { key, bubbles: true, cancelable: true, ...mods }); document.body.dispatchEvent(e); return e.defaultPrevented; }, C = { ctrlKey: true };
      t.igual("barradas", [["F5"], ["F12"], ["p", C], ["R", C], ["+", C], ["0", C], ["I", { ...C, shiftKey: true }], ["ArrowLeft", { altKey: true }]].map(x => barrada(...x)), Array(8).fill(true)); t.igual("copiar, colar e desfazer continuam", ["c", "v", "x", "a", "z"].map(k => barrada(k, C)), Array(5).fill(false));
      const roda = ctrlKey => { const e = new WheelEvent("wheel", { bubbles: true, cancelable: true, ctrlKey }); document.body.dispatchEvent(e); return e.defaultPrevented; }; t.igual("roda do mouse: só com Ctrl", [roda(true), roda(false)], [true, false]);
    }],

    ["Ícones: mostram a situação de cada botão", "cena=cheia", async t => {
      const ic = s => [...$(s).querySelector(".ic").classList].pop(), T = MOTOR.transporte, parado = () => MOTOR.emitir("transporte", T({ tocando: false, faixas: T().faixas.map(f => f.estado === "vazia" ? f : { ...f, estado: "parada" }) }));
      t.igual("tocando", [ic("#tTocar"), ic("#drPlay")], ["ic-pausar", "ic-tocar"]); MOTOR.emitir("transporte", T({ bateria: true })); t.igual("bateria tocando", ic("#drPlay"), "ic-pausar"); parado(); t.igual("parado", [ic("#tTocar"), ic("#drPlay")], ["ic-tocar", "ic-tocar"]);
      vai("loops"); const m = faixa(1).querySelector(".b-mute"), qual = () => [...m.querySelector(".ic").classList].pop(); t.igual("faixa com som", [qual(), m.getAttribute("aria-label")], ["ic-volume", "Mudo"]); m.click(); t.igual("faixa em mudo", [qual(), m.getAttribute("aria-pressed")], ["ic-mudo", "true"]);
      $("#vozMudoFs").click(); t.igual("microfone em mudo", ic("#vozMudoFs"), "ic-vozMudo"); $("#vozMudoFs").click(); t.igual("e de volta", ic("#vozMudoFs"), "ic-voz");
      $("#ddInst .dd-btn").click(); t.igual("a lista marca o escolhido", $$("#ddInst .dd-opt").map(o => !!o.querySelector(".ic-certo")), [true, false, false]); $("#ddInst .dd-btn").click();
      const sozinhos = $$("button").filter(b => !b.closest("[hidden]") && !b.textContent.trim() && !b.getAttribute("aria-label")).map(b => b.className); t.igual("todo botão só com ícone tem nome para leitor de tela", sozinhos, []);
    }],

    ["Todos os pedais: cada um no lugar dele na cadeia, e só pedais nela", "salvos=presets", async t => {
      vai("presets"); $$("#presetList .cartao")[6].querySelector('[data-a="usar"]').click(); await espera(40); vai("timbre");
      t.igual("ordem", $$("#cadeia > *").map(e => e.className.match(/p-(\w+)/)[1]).join(), "gate,oitavas,wah,comp,fuzz,solo,dist,sat,phaser,flanger,chorus,tremolo,eco,delay,mola,rev");
      t.igual("todos ligados no motor", Object.keys(MOTOR.param).filter(id => /\.on$/.test(id) && !/^(amp|voz|boost|blues|hard)/.test(id) && MOTOR.param[id] !== 1), []); t.igual("todos na lista de adicionar", $$("[data-pedal]").length, 19); const { PEDAIS } = await import("/estado/parametros.js"); t.igual("os de receita, no lugar deles e no motor", [PEDAIS.map(p => p.id).slice(3, 8), MOTOR.ultimo["pedais.receitas"].map(p => p.id)], [["comp", "boost", "blues", "hard", "fuzz"], ["boost", "blues", "hard"]]);
    }],

    ["Botões giratórios: clique duplo, roda, ajuste fino e valor digitado", "", async t => {
      const P = MOTOR.param, K = id => $(`.knob[data-p="${id}"]`), dial = id => K(id).querySelector(".k-dial"), num = id => K(id).querySelector(".k-val"), campo = id => num(id).querySelector("input"), v = async id => { await espera(30); return P[id]; };
      const roda = (id, d, shiftKey = false) => { const e = new WheelEvent("wheel", { bubbles: true, cancelable: true, shiftKey, ...(shiftKey ? { deltaX: d } : { deltaY: d }) }); dial(id).dispatchEvent(e); return e.defaultPrevented; }, digita = (id, x, key = "Enter") => { num(id).click(); escreve(campo(id), x); tecla(key, key); };
      vai("timbre"); $('#cadeia .p-rev .mini-corpo').click(); gira('.knob[data-p="rev.mix"]', 50); t.igual("arrastou", await v("rev.mix"), 60); dial("rev.mix").dispatchEvent(new MouseEvent("dblclick", { bubbles: true })); t.igual("clique duplo: valor de fábrica", await v("rev.mix"), 30);
      t.ok("a roda não rola a página", roda("rev.mix", -100)); t.igual("roda para cima", await v("rev.mix"), 32); roda("rev.mix", 100); t.igual("roda para baixo", await v("rev.mix"), 30); roda("rev.mix", -100, true); t.ok("com Shift, ajuste fino", Math.abs(await v("rev.mix") - 30.2) < .001, P["rev.mix"]);
      const d = dial("rev.tom"); aponta(d, "pointerdown", 0, 200); d.dispatchEvent(new PointerEvent("pointermove", { bubbles: true, pointerId: 1, clientY: 150, shiftKey: true })); aponta(d, "pointerup", 0, 150); t.ok("arrastar com Shift", Math.abs(await v("rev.tom") - 48) < .001, P["rev.tom"]);
      d.focus(); tecla("ArrowUp", "ArrowUp"); tecla("ArrowUp", "ArrowUp", { shiftKey: true }); tecla("PageUp", "PageUp"); t.ok("teclado: 1, 0,1 com Shift e 10 com PageUp", Math.abs(await v("rev.tom") - 59.1) < .001, P["rev.tom"]);
      $('#cadeia .p-delay .mini-corpo').click(); t.igual("opções: começa em", num("delay.tempo").textContent, "1/8 pont."); roda("delay.tempo", -100); t.igual("roda: a próxima opção", num("delay.tempo").textContent, "1/4"); roda("delay.tempo", -100); roda("delay.tempo", -100); t.igual("para na última", num("delay.tempo").textContent, "1/2"); num("delay.tempo").click(); t.ok("opção não se digita", !campo("delay.tempo"));
      $('#cadeia .p-rev .mini-corpo').click(); num("rev.mix").click(); t.ok("clicar no número abre o campo, com o teclado", document.activeElement === campo("rev.mix")); MOTOR.limpar(); tecla("Digit1", "1"); tecla("Space", " "); t.igual("sem atalhos ao digitar", MOTOR.log, []); escreve(campo("rev.mix"), "45,5"); tecla("Enter", "Enter"); t.igual("Enter confirma", [await v("rev.mix"), num("rev.mix").textContent, !!campo("rev.mix")], [45.5, "46", false]);
      $('#cadeia .p-gate .mini-corpo').click(); digita("gate.limite", "-40"); t.igual("na unidade do controle", [await v("gate.limite"), num("gate.limite").textContent], [50, "-40 dB"]); digita("gate.limite", "−60 dB"); t.igual("com a unidade", await v("gate.limite"), 25); digita("gate.limite", "-200"); t.igual("fora da faixa: o limite", num("gate.limite").textContent, "-80 dB"); digita("gate.limite", "abc"); t.igual("texto não vale", num("gate.limite").textContent, "-80 dB"); digita("gate.limite", "-20", "Escape"); t.igual("Esc cancela", num("gate.limite").textContent, "-80 dB");
      gira('.knob[data-p="gate.limite"]', 26); await espera(30); const antes = P["gate.limite"]; num("gate.limite").click(); campo("gate.limite").blur(); t.igual("abrir e sair não muda o valor", [await v("gate.limite"), !!campo("gate.limite")], [antes, false]);
      $("#abrirAmp").click(); num("amp.ganho").dispatchEvent(new PointerEvent("pointerdown", { bubbles: true, cancelable: true, button: 0, pointerId: 1, clientX: 5, clientY: 5 })); aponta(dial("amp.ganho"), "pointerup", 5, 5); t.ok("no anel, clicar no número também", campo("amp.ganho")); tecla("Escape", "Escape"); gira('.knob[data-p="amp.ganho"]', 10); t.ok("arrastar pelo anel não abre o campo", !campo("amp.ganho")); dial("amp.ganho").focus(); tecla("Enter", "Enter"); t.ok("pelo teclado, Enter", campo("amp.ganho"));
    }],

    ["Editar vale para todas as faixas: a tela informa e as outras mostram o mesmo corte", "cena=cheia", async t => {
      vai("loops"); const ve = (n, s) => { const e = faixa(n).querySelector(s); return !!e && e.getClientRects().length > 0; }, fora = n => [".w-fora-l", ".w-fora-r"].map(s => faixa(n).querySelector(s).style.width), espelho = n => faixa(n).classList.contains("espelho");
      t.igual("antes, nada", [1, 2, 3, 4].map(espelho), [false, false, false, false]); faixa(1).querySelector(".b-cut").click(); t.ok("informa", ve(1, ".w-todas") && faixa(1).querySelector(".w-todas").textContent === "Aplicado a todas as faixas"); t.igual("só as gravadas mostram", [1, 2, 3, 4].map(espelho), [false, true, false, false]);
      tecla("ArrowRight", "ArrowRight", { shiftKey: true }); faixa(1).querySelector(".b-aparar").click(); t.ok("mesmo início e fim", fora(1)[0] !== "0%" && fora(1).join() === fora(2).join(), [fora(1), fora(2)].join(" / ")); t.igual("mesmo trecho aparado, sem alças nem Restaurar", [ve(2, ".w-aparo"), ve(2, ".w-aparo-x"), ve(2, ".w-ini"), ve(2, ".w-tr")], [true, false, false, false]); t.igual("no mesmo lugar", faixa(2).querySelector(".w-aparo").style.left, faixa(1).querySelector(".w-aparo").style.left);
      const antes = fora(2).join(); faixa(1).querySelector(".b-zin").click(); t.ok("o zoom vai junto", fora(2).join() === fora(1).join() && fora(2).join() !== antes, fora(2).join()); t.igual("marcador no mesmo ponto", faixa(2).querySelector(".playhead").style.left, faixa(1).querySelector(".playhead").style.left);
      faixa(1).querySelector(".b-ok").click(); t.igual("Concluir volta tudo", [espelho(2), ve(2, ".w-cv"), faixa(2).querySelector(".playhead").style.left], [false, false, ""]); faixa(1).querySelector(".b-cut").click(); abreLista('.track[data-id="1"] .mais-acoes', "Remover faixa"); t.igual("remover a faixa em edição também", $$(".track.espelho").length, 0);
    }],

    ["Cada Salvar diz o que salva", "", async t => {
      t.igual("barra, Loops e Palco", [$("#presetSalvar").textContent, $("#btnSaveLoop").textContent, $('[data-pagina="palco"] [data-ir="loops"]').textContent], ["Salvar preset", "Salvar loop", "Ver loop"]);
    }],

    ["Atalhos globais de gravação: fora do AltGr, sem mudar o que a pessoa escolheu", "", async t => {
      const { lerAtalhos, atalhos } = await import("/estado/atalhos.js"), G = () => Object.fromEntries(MOTOR.ultimo["atalhos.globais"].map(x => [x.acao, x.combo])), recs = () => [1, 2, 3, 4].map(n => G()["rec" + n]), novo = [1, 2, 3, 4].map(n => "Ctrl+Shift+F" + n), abre = m => lerAtalhos({ atalhosGlobais: JSON.stringify(m) });
      t.igual("de fábrica", recs(), novo); t.igual("nenhum com Ctrl + Alt e número", Object.values(G()).filter(c => /^Ctrl\+Alt\+Digit/.test(c)), []);
      const velho = { rec1: "Ctrl+Alt+Digit1", rec2: "Alt+KeyR", rec3: "", rec4: "Ctrl+Alt+Digit4", virada: "Ctrl+Shift+F4" }; abre(velho); t.igual("padrão antigo passa para o novo; o escolhido, o vazio e o que daria repetido ficam", recs(), ["Ctrl+Shift+F1", "Alt+KeyR", undefined, "Ctrl+Alt+Digit4"]);
      vai("ajustes"); $('[data-aba="atalhos"]').click(); const g = nome => $$(".m-key").find(l => l.firstElementChild.textContent === nome).querySelector('[data-tipo="global"]'); g("Gravar faixa 1").click(); tecla("Digit1", "1", { ctrlKey: true, altKey: true }); const salvo = JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "atalhosGlobais").pop().valor); t.igual("quem escolhe de novo fica com ele", salvo.rec1, "Ctrl+Alt+Digit1"); abre(salvo); t.igual("também ao abrir", G().rec1, "Ctrl+Alt+Digit1"); t.ok("só ações na lista enviada", Object.keys(G()).every(a => a in atalhos.global && a !== "versao"));
    }],

    ["Latência: baixa, média e alta", "", async t => {
      const L = $("#latencia"), S = x => { MOTOR.emitir("status", { ...EXEMPLOS.status, ...x }); return [L.textContent, ["certo", "medio", "alto"].filter(c => L.classList.contains(c)).join(), L.title]; };
      t.igual("10 ms", S({ atrasoMs: 10.4 }), ["10 ms", "certo", "Latência baixa"]); t.igual("11 ms", S({ atrasoMs: 11 }), ["11 ms", "medio", "Latência média"]); t.igual("20 ms", S({ atrasoMs: 20 }), ["20 ms", "medio", "Latência média"]); t.ok("em Desempenho", $("#latenciaTotal").classList.contains("medio") && $("#latenciaNivel").textContent === "Latência total: média", $("#latenciaNivel").textContent); t.igual("21 ms", S({ atrasoMs: 21 }), ["21 ms", "alto", "Latência alta"]);
      t.igual("sem saída", S({ ligado: false }), ["Saída indisponível", "alto", "Latência"]); t.igual("em Desempenho, só o nome", $("#latenciaNivel").textContent, "Latência total");
    }],

    ["Janelas: o Tab fica dentro, e ao fechar o teclado volta ao botão", "", async t => {
      const J = $("#afinador"), botao = $("#btnAfinador"), dentro = j => j.contains(document.activeElement); botao.focus(); botao.click(); t.ok("abriu com o teclado dentro", dentro(J)); tecla("Tab", "Tab"); t.ok("Tab", dentro(J)); tecla("Tab", "Tab", { shiftKey: true }); t.ok("Shift + Tab", dentro(J)); document.activeElement.blur(); tecla("Tab", "Tab"); t.ok("de fora, volta para dentro", dentro(J));
      tecla("Escape", "Escape"); t.ok("Esc devolve ao botão", document.activeElement === botao); vai("ajustes"); $('[data-aba="desempenho"]').click(); const S = $("#sincronia"), abre = $("#abrirSincronia"); abre.focus(); abre.click(); const l = [...S.querySelectorAll("button:not(:disabled)")].filter(e => e.offsetParent); l.at(-1).focus(); tecla("Tab", "Tab"); t.ok("do último para o primeiro", document.activeElement === l[0]); tecla("Tab", "Tab", { shiftKey: true }); t.ok("e do primeiro para o último", document.activeElement === l.at(-1));
      S.querySelector('[data-e="fechar"]').click(); t.ok("o ✕ também", document.activeElement === abre); abre.click(); S.dispatchEvent(new MouseEvent("mousedown", { bubbles: true, cancelable: true })); t.ok("e o clique fora", S.hidden && document.activeElement === abre); MOTOR.limpar(); tecla("Space", " "); t.igual("Espaço continua sendo Reproduzir", MOTOR.log.map(c => c.acao), ["loop.tocarTudo"]);
      document.activeElement.blur(); MOTOR.emitir("atalho", "afinador"); t.ok("por atalho", dentro(J)); tecla("Escape", "Escape"); t.ok("sem botão de origem, fica livre", document.activeElement === document.body);
    }],

    ["Controles visíveis: contraste de 3 para 1 com o fundo", "", async t => {
      const cor = c => { const x = document.createElement("canvas").getContext("2d"); x.fillStyle = c; x.fillRect(0, 0, 1, 1); return [...x.getImageData(0, 0, 1, 1).data].slice(0, 3); }, luz = c => { const [r, g, b] = cor(c).map(v => { v /= 255; return v <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4; }); return .2126 * r + .7152 * g + .0722 * b; }, contraste = (a, b) => { const [x, y] = [luz(a), luz(b)].sort((p, q) => q - p); return (x + .05) / (y + .05); };
      const E = (e, parte) => getComputedStyle(e, parte), css = n => E(document.documentElement).getPropertyValue(n), certo = (nome, a, b) => t.ok(nome, contraste(a, b) >= 3, contraste(a, b).toFixed(2)); vai("ajustes"); $('[data-aba="transmissao"]').click(); const ch = $("#transmissaoLigada"); certo("chave desligada", E(ch).backgroundColor, E(ch.closest(".caixa")).backgroundColor); certo("a bolinha na chave", E(ch, "::after").backgroundColor, E(ch).backgroundColor);
      vai("ritmo"); const c = $("#steps .cell:not(.hit)"); certo("passo vazio", E(c).boxShadow.match(/rgba?\([^)]+\)/)[0], E(c.closest(".caixa")).backgroundColor); certo("trilho dos volumes, no painel", css("--controle"), css("--painel")); certo("e no painel claro", css("--controle"), css("--painel-2")); t.igual("o trilho é o do app", E($("#volGeral")).appearance, "none");
    }],

    ["Excluir e restaurar têm volta", "salvos=presets", async t => {
      vai("presets"); const nomes = () => $$("#presetList h2").map(e => e.textContent), menu = (lugar, titulo) => { lugar.querySelector(".mais-acoes .dd-btn").click(); [...lugar.querySelectorAll(".dd-opt")].find(x => x.querySelector("b").textContent === titulo).click(); lugar.querySelector('[data-a="sim"]').click(); }, diz = () => $("#toastMsg").textContent, C = n => $$("#presetList .cartao")[n];
      C(2).querySelector('[data-a="usar"]').click(); const eram = nomes(); menu(C(2), "Excluir"); t.igual("excluiu o que estava em uso", [nomes().length, diz(), $("#presetNome").textContent], [7, '"Solo" excluído', "Selecionar preset"]); $("#toastBtn").click(); t.igual("Desfazer: no mesmo lugar e em uso", [nomes(), $("#presetNome").textContent], [eram, "Solo"]); t.igual("e salvo", JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop().valor).map(p => p.nome), eram);
      menu(C(0), "Excluir"); $("#toastBtn").click(); t.igual("excluir outro mantém o que está em uso", [nomes(), $("#presetNome").textContent], [eram, "Solo"]);
      vai("biblioteca"); menu($("#loopList").firstElementChild, "Excluir"); MOTOR.emitir("loops", structuredClone(EXEMPLOS.loops)); const antes = diz(); MOTOR.emitir("loops", { pasta: "", lista: EXEMPLOS.loops.lista.slice(1) }); t.igual("loop: só avisa quando saiu da lista", [antes === diz(), diz()], [false, '"Refrão" movido para a Lixeira']); MOTOR.emitir("aviso", "loop-ja-existe"); MOTOR.emitir("loops", { pasta: "", lista: [] }); t.igual("uma vez só", diz(), "Já existe um loop com este nome");
      vai("voz"); const P = MOTOR.param; regua("voz.reverb", 90); aba("voz.harmonia", 2).click(); aba("voz.zoeira", 3).click(); $("#vozMudoFs").click(); await espera(30); $("#vozRestaurar").click(); await espera(30); t.igual("Voz: valores de fábrica, sem mexer no Mudo", [P["voz.reverb"], P["voz.harmonia"], P["voz.zoeira"], P["voz.mudo"], diz()], [30, 0, 0, 1, "Voz restaurada"]); $("#toastBtn").click(); await espera(30); t.igual("Desfazer", [P["voz.reverb"], P["voz.harmonia"], P["voz.zoeira"]], [90, 2, 3]);
    }],

    ["Volumes com número: Master e faixas", "cena=cheia", async t => {
      const M = () => [$("#volGeral"), $("#masterAjuste")].map(e => e.nextElementSibling.textContent), V = n => faixa(n).querySelector(".t-vol .num").textContent; t.igual("Master, nos dois lugares", M(), ["60", "60"]); escreve($("#volGeral"), 35); t.igual("mudou", M(), ["35", "35"]); t.igual("faixa", V(1), "50"); escreve(faixa(1).querySelector(".t-vol input"), 82); t.igual("faixa mudou, só ela", [V(1), V(2)], ["82", "50"]);
    }],

    ["Gravar com todas as faixas gravadas avisa que criou outra", "", async t => {
      const T = MOTOR.transporte, rec = () => aponta($("#tGravar"), "pointerdown"); rec(); t.ok("com faixa vazia, sem aviso", $("#toast").hidden); MOTOR.emitir("transporte", T({ faixas: T().faixas.map(f => ({ ...f, estado: "tocando" })) })); rec(); t.igual("avisa", [$("#toast").hidden, $("#toastMsg").textContent, $$(".track").length], [false, "Faixa 5 adicionada", 5]);
    }],

    ["Presets com o mesmo nome não são aceitos", "salvos=presets", async t => {
      vai("presets"); const nomes = () => $$("#presetList h2").map(e => e.textContent), eram = nomes(), diz = () => $("#toastMsg").textContent; $("#presetNovo").click(); escreve($("#presetName"), " solo "); $("#presetAdd").click(); t.igual("avisa e não salva", [diz(), nomes()], ["Já existe um preset com este nome", eram]); t.ok("o campo fica aberto, com o texto", $("#presetName").offsetParent && $("#presetName").value === " solo ");
      escreve($("#presetName"), "Solo 2"); $("#presetAdd").click(); t.igual("com outro nome, salva", [nomes().length, nomes()[8], !!$("#presetName").offsetParent], [9, "Solo 2", false]); const c = $$("#presetList .cartao")[8], abre = () => { c.querySelector(".dd-btn").click(); [...c.querySelectorAll(".dd-opt")].find(x => x.querySelector("b").textContent === "Renomear").click(); return c.querySelector("input"); };
      let x = abre(); escreve(x, "Ambiente"); tecla("Enter", "Enter"); t.igual("renomear também", [diz(), nomes().filter(n => n === "Ambiente").length, x.isConnected], ["Já existe um preset com este nome", 1, true]); escreve(x, "SOLO 2"); tecla("Enter", "Enter"); t.igual("mudar só as maiúsculas do próprio nome vale", nomes()[8], "SOLO 2");
      $("#presetNovo").click(); escreve($("#presetName"), "Preset 11"); $("#presetAdd").click(); $("#presetNovo").click(); $("#presetAdd").click(); t.igual("sem nome: não salva", [nomes().slice(9), $("#presetAdd").disabled], [["Preset 11"], true]);
    }],

    ["Preset: só o som do instrumento. Bateria, andamento e voz ficam como estão", "salvos=presets", async t => {
      const P = MOTOR.param, U = MOTOR.ultimo, { mudar } = await import("/estado/estado.js"), { escolherEstilo } = await import("/estado/som.js"), guardados = () => JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop().valor);
      mudar("bateria.bpm", 131); escolherEstilo(2); mudar("bateria.volume", 33); mudar("bateria.modo", 1); mudar("voz.reverb", 77); mudar("voz.harmonia", 2); mudar("voz.on", 0); await espera(40); const eram = [U["bateria.bpm"], U["bateria.padrao"], U["bateria.volume"], U["bateria.modo"], P["voz.reverb"], P["voz.harmonia"], P["voz.on"]]; MOTOR.limpar();
      tecla("F3", "F3"); await espera(40); t.igual("carregou o som", [P["solo.on"], P["dist.on"], $("#presetNome").textContent], [1, 0, "Solo"]); t.igual("o resto não mudou", [U["bateria.bpm"], U["bateria.padrao"], U["bateria.volume"], U["bateria.modo"], P["voz.reverb"], P["voz.harmonia"], P["voz.on"]], eram); t.igual("nem um comando de bateria ou voz", MOTOR.log.filter(c => /^bateria/.test(c.acao) || /^(voz|bateria)/.test((c.valor || {}).id || "")), []);
      $("#presetSalvar").click(); escreve($("#presetName"), "Novo"); $("#presetAdd").click(); const e = guardados().pop().estado; t.igual("campos do que foi salvo", Object.keys(e).sort(), ["cadeia", "grupos", "knobs", "pedais", "versao"]); t.igual("sem voz nem bateria", [...Object.keys(e.knobs), ...Object.keys(e.pedais), ...Object.keys(e.grupos)].filter(id => /^(voz|bateria)/.test(id)), []); t.igual("com o instrumento e o amplificador", [e.grupos.instrumento, e.pedais["amp.on"], typeof e.knobs["amp.ganho"]], [0, true, "number"]);
      vai("presets"); const c = $$("#presetList .cartao")[0]; c.querySelector(".mais-acoes .dd-btn").click(); [...c.querySelectorAll(".dd-opt")].find(x => x.textContent.trim() === "Exportar").click(); t.ok("exportar um antigo também leva só o som", !("bpm" in JSON.parse(U["arquivo.salvar"].texto).presets[0].estado));
    }],

    ["Preset alterado: marca, Substituir, Salvar como novo e Desfazer", "salvos=presets", async t => {
      const P = MOTOR.param, ve = s => { const e = $(s); return !!e && e.getClientRects().length > 0; }, guardados = () => JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop().valor), J = $("#salvar"), diz = () => $("#toastMsg").textContent, marca = () => ve('.topo [data-e="alterado"]');
      $("#presetSalvar").click(); t.igual("sem preset em uso: só o nome", [J.hidden, ve("#presetTrocar"), pagina()], [false, false, "palco"]); await teclado("presetName"); t.igual("com o teclado no campo", document.activeElement.dataset.e, "presetName"); tecla("Escape", "Escape"); t.ok("Esc fecha", J.hidden);
      tecla("F3", "F3"); t.ok("recém-carregado: sem marca", !marca() && !ve("#timbres .on [data-e=alterado]")); gira('.knob[data-p="solo.drive"]', 20); await espera(30); t.ok("mudou: marca na barra e no Palco", marca() && ve("#timbres .on [data-e=alterado]")); vai("presets"); t.igual("e só no cartão em uso", $$("#presetList [data-e=alterado]").map(e => e.getClientRects().length > 0), [false, false, true, false, false, false, false, false]); const { mudar } = await import("/estado/estado.js"); mudar("solo.drive", 55); t.ok("voltou ao valor: a marca sai", !marca()); mudar("bateria.bpm", 140); mudar("voz.eco", 88); t.ok("bateria e voz não contam", !marca());
      vai("loops"); mudar("solo.drive", 80); await espera(30); $("#presetSalvar").click(); t.igual("com preset em uso: as duas opções, sem sair da página", [ve("#presetTrocar"), $("#presetEmUso").textContent, $("#presetAdd").textContent, pagina()], [true, "Solo", "Salvar como novo", "loops"]); $("#presetTrocar").click(); t.igual("substituiu", [J.hidden, guardados()[2].estado.knobs["solo.drive"], guardados().length, diz(), marca()], [true, 80, 8, '"Solo" atualizado', false]);
      $("#toastBtn").click(); t.igual("Desfazer: o salvo volta, o som de agora fica", ["solo.drive" in guardados()[2].estado.knobs, P["solo.drive"], marca()], [false, 80, true]); mudar("solo.drive", 81);
      $("#presetSalvar").click(); escreve($("#presetName"), "Ambiente"); tecla("Enter", "Enter"); t.igual("nome repetido: a janela fica", [J.hidden, diz()], [false, "Já existe um preset com este nome"]); escreve($("#presetName"), "Solo alto"); tecla("Enter", "Enter"); t.igual("novo, em uso", [J.hidden, guardados().length, guardados()[8].nome, $("#presetNome").textContent, marca(), pagina()], [true, 9, "Solo alto", "Solo alto", false, "loops"]);
    }],

    ["Trocar de preset com alterações: avisa, com Desfazer", "salvos=presets", async t => {
      const P = MOTOR.param, nome = () => $("#presetNome").textContent, diz = () => $("#toast").hidden ? "" : $("#toastMsg").textContent, marca = () => $('.topo [data-e="alterado"]').getClientRects().length > 0;
      tecla("F1", "F1"); await espera(30); t.igual("o som de antes não estava em nenhum preset", diz(), "Som anterior descartado"); $("#toastBtn").click(); await espera(30); t.igual("Desfazer", [P["dist.on"], P["comp.on"], nome()], [1, 0, "Selecionar preset"]);
      tecla("F1", "F1"); $("#toastBtn").click(); tecla("F3", "F3"); $("#toast").hidden = true; tecla("F1", "F1"); t.igual("sem alterações, sem aviso", [diz(), nome()], ["", "Base limpa"]); gira('.knob[data-p="comp.sust"]', 30); await espera(30); const v = P["comp.sust"]; $("#presetProximo").click(); await espera(30); t.igual("com alterações, avisa", [diz(), nome(), P["comp.on"]], ['Alterações em "Base limpa" descartadas', "Base com drive", 0]);
      $("#toastBtn").click(); await espera(30); t.igual("Desfazer volta ao som e ao preset", [P["comp.sust"], P["comp.on"], nome(), marca()], [v, 1, "Base limpa", true]); pisa("rev"); tecla("F1", "F1"); await espera(30); t.igual("carregar o mesmo volta ao salvo", [P["rev.on"], marca(), diz()], [1, false, 'Alterações em "Base limpa" descartadas']);
    }],

    ["Preset em uso: continua ao abrir de novo", "salvos=presets", async t => {
      const { lerSalvos } = await import("/estado/salvos.js"), app = () => JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "app").pop().valor), marca = () => $('.topo [data-e="alterado"]').getClientRects().length > 0, S = EXEMPLOS.salvos.presets, solo = JSON.parse(S.predefinicoes)[2].estado; tecla("F3", "F3"); await espera(1100); t.igual("guardado nos ajustes", app().preset, "exemplo-2");
      const abre = (atual, preset) => { lerSalvos({ ...S, atual: JSON.stringify(atual), app: JSON.stringify({ versao: 1, preset }) }); return [$("#presetNome").textContent, marca()]; }; t.igual("sem alterações", abre(solo, "exemplo-2"), ["Solo", false]); t.igual("com alterações", abre({ ...solo, pedais: { ...solo.pedais, "rev.on": false } }, "exemplo-2"), ["Solo", true]); t.igual("o preset não existe mais", abre(solo, "sumiu"), ["Selecionar preset", false]);
    }],

    ["Presets de fábrica: na primeira abertura", "salvos=novo", async t => {
      const P = MOTOR.param, { PRESETS_DE_FABRICA: F } = await import("/estado/presets-de-fabrica.js"), { PARAMETROS, PEDAIS } = await import("/estado/parametros.js"), salvo = c => JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === c).pop().valor), nomes = ["Limpo", "Blues", "Rock", "Solo", "Limpo com Chorus", "Funk", "Ambiente", "Baixo"];
      tecla("Escape", "Escape"); vai("presets"); t.igual("os 8", $$("#presetList h2").map(e => e.textContent), nomes); t.igual("salvos na lista", salvo("predefinicoes").map(p => p.nome), nomes); t.igual("no Palco, os 4 primeiros", $$("#timbres .preset .t3").map(e => e.textContent), nomes.slice(0, 4)); t.ok("nada para adicionar", $("#presetFabrica").hidden);
      t.igual("pedais e valores que existem, dentro da faixa", F.flatMap(p => [...p.pedais.filter(id => !PEDAIS.some(x => x.id === id)), ...Object.entries(p.valores).filter(([id, v]) => !PARAMETROS[id] || PARAMETROS[id].ajusta(v) !== v || /^(voz|bateria)/.test(id)).map(([id]) => p.nome + " " + id)]), []);
      for (const [i, p] of F.entries()) { $$("#presetList .cartao")[i].querySelector('[data-a="usar"]').click(); await espera(25); const erra = Object.entries(p.valores).filter(([id, v]) => Math.abs(P[id] - v) > .05).map(([id]) => id); t.igual(p.nome, [PEDAIS.filter(x => P[x.id + ".on"]).map(x => x.id).sort(), MOTOR.ultimo.instrumento, P["amp.on"], erra, $('.topo [data-e="alterado"]').getClientRects().length], [[...p.pedais].sort(), p.instrumento, 1, [], 0]); }
    }],

    ["Presets de fábrica: para quem já tinha presets, no fim da lista e uma vez só", "salvos=antigo", async t => {
      const { lerSalvos } = await import("/estado/salvos.js"), nomes = () => $$("#presetList h2").map(e => e.textContent), ultimo = c => MOTOR.comandos("dados.salvar").filter(v => v.chave === c).pop(), meus = JSON.stringify([{ id: "a", nome: "Base", estado: { knobs: {}, grupos: {}, pedais: {} } }, { id: "b", nome: "solo", estado: { knobs: {}, grupos: {}, pedais: {} } }]);
      t.igual("quem já recebeu não recebe de novo", nomes(), ["Base"]); lerSalvos({ predefinicoes: meus }); t.igual("no fim, sem repetir nome", nomes(), ["Base", "solo", "Limpo", "Blues", "Rock", "Solo 2", "Limpo com Chorus", "Funk", "Ambiente", "Baixo"]); vai("presets"); const c = $$("#presetList .cartao")[3]; c.querySelector(".mais-acoes .dd-btn").click(); [...c.querySelectorAll(".dd-opt")].find(x => x.textContent.trim() === "Excluir").click(); c.querySelector('[data-a="sim"]').click();
      lerSalvos({ predefinicoes: ultimo("predefinicoes").valor, fabrica: ultimo("fabrica").valor }); t.ok("o excluído não volta sozinho", nomes().length === 9 && !nomes().includes("Blues")); t.ok("mas pode ser adicionado", !$("#presetFabrica").hidden); $("#presetFabrica").click(); t.igual("adicionado no fim", [nomes()[9], nomes().length, $("#presetFabrica").hidden, $("#toastMsg").textContent], ["Blues", 10, true, '"Blues" adicionado']);
      MOTOR.limpar(); lerSalvos({ predefinicoes: "estragado" }); t.igual("arquivo estragado: não grava por cima", MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes"), []);
    }],

    ["Duração em compassos, Contagem e Andamento do loop", "", async t => {
      const U = MOTOR.ultimo, D = $("#loopDuracao .dd-btn"); t.igual("começa livre", [U["loop.duracao"], D.textContent.trim(), D.disabled], [0, "Duração: Livre", false]); abreLista("#loopDuracao", "4 compassos"); t.igual("escolheu", [U["loop.duracao"], D.textContent.trim()], [4, "Duração: 4 compassos"]); $("#tContagem").click(); t.igual("Contagem no transporte e nos Loops", [U["loop.contagem"], $("#btnCount").classList.contains("on")], [true, true]);
      vai("ritmo"); t.ok("sem loop, sem andamento do loop", $("#btnDoLoop").disabled); MOTOR.emitir("transporte", MOTOR.transporte()); t.ok("com loop, a duração já está definida", D.disabled && !$("#btnDoLoop").disabled); MOTOR.limpar(); $("#btnDoLoop").click(); t.igual("pede ao motor", MOTOR.log.map(c => c.acao), ["loop.andamento"]);
      MOTOR.emitir("transporte", MOTOR.transporte({ bpm: 118.518 })); const { ler } = await import("/estado/estado.js"); t.igual("mostra inteiro, guarda exato", [$("#tBpm").textContent, $("#bpm").textContent, ler("bateria.bpm")], ["119 BPM", "119", 118.52]); $("#tMais").click(); t.igual("+ vai para o próximo inteiro", U["bateria.bpm"], 120);
    }],

    ["Palco: Mudo em cada faixa. Ajustes: ganho de entrada", "cena=cheia", async t => {
      const p = $$("#pistas .pista")[1], b = p.querySelector(".b-mute"); b.click(); t.igual("mudo da 2", [MOTOR.ultimo["faixa.mudo"], b.getAttribute("aria-pressed"), p.querySelector(".situacao").textContent, faixa(2).classList.contains("muted")], [{ id: 2, v: true }, "true", "Mudo", true]);
      t.igual("ganho de fábrica", MOTOR.ultimo["entrada.ganho"], 0); regua("geral.ganho", 75); await espera(30); t.igual("ganho, nos dois lugares", [MOTOR.ultimo["entrada.ganho"], ...$$('[data-regua="geral.ganho"]').map(e => e.nextElementSibling.textContent)], [10, "10 dB", "10 dB"]); await espera(1100); t.igual("guardado nos ajustes", JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "app").pop().valor).ganho, 75);
    }],

    ["Voltar e avançar entre as páginas, e o menu", "", async t => {
      const V = $("#voltar"), A = $("#avancar"), secao = () => $$('[data-pagina="ajustes"] [data-secao]').filter(x => !x.hidden).map(x => x.dataset.secao).join(); t.igual("no começo, nada para voltar", [V.disabled, A.disabled], [true, true]); vai("loops"); $("#latencia").click(); $('[data-aba="sobre"]').click(); vai("voz"); V.click(); t.igual("volta à página, na seção em que estava", [pagina(), secao()], ["ajustes", "sobre"]);
      V.click(); t.igual("mais uma", pagina(), "loops"); tecla("ArrowRight", "ArrowRight", { altKey: true }); t.igual("Alt + → avança", pagina(), "ajustes"); tecla("ArrowLeft", "ArrowLeft", { altKey: true }); t.igual("Alt + ← volta", pagina(), "loops"); dispatchEvent(new MouseEvent("mouseup", { button: 4, cancelable: true })); t.igual("botão lateral do mouse", pagina(), "ajustes"); vai("ritmo"); t.igual("uma página nova apaga o que estava à frente", [A.disabled, V.disabled], [true, false]); V.click(); V.click(); V.click(); t.igual("até o começo", [pagina(), V.disabled], ["palco", true]);
      const N = $(".nav"), M = $("#abrirMenu"), largura = () => N.getBoundingClientRect().width, corpo = () => $(".corpo").getBoundingClientRect(), aberto = () => N.classList.contains("aberto") && M.getAttribute("aria-expanded") === "true"; t.ok("começa fechado, sem ocupar lugar", !aberto() && largura() === 0); const onde = JSON.stringify(M.getBoundingClientRect()); M.click(); t.ok("abre ao lado da página, sem cobrir", aberto() && largura() > 80 && Math.abs(corpo().left - largura()) < 1 && Math.abs(corpo().right - innerWidth) < 1, `${largura()} ${corpo().left}`); t.igual("o botão fica no mesmo lugar", JSON.stringify(M.getBoundingClientRect()), onde); vai("timbre"); vai("voz"); aponta($(".corpo"), "pointerdown", 600, 300); $(".corpo").click(); tecla("Escape", "Escape"); t.ok("trocar de página, clicar fora e Esc não fecham", aberto() && pagina() === "voz"); await espera(1100); t.igual("fica como a pessoa deixou", JSON.parse(MOTOR.comandos("dados.salvar").filter(x => x.chave === "app").pop().valor).menu, 1); M.click(); t.ok("o mesmo botão fecha", !aberto() && largura() === 0);
    }],

    ["Voz: microfone, ganho e reverb que entra e sai", "", async t => {
      const P = MOTOR.param, U = MOTOR.ultimo, R = v => aba("voz.reverbLigado", v), v = async () => { await espera(30); return P["voz.reverb"]; }; t.igual("de fábrica: reverb ligado, sem harmonia nem efeito", [await v(), P["voz.harmonia"], P["voz.zoeira"], R(1).getAttribute("aria-pressed")], [30, 0, 0, "true"]); R(0).click(); t.igual("desligado", [await v(), $('[data-regua="voz.reverb"]').disabled], [0, true]); regua("voz.reverb", 60); t.igual("mexer desligado não liga", await v(), 0); R(1).click(); t.igual("ligado volta com a quantidade", await v(), 60);
      vai("voz"); $('[data-pagina="voz"] #ddVoz .dd-btn').click(); [...$$('[data-pagina="voz"] #ddVoz .dd-opt')].at(-1).click(); t.igual("microfone na própria página, o mesmo das Configurações", [U.voz, $('[data-secao="audio"] #ddVoz .dd-value').textContent], ["", "Nenhum"]); regua("geral.ganhoVoz", 65); await espera(30); t.igual("ganho", U["voz.ganho"], 6);
    }],

    ["Enviar feedback", "", async t => {
      const J = $("#feedback"), E = $("#feedbackEnviar"), U = MOTOR.ultimo, diz = () => $("#toastMsg").textContent; $("#abrirMenu").click(); $("#menuFeedback").click(); t.ok("abre pelo menu, sem texto não envia", !J.hidden && E.disabled); MOTOR.limpar(); tecla("Digit1", "1"); t.igual("digitar não aciona atalhos", MOTOR.log, []);
      escreve($("#feedbackTexto"), "O loop & a bateria\nsaíram do tempo"); E.click(); E.click(); const f = U["feedback.enviar"]; t.igual("problema, uma vez só", [f.tipo, f.mensagem, f.dados.startsWith("PowerLoop 0.0.0\nDriver"), MOTOR.comandos("feedback.enviar").length, E.textContent, E.disabled], ["Problema", "O loop & a bateria\nsaíram do tempo", true, 1, "Enviando…", true]); t.ok("nenhum nome de aparelho", !/Placa|fifine|USB|Fones/.test(f.dados), f.dados);
      MOTOR.emitir("feedbackEnviado", false); t.igual("não enviou: o texto continua", [J.hidden, $("#feedbackTexto").value.length > 10, E.disabled, diz()], [false, true, false, "Não foi possível enviar o feedback"]); E.click(); MOTOR.emitir("feedbackEnviado", true); t.igual("enviou", [J.hidden, $("#feedbackTexto").value, diz()], [true, "", "Feedback enviado"]);
      vai("ajuda"); $("#abrirFeedback").click(); $$("[data-tipo-de-feedback]")[1].click(); $("#feedbackDados").click(); escreve($("#feedbackTexto"), "Mais pedais"); E.click(); t.igual("sugestão, só com a versão", [U["feedback.enviar"].tipo, U["feedback.enviar"].mensagem, U["feedback.enviar"].dados], ["Sugestão", "Mais pedais", "PowerLoop 0.0.0"]);
    }],

    ["Preset de fábrica melhorado: só muda para quem não mexeu nele", "salvos=novo", async t => {
      const { lerSalvos } = await import("/estado/salvos.js"), { predefinicoes } = await import("/estado/predefinicoes.js"), l = JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "predefinicoes").pop().valor), marca = JSON.stringify(l.map(p => p.id)), velho = { versao: 1, knobs: { "sat.ganho": 50 }, grupos: { instrumento: 0 }, pedais: { "sat.on": true }, cadeia: ["sat"] }; l[1].estado = velho; l[3].estado = velho; l[3].alterado = l[3].criado + 60000;
      lerSalvos({ predefinicoes: JSON.stringify(l), fabrica: marca }); t.igual("Blues novo, Solo da pessoa", [predefinicoes.lista[1].estado.pedais["blues.on"], predefinicoes.lista[3].estado.pedais["sat.on"]], [true, true]); t.ok("Solo de fábrica sem delay", !(await import("/estado/presets-de-fabrica.js")).PRESETS_DE_FABRICA[3].pedais.includes("delay"));
    }],

    ["Plugins: catálogo, baixar, usar e remover", "salvos=novo", async t => {
      const catalogo = () => { vai("pedais"); $('[data-pagina="pedais"] [data-aba="catalogo"]').click(); }, P = MOTOR.param, ate = async f => { for (let i = 0; i < 300 && !f(); i++) await espera(10); return !!f(); }, C = id => $(`[data-plugin="${id}"]`), diz = () => $("#toastMsg").textContent, opcoes = () => $$("[data-pedal]").map(e => e.dataset.pedal), { PEDAIS, PARAMETROS } = await import("/estado/parametros.js"), { predefinicoes } = await import("/estado/predefinicoes.js"), { plugins } = await import("/estado/plugins.js"); tecla("Escape", "Escape");
      t.igual("quem baixa o app agora: só os pedais base", opcoes().sort(), ["blues", "boost", "chorus", "comp", "delay", "dist", "fuzz", "gate", "hard", "oitavas", "phaser", "rev", "tremolo", "wah"]); MOTOR.limpar(); vai("timbre"); vai("pedais"); $("#maisPedais").click(); t.igual("nada é baixado antes de abrir a página; nela, só o catálogo", MOTOR.comandos("plugins.ler"), ["catalogo"]); t.ok("catálogo", await ate(() => C("funk-rock"))); t.ok("pacotes e avulsos", $$('[data-grupo-de-plugins="pacotes"] [data-plugin]').length >= 5 && $$('[data-grupo-de-plugins="avulsos"] [data-plugin]').length >= 2);
      const todos = $$("[data-plugin]").map(e => e.dataset.plugin), eram = predefinicoes.lista.length; for (const id of todos) { C(id).querySelector('[data-a="baixar"]').click(); t.ok(id + ": baixou", await ate(() => C(id) && C(id).querySelector('[data-a="remover"]')), diz()); }
      const novos = PEDAIS.filter(p => p.plugin); t.ok("pedais no lugar, com nome, cor e controles", novos.length >= 16 && novos.every(p => p.nome && p.cores && p.controles.length >= 3 && opcoes().includes(p.id))); t.igual("o motor conhece todos, na ordem", MOTOR.ultimo["pedais.receitas"].map(p => p.id), PEDAIS.filter(p => p.receita).map(p => p.id)); t.igual("e recebeu os valores de fábrica", novos.flatMap(p => p.controles.filter(([c, , v]) => P[`${p.id}.${c}`] !== v).map(([c]) => p.id + "." + c)), []); t.ok("drive antes do amplificador, modulação depois", (await import("/estado/parametros.js")).PRIMEIRO_DEPOIS_DO_AMP && novos.every(p => (p.receita.tipo === "drive") === (PEDAIS.indexOf(p) < PEDAIS.findIndex(x => x.id === "phaser"))));
      const l = predefinicoes.lista.slice(eram); t.ok("presets dos pacotes", l.length >= 12); vai("presets"); for (const p of l) { const i = predefinicoes.lista.indexOf(p); $$("#presetList .cartao")[i].querySelector('[data-a="usar"]').click(); await espera(20); const on = Object.keys(p.estado.pedais).filter(id => p.estado.pedais[id] && id !== "amp.on"); t.igual(p.nome, [on.filter(id => P[id] !== 1), on.length > 1, $('.topo [data-e="alterado"]').getClientRects().length], [[], true, 0]); }
      vai("timbre"); $('[data-pedal="tm-thrash"]').click(); await espera(30); t.igual("pedal de plugin na pedaleira", [P["tm-thrash.on"], $(".tablado > .pedal:not([hidden]) h2").textContent], [1, "Thrash"]); catalogo(); await ate(() => C("thrash-metal")); C("thrash-metal").querySelector('[data-a="remover"]').click(); await espera(30); t.igual("removeu os pedais, os presets e os valores", [opcoes().includes("tm-thrash"), predefinicoes.lista.some(p => p.id.startsWith("thrash-metal")), Object.keys(PARAMETROS).some(id => id.startsWith("tm-")), diz()], [false, false, false, "Thrash Metal removido"]);
      $("#toastBtn").click(); await espera(30); t.ok("Desfazer traz de volta", opcoes().includes("tm-thrash") && predefinicoes.lista.some(p => p.id === "thrash-metal-base")); const salvo = JSON.parse(MOTOR.comandos("dados.salvar").filter(v => v.chave === "plugins").pop().valor); t.igual("guardados no computador", salvo.length, todos.length);
      const { lerPlugins } = await import("/estado/plugins.js"); lerPlugins(JSON.stringify(salvo)); t.igual("abrir de novo: os mesmos, sem baixar", [plugins.instalados.length, PEDAIS.filter(p => p.plugin).length], [todos.length, novos.length]); t.igual("sem erros", MOTOR.erros, []);
    }],

    ["Plugins: arquivo ruim, sem internet e quem já usava o app", "", async t => {
      const { PEDAIS } = await import("/estado/parametros.js"), { plugins, lerPlugins } = await import("/estado/plugins.js"), eram = PEDAIS.length, chega = (arquivo, d) => MOTOR.emitir("plugin", { arquivo, texto: typeof d === "string" ? d : JSON.stringify(d) }), diz = () => $("#toastMsg").textContent; t.igual("quem já usava continua com os pedais que tinha", [plugins.instalados.map(p => p.id), $$("[data-pedal]").length], [["classicos"], 19]);
      const pedal = { id: "x-um", nome: "<b>Um</b>", grupo: "Drive", controles: [["ganho", "Drive", 900], ["inventado", "Y", 5]], cores: ["red", "#111111", "#222222"], receita: { tipo: "drive", ganhoMax: "muito", grave: 100 } }, bom = { powerloop: "plugin", id: "xis", nome: "Xis", versao: 1, pedais: [pedal, { ...pedal, id: "gate" }, { ...pedal, id: "x-dois", receita: { tipo: "codigo" } }] };
      for (const d of ["", "404: Not Found", { powerloop: "plugin", id: "outro" }, { ...bom, pedais: [] }, { ...bom, id: "../x" }]) { chega("xis", d); t.igual("recusado", [PEDAIS.length, diz()], [eram, "Não foi possível baixar o pacote"]); } chega("xis", bom); const p = PEDAIS.find(x => x.id === "x-um"); t.igual("só entra o que é válido", [PEDAIS.length, p.nome, p.controles, p.cores, p.receita], [eram + 1, "bUm/b", [["ganho", "Drive", 100]], null, { grave: 100, tipo: "drive", faixas: {} }]);
      lerPlugins("[]"); MOTOR.semRede = true; vai("pedais"); $('[data-pagina="pedais"] [data-aba="catalogo"]').click(); for (let i = 0; i < 200 && plugins.situacao !== "erro"; i++) await espera(10); t.ok("sem internet: avisa e deixa tentar", $("#pluginsAviso").textContent.includes("Não foi possível carregar o catálogo")); MOTOR.semRede = false; $("#pluginsAviso button").click(); for (let i = 0; i < 200 && !$("[data-plugin]"); i++) await espera(10); t.ok("tentou de novo", $("[data-plugin]"));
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
