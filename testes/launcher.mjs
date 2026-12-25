// Testes do launcher. O publicar.py --launcher roda antes de publicar e para se algum falhar.
//   node testes/launcher.mjs [exe do launcher] [--fotos <pasta>]
// Abre o launcher de verdade, fora da tela, em pastas temporárias e com um servidor de mentira no lugar do GitHub. Clica como uma
// pessoa e confere os arquivos de cada canal. Nada da instalação do computador é lido ou alterado.
import fs from "node:fs"; import http from "node:http"; import os from "node:os"; import path from "node:path"; import { spawn, spawnSync } from "node:child_process"; import { setTimeout as dorme } from "node:timers/promises"; import { fileURLToPath } from "node:url";
const PROJETO = path.dirname(path.dirname(fileURLToPath(import.meta.url))), args = process.argv.slice(2), iFotos = args.indexOf("--fotos"), FOTOS = iFotos >= 0 ? args.splice(iFotos, 2)[1] : "";
const EXE = path.resolve(args[0] || path.join(PROJETO, "build/PowerLoopLauncher_artefacts/Release/PowerLoop Launcher.exe")), ANTIGO = path.join(PROJETO, "dist/PowerLoop-Launcher-v1.0.3.zip");
const [, a, b, c] = fs.readFileSync(path.join(PROJETO, "CMakeLists.txt"), "utf8").match(/POWERLOOP_LAUNCHER_VERSAO (\d+)\.(\d+)\.(\d+)/).map(Number), VERSAO = `${a}.${b}.${c}`, geracao = v => v.split(".").reduce((n, x) => n * 100 + +x, 0);
const TMP = fs.mkdtempSync(path.join(os.tmpdir(), "powerloop-launcher-")), t0 = Date.now();

// ---------- o PowerLoop de mentira: uma janela fora da tela que fecha sozinha ----------
const APP = path.join(TMP, "PowerLoop.exe");
fs.writeFileSync(TMP + "/app.cs", `using System.Windows.Forms; class P { static void Main() { var f = new Form { Text = "PowerLoop", StartPosition = FormStartPosition.Manual, Location = new System.Drawing.Point(-6000, -6000) }; var t = new Timer { Interval = 2500, Enabled = true }; t.Tick += (s, e) => Application.Exit(); Application.Run(f); } }`);
spawnSync(path.join(process.env.WINDIR, "Microsoft.NET/Framework64/v4.0.30319/csc.exe"), ["/nologo", "/target:winexe", "/out:" + APP, path.join(TMP, "app.cs")]);
const zipar = (zip, arq, nome) => spawnSync("python", ["-c", "import sys,zipfile; z=zipfile.ZipFile(sys.argv[1],'w'); z.write(sys.argv[2],sys.argv[3]); z.close()", zip, arq, nome]);
zipar(TMP + "/app.zip", APP, "PowerLoop.exe"); zipar(TMP + "/sem-programa.zip", TMP + "/app.cs", "leia.txt"); zipar(TMP + "/launcher.zip", EXE, "PowerLoop Launcher.exe");

// ---------- o GitHub de mentira ----------
const NOTAS = "### Novo\n- **Página Palco**, com presets e pedais.\n- Transmissão.\n\n### Corrigido\n- Som.\n\n<!-- launcher: 1 -->";
const versao = (tag, teste, mais = {}) => ({ tag, teste, notas: NOTAS, zip: "app.zip", ...mais });
const HOJE = [versao("v0.4.7", true), versao("v0.4.6", true), versao("v0.3.9", true), versao("v0.2.13", false), versao("v0.2.11", true), versao("v0.2.1", false)];
const LISTAS = {
  hoje: HOJE, futuro: [versao("v0.4.11", false), ...HOJE], minima: [versao("v0.4.11", false, { notas: NOTAS + "<!-- minima: 0.4.0 -->" }), ...HOJE], prazo: [versao("v0.4.11", false, { notas: NOTAS + "<!-- minima: 0.4.0 2099-03-01 -->" }), ...HOJE],
  ruim: [versao("v0.2.13", false, { zip: "sem-programa.zip" })], some: [versao("v0.2.13", false, { zip: "nao-existe.zip" })], vazia: [], lento: [versao("v0.2.13", false, { zip: "lento.zip" })], launcher: [versao("launcher-v9.0.0", false, { zip: "launcher.zip", notas: "x\n<!-- launcher: 90000 -->" }), ...HOJE]
};
const baixados = {}, servidor = http.createServer((q, r) => {
  const [, qual, k, tag, arq] = q.url.split("/");
  if (qual === "limite") { r.writeHead(403); return r.end("{}"); }
  if (qual === "baixar") {
    (baixados[k] ||= []).push(tag);
    if (arq === "lento.zip") { r.writeHead(200, { "content-length": 4194304 }); r.write(Buffer.alloc(1048576)); return; }
    if (!fs.existsSync(path.join(TMP, arq))) { r.writeHead(404); return r.end(); }
    const d = fs.readFileSync(path.join(TMP, arq)); r.writeHead(200, { "content-length": d.length }); return r.end(d);
  }
  r.writeHead(200, { "content-type": "application/json" });
  r.end(JSON.stringify(LISTAS[qual].map(v => ({ tag_name: v.tag, name: v.tag, draft: false, prerelease: v.teste, published_at: "2026-12-25T00:00:00Z", body: v.notas, assets: [{ name: v.tag.startsWith("launcher") ? "PowerLoop-Launcher.zip" : `PowerLoop-${v.tag}.zip`, size: 4404019, browser_download_url: `${URL_}/baixar/${k}/${v.tag}/${v.zip}` }] }))));
});
await new Promise(ok => servidor.listen(0, "127.0.0.1", ok));
const URL_ = "http://127.0.0.1:" + servidor.address().port;

