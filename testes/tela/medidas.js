// Confere o encaixe em um tamanho de janela, página por página: nada fora da largura, sobreposto, estreito demais ou com o texto cortado.
// Roda na página do app, dentro de um quadro do tamanho testado, e avisa quem abriu.
(() => {
  if (new URLSearchParams(location.search).get("medir") === null) return;
  const $$ = (s, r = document) => [...r.querySelectorAll(s)], E = nome => document.querySelector(`[data-e="${nome}"]`), espera = ms => new Promise(r => setTimeout(r, ms));
  const estilo = e => getComputedStyle(e), caixa = e => e.getBoundingClientRect(), nome = e => (e.dataset && e.dataset.e ? "#" + e.dataset.e : "." + String(e.className.baseVal ?? e.className).trim().split(/\s+/).slice(0, 2).join(".")) + " " + (e.textContent || "").trim().replace(/\s+/g, " ").slice(0, 26);
  const visivel = e => { const r = caixa(e); return r.width > 0 && r.height > 0 && estilo(e).visibility !== "hidden"; };
  const SOLTOS = ".wave, .onda, .k-dial, svg, .af-escala, .speaker";     // por dentro, as partes são sobrepostas de propósito

  const TAMANHO = +(new URLSearchParams(location.search).get("tamanho") || 100), MINIMO = 24 * Math.min(1, TAMANHO / 100) - .1;     // botões: 24 px, ou menos se a pessoa reduziu a interface

  function confere(raiz) {
    const W = innerWidth, r = [], todos = $$("*", raiz).filter(e => !e.closest("svg") && visivel(e));
    for (const e of todos) {
      const q = caixa(e), dentro = e.parentElement.closest(SOLTOS);
      if ((q.right > W + 1 || q.left < -1) && !e.closest(".abas, .lado, .cadeia")) r.push("fora da janela: " + nome(e));
      if (dentro) continue;
      if (estilo(e).display !== "inline" && !e.closest(".corta") && !e.querySelector(".corta") && [...e.childNodes].some(x => x.nodeType === 3 && x.data.trim()) && e.scrollWidth > e.clientWidth + 1) r.push(`texto cortado: ${nome(e)} (${e.scrollWidth} em ${e.clientWidth})`);
      if (e.matches("button") && (q.height < MINIMO || q.width < MINIMO)) r.push("botão pequeno: " + nome(e));
      if (e.matches("input[type=range]") && q.width < 70) r.push("controle estreito: " + nome(e));
      const pai = e.parentElement, d = pai && raiz.contains(pai) ? caixa(pai) : null;
      if (d && d.width > 0 && !e.matches(".k-label") && !["absolute", "fixed"].includes(estilo(e).position) && !["auto", "scroll", "hidden"].includes(estilo(pai).overflowX) && estilo(e).display !== "inline" && (q.right > d.right + 1.5 || q.left < d.left - 1.5)) r.push(`passa do lugar: ${nome(e)} (${Math.round(q.width)} em ${Math.round(d.width)})`);
      if (e.matches(SOLTOS)) continue;
      const k = [...e.children].filter(x => !x.closest("svg") && visivel(x) && !["absolute", "fixed"].includes(estilo(x).position) && estilo(x).display !== "inline").map(x => [x, caixa(x)]);
      for (let i = 0; i < k.length; i++) for (let j = i + 1; j < k.length; j++) {
        const [a, p] = k[i], [b, s] = k[j];
        if (Math.min(p.right, s.right) - Math.max(p.left, s.left) > 1.5 && Math.min(p.bottom, s.bottom) - Math.max(p.top, s.top) > 1.5) r.push("sobrepostos: " + nome(a) + " / " + nome(b));
      }
    }
    for (const s of [".corpo", ".topo", ".trans", ".casca"]) { const e = document.querySelector(s); if (e.scrollWidth > e.clientWidth + 1) r.push(`${s} anda para o lado: ${e.scrollWidth} em ${e.clientWidth}`); }
    // rótulos vizinhos de botões giratórios
    $$(".botoes, .giros", raiz).filter(visivel).forEach(g => { const l = $$(".k-label", g).map(x => { const n = document.createRange(); n.selectNodeContents(x); return [x, n.getBoundingClientRect()]; }); l.forEach(([a, p], i) => l.slice(i + 1).forEach(([b, s]) => { if (Math.min(p.right, s.right) - Math.max(p.left, s.left) > -2 && Math.min(p.bottom, s.bottom) - Math.max(p.top, s.top) > 1) r.push("rótulos encostados: " + a.textContent + " / " + b.textContent); })); });
    return r;
  }
  // toque: em volta do meio de cada controle, 40 px que respondem a ele. O sequenciador tem 16 casas por linha, e o menu do celular deitado, 10 páginas em 390 px
  const PARA_TOCAR = "button, .t-campo, input[type=range], .k-dial, .k-val.digita, .w-alca";
  function confereToque(raiz) {
    const z = TAMANHO / 100, r = [];
    for (const e of $$(PARA_TOCAR, raiz)) {
      if (!visivel(e) || e.disabled || e.matches(".cell, .mini-corpo") || e.closest(".previa")) continue;
      e.scrollIntoView({ block: "center", inline: "center" });
      const q = caixa(e), x = q.left + q.width / 2, y = q.top + q.height / 2, minimo = (e.closest(".nav") && innerHeight <= 420 ? 34 : 39) * z - 1;
      const vai = (a, b) => { let n = 0; for (; n < 40 * z; n++) { const p = document.elementFromPoint(x + a * n, y + b * n); if (!p || !e.contains(p)) break; } return n; };      // até onde responde, a partir do meio
      const largura = vai(-1, 0) + vai(1, 0), altura = vai(0, -1) + vai(0, 1);
      if (largura < (e.matches(".w-tr") ? 24 : minimo) || altura < minimo) r.push(`toque estreito: ${nome(e)} (${largura} × ${altura})`);
    }
    return r;
  }
  // janelas flutuantes: inteiras e no centro
  function confereJanela(qual) {
    E("toast").hidden = true;                                 // um aviso de antes fica por cima dos botões
    const el = E(qual).querySelector(".modal-box"), q = caixa(el), W = innerWidth, H = innerHeight, r = confere(el).concat(confereToque(el)); el.scrollTop = 0;
    if (q.left < 0 || q.top < 0 || q.right > W || q.bottom > H) r.push("não cabe");
    if (Math.abs((q.left + q.right) / 2 - W / 2) > 1 || Math.abs((q.top + q.bottom) / 2 - H / 2) > 1) r.push("fora do centro");
    return r.map(x => qual + ", " + x);
  }
  // listas: inteiras na janela e por cima de tudo
  function confereListas(raiz, onde) {
    return $$(".dd", raiz).filter(dd => visivel(dd) && !dd.querySelector(".dd-btn").disabled).slice(0, 8).flatMap(dd => {
      const r = [], qual = `lista ${dd.dataset.e || "do instrumento da faixa"}, ${onde}`;
      dd.scrollIntoView({ block: "center" }); dd.querySelector(".dd-btn").click();
      const q = caixa(dd.querySelector(".dd-panel")), x = q.left + q.width / 2, y = dd.classList.contains("acima") ? q.top + 8 : q.bottom - 8;
      if (q.left < 0 || q.right > innerWidth) r.push(`fora da janela: ${qual} (${Math.round(q.left)} a ${Math.round(q.right)})`);
      const porCima = document.elementFromPoint(x, y); if (!dd.contains(porCima)) r.push(`coberta: ${qual} (por ${porCima ? porCima.className || porCima.tagName : "nada"}, em ${Math.round(x)} × ${Math.round(y)}, lista de ${Math.round(q.top)} a ${Math.round(q.bottom)}${dd.classList.contains("acima") ? ", para cima" : ""})`);
      dd.querySelector(".dd-btn").click();
      return r;
    });
  }

  window.addEventListener("load", async () => {
    const r = [], anota = (onde, l) => r.push(...new Set(l.map(x => onde + ", " + x)));
    try {
      while (!MOTOR.pronto) await espera(10);
      const { ir } = await import("/estado/navegacao.js");
      await document.fonts.ready; await espera(100);
      if (visivel(E("abrirMenu"))) E("abrirMenu").click();      // aberto do começo ao fim: é quando as páginas têm menos espaço
      anota("menu", [...confere(document.querySelector(".nav")), ...confereToque(document.querySelector(".nav"))]);
      anota("estrutura", [".topo", ".trans"].flatMap(s => [...confere(document.querySelector(s)), ...confereToque(document.querySelector(s))])); r.push(...confereListas(document.querySelector(".topo"), "barra"));
      const PAGINAS = ["palco", "timbre", "loops", "ritmo", "voz", "presets:todos", "presets:setups", "pedais:meus", "pedais:catalogo", "biblioteca:loops", "biblioteca:gravadas", "biblioteca:musicas", "estudio", ...["audio", "transmissao", "desempenho", "atalhos", "interface", "sobre"].map(s => "ajustes:" + s), "ajuda", "mais"];
      for (const p of PAGINAS) {
        ir(...p.split(":")); await espera(15); if (p === "pedais:catalogo") for (let i = 0; i < 300 && !document.querySelector("[data-plugin]"); i++) await espera(10);
        const pagina = document.querySelector(`.pagina:not([hidden])`);
        anota(p, [...confere(pagina), ...confereToque(pagina)]); r.push(...confereListas(pagina, p));
        const q = $$(".pagina > *", document).filter(visivel).pop(), corpo = document.querySelector(".corpo"); corpo.scrollTop = 1e6;
        if (q && caixa(q).bottom > caixa(corpo).bottom + 1) r.push(p + ": o fim da página não aparece"); corpo.scrollTop = 0;
      }
      ir("loops"); await espera(15); E("tracks").querySelector(".b-cut").click(); E("tracks").querySelector(".b-aparar").click(); await espera(40); anota("editando", confere(E("tracks").firstElementChild));
      document.documentElement.classList.add("toque"); anota("editando com o dedo", [...confere(E("tracks").firstElementChild), ...confereToque(E("tracks").firstElementChild)]); document.documentElement.classList.remove("toque");
      E("btnNovo").click(); await espera(15); r.push(...confereJanela("salvarLoop")); E("salvarLoop").querySelector('[data-e="fechar"]').click();
      { const { mudar, ler } = await import("/estado/estado.js"), antes = ler("cadeia"); mudar("cadeia", ["gate", "wah", "comp", "dist", "sat", "chorus", "delay", "rev"]); ir("palco"); await espera(15); const c = document.querySelector(".corpo");
        if (TAMANHO === 100 && innerWidth >= 1280 && innerHeight >= 688 && innerWidth > innerHeight && c.scrollHeight > c.clientHeight + 1) r.push(`palco com 8 pedais não cabe (${c.scrollHeight} em ${c.clientHeight})`);
        anota("palco com 8 pedais", confere(document.querySelector(".palco"))); mudar("cadeia", antes); }
      ir("timbre"); for (const b of $$("[data-pedal]")) {
        b.click(); await espera(5); document.querySelector(".corpo").scrollTop = 0; const pisante = caixa($$(".tablado > .pedal .pisa").find(visivel)).bottom, fim = caixa(document.querySelector(".corpo")).bottom;
        if (TAMANHO === 100 && innerWidth >= 1280 && innerHeight >= 688 && pisante > fim - 4) r.push(`pedal ${b.dataset.pedal}: pisante cortado (${Math.round(pisante)} em ${Math.round(fim)})`);      // no computador, liga e desliga sem rolar a página
        anota("pedal " + b.dataset.pedal, [...confere(E("destaque")), ...confereToque(E("destaque"))]);
      } anota("todos os pedais", confere(E("cadeia").parentElement)); E("abrirAmp").click(); await espera(5); anota("amplificador", [...confere(E("destaque")), ...confereToque(E("destaque"))]);
      ir("palco"); await espera(15); anota("palco com todos os pedais", confere(document.querySelector(".palco")));
      const pr = document.querySelector("#presetList, [data-e=presetList]"); const acao = (lugar, titulo) => { lugar.querySelector(".mais-acoes .dd-btn").click(); [...lugar.querySelectorAll(".dd-opt")].find(o => o.textContent.startsWith(titulo)).click(); };
      for (const [pagina, qual] of [["presets:todos", () => pr.children[6]], ["biblioteca:loops", () => E("loopList").firstElementChild]]) { ir(...pagina.split(":")); await espera(10); const l = qual(); for (const x of ["Excluir", "Renomear", "Substituir"]) { acao(l, x); anota(`${pagina}, ${x}`, confere(l)); l.querySelector('[data-a="nao"]').click(); } }
      E("presetNovo").click(); await espera(15); r.push(...confereJanela("salvar")); E("salvar").querySelector('[data-e="fechar"]').click(); ir("presets", "todos"); await espera(10); pr.children[6].querySelector('[data-a="usar"]').click(); E("presetNovo").click(); await espera(15); r.push(...confereJanela("salvar").map(x => x + ", com preset em uso")); E("salvar").querySelector('[data-e="fechar"]').click(); const { mudar } = await import("/estado/estado.js"); mudar("rev.mix", 99); anota("preset alterado", [...confere(document.querySelector(".topo")), ...confere(pr.children[6])]); ir("palco"); await espera(15); anota("palco com preset alterado", confere(document.querySelector(".palco"))); ir("biblioteca", "loops", true); await espera(20); anota("salvando um loop", confere(document.querySelector(".pagina:not([hidden])")));
      E("btnAfinador").click(); await espera(20); r.push(...confereJanela("afinador")); E("afinador").querySelector('[data-e="fechar"]').click();
      E("abrirSincronia").click(); await espera(20); r.push(...confereJanela("sincronia")); E("sincronia").querySelector('[data-e="fechar"]').click();
      ir("ajuda"); await espera(15); document.querySelectorAll(".ajuda .topico-nome").forEach(b => b.click()); await espera(15); anota("ajuda aberta", confere(document.querySelector('[data-pagina="ajuda"]')));
      ir("ajustes", "sobre"); await espera(15); MOTOR.emitir("backupAberto", { nome: "x", criado: 1766000000000, presets: 12, loops: 34 }); anota("restaurar backup", confere(document.querySelector('[data-secao="sobre"]')));
      E("abrirFeedback").click(); await espera(20); r.push(...confereJanela("feedback")); E("feedback").querySelector('[data-e="fechar"]').click();
      E("abrirInicio").click(); for (const n of [1, 2, 3]) { await espera(15); r.push(...confereJanela("inicio").map(x => `etapa ${n}, ${x}`)); if (n < 3) E("continuar").click(); } E("continuar").click();
      E("toast").hidden = true; E("verLicencas").click(); for (let i = 0; i < 300 && !E("licencas").querySelector(".topico"); i++) await espera(10); r.push(...confereJanela("licencas")); E("licencas").querySelector(".topico-nome").click(); r.push(...confereJanela("licencas")); E("licencas").querySelector('[data-e="fechar"]').click();
      MOTOR.emitir("aviso", "loop-ja-existe"); const av = caixa(E("toast")); if (av.left < 0 || av.right > innerWidth || av.bottom > caixa(document.querySelector(".trans")).top + 1) r.push("aviso por cima do transporte ou fora da janela");
      E("toast").hidden = true; ir("loops"); await espera(15); E("btnFechar").click(); if (!E("salvarLoop").hidden) E("loopNao").click(); await espera(15); { const p = document.querySelector('[data-pagina="loops"]'); anota("loop fechado", [...confere(p), ...confereToque(p)]); }
    } catch (e) { r.push("parou: " + e.message + " " + String(e.stack).split("\n")[1]); }
    MOTOR.erros.forEach(e => r.push("erro na página: " + e));
    parent.postMessage({ largura: innerWidth, altura: innerHeight, tamanho: TAMANHO, problemas: [...new Set(r)] }, "*");
  });
})();
