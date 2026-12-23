// Confere o encaixe da tela em um tamanho de janela: nada fora da largura, sobreposto ou com o texto cortado.
// Roda na página do app, dentro de um quadro do tamanho testado, e avisa quem abriu.
(() => {
  if (new URLSearchParams(location.search).get("medir") === null) return;
  const $$ = (s, r = document) => [...r.querySelectorAll(s)], espera = ms => new Promise(r => setTimeout(r, ms));
  const visivel = e => { const r = e.getBoundingClientRect(); return r.width > 0 && r.height > 0 && getComputedStyle(e).visibility !== "hidden"; };
  const nome = e => (e.dataset.e ? "#" + e.dataset.e : "." + [...e.classList].slice(0, 2).join(".")) + " " + (e.textContent || "").trim().replace(/\s+/g, " ").slice(0, 28);
  const E = (nome, dentro = "") => document.querySelector(`[data-e="${nome}"]${dentro}`);
  const PECAS = ".modal-tabs button, .m-row > *, .m-new > *, .topbar > *, .scenes > *, .lp-master > *, .track, .track > *:not(.marca), .add-track, .pedals .pedal, .pedals .pedal .knob, .pedals .pedal .seg, .amp, .amp .knob, .cab-badge, .voice, .voice .knob, .voice .chip, .dr-left > *, .dr-styles .chip, .steps, .dr-right > *";
  const GRUPOS = ".modal-head, .modal-tabs, .m-row, .m-new, .looper > .p-head, .topbar, .scenes, .lp-master, .track, .p-head, .knobs, .amp-knobs, .t-actions, .t-btns, .dr-grid, .dr-left, .dr-right, .v-split, .v-row, .v-foot, .pedals, .row2";
  const TEXTOS = ".m-name, .m-col, .m-key span, .m-key button, .btn, .chip, .p-title, .p-sub, .p-top span, .k-label, .k-val, .tb-label, .section-title, .seg button, .fs-label, .t-label, .menu-btn, .modal-tabs button, .af-estado, .af-info";

  function confere(raiz) {
    const W = document.documentElement.clientWidth, r = [];
    $$(PECAS, raiz).filter(visivel).forEach(e => { const q = e.getBoundingClientRect(); if (q.right > W + 1 || q.left < -1) r.push("fora da janela: " + nome(e)); });
    $$(GRUPOS, raiz).forEach(g => {
      const k = [...g.children].filter(e => visivel(e) && getComputedStyle(e).position !== "absolute").map(e => [e, e.getBoundingClientRect()]);
      for (let i = 0; i < k.length; i++) for (let j = i + 1; j < k.length; j++) {
        const [a, p] = k[i], [b, q] = k[j];
        if (Math.min(p.right, q.right) - Math.max(p.left, q.left) > 1 && Math.min(p.bottom, q.bottom) - Math.max(p.top, q.top) > 1) r.push("sobrepostos: " + nome(a) + " / " + nome(b));
      }
    });
    $$(TEXTOS, raiz).filter(visivel).forEach(e => { if (getComputedStyle(e).display !== "inline" && e.scrollWidth > e.clientWidth + 1) r.push("texto cortado: " + nome(e)); });
    return r;
  }
  // janelas flutuantes: inteiras e no centro
  function confereJanela(el, qual) {
    const q = el.getBoundingClientRect(), W = innerWidth, H = innerHeight, r = [];
    if (q.left < 0 || q.top < 0 || q.right > W || q.bottom > H) r.push("janela não cabe: " + qual);
    if (Math.abs((q.left + q.right) / 2 - W / 2) > 1 || Math.abs((q.top + q.bottom) / 2 - H / 2) > 1) r.push("janela fora do centro: " + qual);
    return r;
  }

  window.addEventListener("load", async () => {
    let r = [];
    try {
      while (!MOTOR.pronto) await espera(10);
      await document.fonts.ready; await espera(150);
      r = confere(document);
      if (document.documentElement.scrollWidth > innerWidth) r.push("a página anda para o lado: " + document.documentElement.scrollWidth);
      // corte aberto e listas abertas
      E("tracks").querySelector(".b-cut").click(); await espera(60); r.push(...confere(E("tracks").firstElementChild).map(x => "cortando, " + x));
      const w = E("tracks").querySelector(".wave"), info = w.querySelector(".w-info").getBoundingClientRect(), ferr = w.querySelector(".w-tools").getBoundingClientRect();
      if (Math.min(info.right, ferr.right) > Math.max(info.left, ferr.left) && Math.min(info.bottom, ferr.bottom) > Math.max(info.top, ferr.top)) r.push("cortando: leitura e botões sobrepostos");
      E("tracks").querySelector(".b-ok").click();
      for (const dd of $$(".dd").slice(0, 8)) {
        const nomeDela = dd.dataset.e || "instrumento da faixa";
        dd.scrollIntoView({ block: "center" }); dd.querySelector(".dd-btn").click(); await espera(5);
        const q = dd.querySelector(".dd-panel").getBoundingClientRect(), x = Math.max(4, Math.min(innerWidth - 4, q.left + q.width / 2)), y = q.bottom - 8;
        if (q.left < 0 || q.right > innerWidth) r.push(`lista fora da janela: ${nomeDela} (${Math.round(q.left)} a ${Math.round(q.right)})`);
        if (y < innerHeight && !dd.contains(document.elementFromPoint(x, y))) r.push("lista coberta: " + nomeDela);
        dd.querySelector(".dd-btn").click();
      }
      scrollTo(0, 0);
      for (const aba of ["sons", "loops", "gravadas", "atalhos"]) {
        E("menuPanel", ` [data-tab="${aba}"]`).click(); await espera(30);
        r.push(...confereJanela(E("menu", " .modal-box"), aba), ...confere(E("menu")).map(x => aba + ", " + x)); E("menu").querySelector('[data-e="fechar"]').click();
      }
      E("btnAfinador").click(); await espera(30); r.push(...confereJanela(E("afinador", " .modal-box"), "afinador")); E("afinador").querySelector('[data-e="fechar"]').click();
      E("ddAtraso").querySelector(".dd-btn").click(); $$(".dd-opt", E("ddAtraso")).pop().click(); await espera(30); r.push(...confereJanela(E("sincronia", " .modal-box"), "sincronia"), ...confere(E("sincronia")).map(x => "sincronia, " + x));
    } catch (e) { r.push("parou: " + e.message); }
    MOTOR.erros.forEach(e => r.push("erro na página: " + e));
    parent.postMessage({ largura: innerWidth, altura: innerHeight, problemas: r }, "*");
  });
})();