// ---------- um cenário: uma pasta, um launcher e uma pessoa clicando ----------
let falhas = 0, n = 0; const fila = [];
const cenario = (nome, cfg, corpo) => fila.push(() => rodar(++n, nome, cfg, corpo));
async function rodar(k, nome, { estavel = "", teste = "", canal = "estavel", lista = "hoje", fora }, corpo) {
  const saida = ["\n" + nome], ok = (que, certo, obs = "") => { if (!certo) falhas++; saida.push((certo ? "  ok      " : "  FALHOU  ") + que + (certo || obs === "" ? "" : `  [${typeof obs === "string" ? obs : JSON.stringify(obs)}]`)); }, igual = (que, tem, quer) => ok(que, JSON.stringify(tem) === JSON.stringify(quer), `veio ${JSON.stringify(tem)}, esperado ${JSON.stringify(quer)}`);
  const pasta = path.join(TMP, "c" + k), le = f => { try { return fs.readFileSync(path.join(pasta, f), "utf8").trim(); } catch { return ""; } };
  for (const d of ["versoes", "tmp", "teste-area-de-trabalho", "teste-menu-iniciar"]) fs.mkdirSync(path.join(pasta, d), { recursive: true });
  for (const t of new Set([estavel, teste].filter(Boolean))) { fs.mkdirSync(path.join(pasta, "versoes", t)); fs.copyFileSync(APP, path.join(pasta, "versoes", t, "PowerLoop.exe")); }
  if (estavel) fs.writeFileSync(pasta + "/atual.txt", estavel); if (teste) fs.writeFileSync(pasta + "/atual-pre.txt", teste); fs.writeFileSync(pasta + "/escolha.txt", canal);
  let p, ws, id = 0, esp = {};
  const cdp = (method, params = {}) => Promise.race([new Promise(r => { const i = ++id; esp[i] = r; ws.send(JSON.stringify({ id: i, method, params })); }), dorme(4000).then(() => ({}))]);
  const js = async e => (await cdp("Runtime.evaluate", { expression: e, returnByValue: true })).result?.result?.value;
  const ate = async (e, ms = 9000) => { for (const fim = Date.now() + ms; Date.now() < fim; await dorme(60)) if (await js(e)) return true; return false; };
  async function abrir(exe = EXE) {
    p = spawn(exe, ["--pasta", pasta, "--api", fora ? "http://127.0.0.1:9/x" : `${URL_}/${lista}/${k}`, "--fora-da-tela"], { env: { ...process.env, TEMP: pasta + "/tmp", TMP: pasta + "/tmp", WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: "--remote-debugging-port=0" }, stdio: "ignore" });
    const porta = async () => { for (const base of [pasta + "/webview/EBWebView/DevToolsActivePort", pasta + "/webview/DevToolsActivePort"]) if (fs.existsSync(base)) return fs.readFileSync(base, "utf8").split("\n")[0]; };
    ws = null;
    for (let i = 0; i < 150 && !ws; i++) { try { const x = (await (await fetch(`http://127.0.0.1:${await porta()}/json`)).json()).find(x => x.type === "page"); const w = new WebSocket(x.webSocketDebuggerUrl); await new Promise((a, b) => { w.onopen = a; w.onerror = b; }); ws = w; } catch { await dorme(80); } }
    esp = {}; ws.onmessage = m => { const d = JSON.parse(m.data); if (esp[d.id]) esp[d.id](d); };
    await ate("document.readyState === 'complete' && !!document.querySelector('.launcher')");
  }
  const T = {
    ok, igual, js, ate, abrir, pasta, le, log: () => le("launcher.log"), pronto: () => ate("!document.body.classList.contains('abrindo')", 20000), baixou: () => baixados[k] || [], fechar: async () => { ws && ws.close(); p.kill(); await dorme(250); },
    clica: async s => { const r = await js(`(()=>{const e=document.querySelector(${JSON.stringify(s)});if(!e||e.disabled)return null;e.scrollIntoView({block:"nearest"});const r=e.getBoundingClientRect();return r.width?{x:r.left+r.width/2,y:r.top+r.height/2}:null})()`); if (!r) { ok("clique em " + s, false, "não está na tela"); return; } for (const type of ["mousePressed", "mouseReleased"]) await cdp("Input.dispatchMouseEvent", { type, ...r, button: "left", clickCount: 1 }); await dorme(120); },
    canais: () => [le("atual.txt"), le("atual-pre.txt")], versoes: () => fs.readdirSync(pasta + "/versoes").sort(),
    tela: async () => { const x = JSON.parse(await js(`JSON.stringify((()=>{const $=e=>document.querySelector('[data-e="'+e+'"]'),v=e=>$(e).offsetParent===null?"":$(e).textContent;return {botao:v("abrir"),instalada:v("instalada"),aviso:v("avisoTitulo"),texto:v("avisoTexto"),sim:v("avisoSim"),nao:v("avisoNao"),notas:v("notasTitulo")}})())`)); return x; },
    canal: async c => { await T.clica('[data-e="canal"] .dd-btn'); await T.clica(`[data-e="canal"] [data-valor="${c}"]`); await dorme(150); },
    terminar: () => ate(`document.querySelector('[data-e="progresso"]').hidden && !document.querySelector('[data-e="uso"]').hidden`, 12000),
    foto: async (arq, w = 1040, h = 640) => { if (!FOTOS) return; await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 1, mobile: false }); await dorme(350); const r = await cdp("Page.captureScreenshot", { format: "png" }); fs.mkdirSync(FOTOS, { recursive: true }); fs.writeFileSync(path.join(FOTOS, arq + ".png"), Buffer.from(r.result.data, "base64")); await cdp("Emulation.clearDeviceMetricsOverride"); await dorme(150); },
    encaixe: async () => { for (const [w, h] of [[1040, 640], [1000, 580], [640, 860], [464, 520], [1600, 900]]) { await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 1, mobile: false }); await dorme(120); const x = await js(`[...document.querySelectorAll(".launcher *")].filter(e=>{const r=e.getBoundingClientRect();return r.width&&!e.closest("svg")&&(r.right>innerWidth+1||r.left<-1||(getComputedStyle(e).display!=="inline"&&[...e.childNodes].some(t=>t.nodeType===3&&t.data.trim())&&e.scrollWidth>e.clientWidth+1))}).map(e=>e.className+" "+e.textContent.trim().slice(0,30)).slice(0,4).join("; ")`); ok(`encaixe em ${w} × ${h}`, x === "", x); } await cdp("Emulation.clearDeviceMetricsOverride"); await dorme(120); }
  };
  try { await abrir(); await corpo(T); } catch (e) { ok("o cenário terminou", false, e.message); }
  try { await T.fechar(); } catch {}
  console.log(saida.join("\n"));
}

// ---------- cenários ----------
cenario("Os dois canais com atualização: cada um só muda com o clique nele", { estavel: "v0.2.1", teste: "v0.2.11", canal: "teste" }, async t => {
  await t.pronto(); t.igual("Pre-release", await t.tela(), { botao: "Abrir", instalada: "Versão instalada: 0.2.11", aviso: "Atualização disponível", texto: "PowerLoop 0.4.7, 4,2 MB", sim: "Atualizar", nao: "Mais tarde", notas: "Novidades da 0.4.7" });
  t.igual("notas em partes, sem as marcações", await t.js(`[...document.querySelectorAll('[data-e="notas"] h3, [data-e="notas"] p')].map(e=>e.innerHTML).join("|")`), "Novo|<b>Página Palco</b>, com presets e pedais.|Transmissão.|Corrigido|Som."); await t.foto("1-atualizacao"); await t.foto("1-em-pe", 640, 860); await t.encaixe();
  await t.clica('[data-e="avisoSim"]'); await t.terminar(); t.igual("atualizou só o Pre-release", [t.canais(), t.versoes()], [["v0.2.1", "v0.4.7"], ["v0.2.1", "v0.4.7"]]); t.igual("aviso", (await t.tela()).aviso, "Instalação concluída"); await t.foto("2-instalado");
  await t.canal("estavel"); let x = await t.tela(); t.igual("Release com a versão dele", [x.instalada, x.texto, x.notas], ["Versão instalada: 0.2.1", "PowerLoop 0.2, 4,2 MB", "Novidades da 0.2"]); t.igual("trocar de canal não muda nada", t.canais(), ["v0.2.1", "v0.4.7"]); await t.foto("3-release");
  await t.clica('[data-e="avisoSim"]'); await t.terminar(); t.igual("atualizou só o Release", t.canais(), ["v0.2.13", "v0.4.7"]); x = await t.tela(); t.igual("pronto para abrir", [x.botao, x.instalada], ["Abrir", "Versão instalada: 0.2"]);
});
cenario("Release fechou o número que o Pre-release já tem", { estavel: "v0.2.13", teste: "v0.4.11", canal: "estavel", lista: "futuro" }, async t => {
  await t.pronto(); t.igual("oferece, sem trocar sozinho", [(await t.tela()).texto, t.canais()], ["PowerLoop 0.4, 4,2 MB", ["v0.2.13", "v0.4.11"]]);
  await t.clica('[data-e="avisoSim"]'); await dorme(400); t.igual("usa o que já está no computador, sem baixar", [t.canais(), t.baixou(), t.versoes()], [["v0.4.11", "v0.4.11"], [], ["v0.4.11"]]);
});
cenario("Canal vazio: espera o clique em Instalar", { teste: "v0.4.7", canal: "teste" }, async t => {
  await t.pronto(); t.igual("em dia: sem aviso", (await t.tela()).aviso, ""); await t.foto("4-em-dia"); await t.canal("estavel"); const x = await t.tela(); t.igual("Release", [x.botao, x.instalada, x.aviso, t.canais()], ["Instalar", "Nenhuma versão instalada", "Canal Release não instalado", ["", "v0.4.7"]]); await t.foto("5-canal-vazio");
  await t.clica('[data-e="abrir"]'); await t.terminar(); t.igual("instalou só nele", t.canais(), ["v0.2.13", "v0.4.7"]);
});
cenario("Computador novo: instala o canal escolhido e cria os atalhos uma vez só", {}, async t => {
  await t.ate(`document.querySelector('[data-e="aviso"]').offsetParent && document.querySelector('[data-e="avisoTitulo"]').textContent === "Instalação concluída"`, 15000); await t.pronto(); t.igual("primeira instalação", t.canais(), ["v0.2.13", ""]);
  const atalhos = () => ["area-de-trabalho", "menu-iniciar"].map(x => fs.readdirSync(`${t.pasta}/teste-${x}`).join()); t.igual("atalhos", atalhos(), ["PowerLoop.lnk", "PowerLoop.lnk"]); t.ok("launcher na pasta fixa", fs.existsSync(t.pasta + "/Launcher/PowerLoop Launcher.exe"));
  await t.canal("teste"); t.igual("Pre-release espera o clique", [(await t.tela()).botao, t.canais()], ["Instalar", ["v0.2.13", ""]]);
  await t.fechar(); fs.rmSync(t.pasta + "/teste-area-de-trabalho/PowerLoop.lnk"); await t.abrir(t.pasta + "/Launcher/PowerLoop Launcher.exe"); await t.pronto(); t.igual("atalho apagado não volta", atalhos(), ["", "PowerLoop.lnk"]);
});
cenario("Mais tarde e Abrir", { estavel: "v0.2.1", teste: "v0.4.7" }, async t => {
  await t.pronto(); await t.clica('[data-e="avisoNao"]'); t.igual("o aviso sai", (await t.tela()).aviso, ""); await t.clica('[data-e="abrir"]');
  for (let i = 0; i < 60 && !/na frente|não apareceu/.test(t.log()); i++) await dorme(100); t.ok("abre a versão instalada e fica na frente", /abriu o PowerLoop v0\.2\.1/.test(t.log()) && /PowerLoop na frente/.test(t.log()), t.log().split("\n").slice(-2).join(" / ")); t.igual("sem trocar de versão", t.canais(), ["v0.2.1", "v0.4.7"]);
});
cenario("Versão mínima vencida e com prazo", { estavel: "v0.2.13", lista: "minima" }, async t => {
  await t.pronto(); const x = await t.tela(); t.igual("obrigatória: só dá para atualizar", [x.botao, x.aviso, x.sim, x.nao], ["Atualizar", "Atualização obrigatória", "", ""]); await t.foto("6-obrigatoria"); await t.clica('[data-e="abrir"]'); await t.terminar(); t.igual("atualizou", t.canais(), ["v0.4.11", ""]);
});
cenario("Versão mínima com prazo", { estavel: "v0.2.13", lista: "prazo" }, async t => { await t.pronto(); const x = await t.tela(); t.igual("recomenda, com a data", [x.botao, x.aviso, x.texto, x.nao], ["Abrir", "Atualização recomendada", "A versão 0.2 deixa de funcionar em 01/03/2099. Nova versão: 0.4.", "Mais tarde"]); });
cenario("Sem conexão", { estavel: "v0.2.13", fora: true }, async t => { await t.pronto(); const x = await t.tela(); t.igual("continua abrindo a instalada", [x.botao, x.aviso, x.texto, x.sim], ["Abrir", "Não foi possível verificar atualizações", "Verifique a conexão com a internet.", "Tentar novamente"]); await t.foto("7-sem-conexao"); });
cenario("Sem conexão na primeira vez", { fora: true }, async t => { await t.pronto(); const x = await t.tela(); t.igual("explica", [x.aviso, x.texto], ["Sem conexão", "A primeira instalação requer conexão com a internet."]); t.ok("Instalar desligado", await t.js(`document.querySelector('[data-e="abrir"]').disabled`)); });
cenario("Limite de consultas do servidor", { estavel: "v0.2.13", lista: "limite" }, async t => { await t.pronto(); t.igual("aviso", (await t.tela()).texto, "Limite de consultas atingido. Tente novamente em alguns minutos."); });
cenario("Arquivo sem o programa", { estavel: "v0.2.1", lista: "ruim" }, async t => { await t.pronto(); await t.clica('[data-e="avisoSim"]'); await t.terminar(); const x = await t.tela(); t.igual("falha, e a instalada continua", [x.aviso, x.sim, x.botao, t.canais()], ["Falha na instalação", "Tentar novamente", "Abrir", ["v0.2.1", ""]]); await t.foto("8-falha"); });
cenario("Arquivo fora do ar", { estavel: "v0.2.1", lista: "some" }, async t => { await t.pronto(); await t.clica('[data-e="avisoSim"]'); await t.terminar(); t.igual("falha", (await t.tela()).texto, "Download interrompido. Verifique a conexão com a internet."); await t.clica('[data-e="avisoSim"]'); await t.terminar(); t.igual("tentou de novo", t.baixou().length, 2); });
cenario("Download com porcentagem e Cancelar", { estavel: "v0.2.1", lista: "lento" }, async t => {
  await t.pronto(); await t.clica('[data-e="avisoSim"]'); t.ok("mostra o andamento", await t.ate(`document.querySelector('[data-e="progressoPorcento"]').textContent === "25%"`), await t.js(`document.querySelector('[data-e="progresso"]').textContent`)); t.igual("textos", await t.js(`["progressoTitulo","progressoTexto"].map(e=>document.querySelector('[data-e="'+e+'"]').textContent).join("|")`), "Atualização 0.2|1,0 MB de 4,0 MB"); await t.foto("9-baixando");
  await t.clica('[data-e="cancelar"]'); const x = await t.tela(); t.igual("voltou ao começo", [x.botao, x.aviso, t.canais()], ["Abrir", "Atualização disponível", ["v0.2.1", ""]]);
});
cenario("Todas as versões e opções", { teste: "v0.4.6", canal: "teste" }, async t => {
  await t.pronto(); await t.clica('[data-e="todas"]'); t.igual("lista do canal", await t.js(`[...document.querySelectorAll(".versao .t3")].map(e=>e.textContent).join()`), "0.4.7,0.4.6,0.3.9,0.2,0.2.11,0.2.1"); t.igual("marca a instalada", await t.js(`document.querySelector(".versao .dd-tag").parentNode.dataset.tag`), "v0.4.6"); await t.foto("10-versoes");
  await t.clica('[data-tag="v0.3.9"]'); t.igual("notas da escolhida", (await t.tela()).notas, "Novidades da 0.3.9"); await t.clica('[data-e="canal"] .dd-btn'); await t.foto("12-canais"); await t.clica('[data-e="opcoes"] .dd-btn'); t.ok("abrir uma lista fecha a outra", await t.js(`!document.querySelector('[data-e="opcoes"] .dd-panel').hidden && document.querySelector('[data-e="canal"] .dd-panel').hidden`)); t.igual("opções", await t.js(`document.querySelector('[data-e="opcoes"] .dd-panel').innerText.split("\\n").map(x=>x.trim()).filter(Boolean).join("|")`), `Verificar atualizações|Abrir pasta de instalação|Launcher ${VERSAO}`); await t.foto("11-opcoes");
});
cenario("Servidor sem versões", { lista: "vazia" }, async t => { await t.pronto(); t.igual("notas", await t.js(`document.querySelector('[data-e="notas"]').textContent`), "Nenhuma versão publicada"); });
cenario("O launcher se atualiza antes de tudo", { estavel: "v0.2.13", lista: "launcher" }, async t => {
  for (let i = 0; i < 120 && !/reabrindo/.test(t.log()); i++) await dorme(100); t.ok("baixou, trocou e reabriu", new RegExp(`atualizado da ${VERSAO.replaceAll(".", "\\.")} pra 9\\.0\\.0`).test(t.log()), t.log()); t.igual("número novo", t.le("Launcher/geracao.txt"), "90000"); t.igual("o PowerLoop não mudou", t.canais(), ["v0.2.13", ""]);
});
if (fs.existsSync(ANTIGO)) cenario("O launcher 1.0.3 recebe este", { teste: "v0.4.7", canal: "teste", lista: "deste" }, async t => {
  await t.fechar(); spawnSync("python", ["-c", "import sys,zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])", ANTIGO, t.pasta + "/antigo"]); fs.copyFileSync(t.pasta + "/antigo/PowerLoop Launcher.exe", t.pasta + "/Launcher/PowerLoop Launcher.exe"); fs.writeFileSync(t.pasta + "/Launcher/geracao.txt", "10003"); fs.writeFileSync(t.pasta + "/Launcher/versao.txt", "1.0.3"); fs.rmSync(t.pasta + "/launcher.log", { force: true });
  spawn(t.pasta + "/Launcher/PowerLoop Launcher.exe", ["--pasta", t.pasta, "--api", `${URL_}/deste/0`, "--fora-da-tela"], { env: { ...process.env, TEMP: t.pasta + "/tmp", TMP: t.pasta + "/tmp" }, stdio: "ignore" });
  for (let i = 0; i < 150 && !new RegExp(`\\[${VERSAO.replaceAll(".", "\\.")}\\] abriu`).test(t.log()); i++) await dorme(100); t.ok("trocou e reabriu na versão nova", new RegExp(`\\[${VERSAO.replaceAll(".", "\\.")}\\] abriu \\(depois de se atualizar\\)`).test(t.log()), t.log()); t.ok("arquivo idêntico", fs.readFileSync(t.pasta + "/Launcher/PowerLoop Launcher.exe").equals(fs.readFileSync(EXE)));
});
LISTAS.deste = [versao("launcher-v" + VERSAO, false, { zip: "launcher.zip", notas: `x\n<!-- launcher: ${geracao(VERSAO)} -->` }), ...HOJE];

await Promise.all(Array.from({ length: 4 }, async () => { while (fila.length) await fila.shift()(); }));
servidor.close(); servidor.closeAllConnections();
// fecha só o que saiu da pasta deste teste (os que se reabriram) e apaga a pasta
spawnSync("powershell", ["-NoProfile", "-Command", `Get-CimInstance Win32_Process | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.StartsWith('${TMP}') } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force }`]);
for (let i = 0; i < 12 && fs.existsSync(TMP); i++) { try { fs.rmSync(TMP, { recursive: true, force: true }); } catch { await dorme(300); } }
console.log(`\n${falhas ? "FALHAS: " + falhas : "TUDO CERTO"}  ·  launcher ${VERSAO}  ·  ${Math.round((Date.now() - t0) / 1000)} s`); process.exit(falhas ? 1 : 0);
