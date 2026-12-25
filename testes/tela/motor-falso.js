// Ocupa o lugar do programa (C++) nos testes: guarda os comandos que a tela manda e responde como ele responde.
// Opções na URL: tamanho=<tamanho da interface, em %>, salvos=<nome em EXEMPLOS.salvos>, cena=cheia (4 faixas em estados diferentes), parado=1 (sem animação, para as imagens).
(() => {
  const op = new URLSearchParams(location.search), ouvintes = {}, X = window.EXEMPLOS;
  const M = window.MOTOR = {
    log: [], param: {}, ultimo: {}, erros: [], pronto: false,
    emitir: (nome, dado) => (ouvintes[nome] || []).forEach(f => f(dado)),
    comandos: acao => M.log.filter(c => c.acao === acao).map(c => c.valor),
    limpar: () => { M.log.length = 0; }
  };
  window.addEventListener("error", e => M.erros.push(e.message));
  window.addEventListener("unhandledrejection", e => M.erros.push(String(e.reason)));
  Element.prototype.setPointerCapture = () => {};     // os testes usam ponteiros simulados

  const onda = (n, seed) => Array.from({ length: n }, (_, i) => +(0.08 + 0.3 * Math.abs(Math.sin(i / 7 + seed)) * Math.abs(Math.cos(i * 1.7 + seed))).toFixed(4));
  M.transporte = (mais = {}) => Object.assign({
    tocando: true, bateria: false, bpm: 92, passo: -1, virada: false, instrumento: 0, dur: 8, seg: 2, pos: 0.25, compasso: 1, batida: 3,
    faixas: [
      { id: 1, estado: "tocando", instrumento: 0, gravado: 0, contagem: 0 }, { id: 2, estado: "tocando", instrumento: 1, gravado: 0, contagem: 0 },
      { id: 3, estado: "gravando", instrumento: 0, gravado: 3, contagem: 0 }, { id: 4, estado: "vazia", instrumento: 0, gravado: 0, contagem: 0 }]
  }, mais);
  M.cheia = () => {
    M.emitir("transporte", M.transporte());
    const inteira = { ini: 0, fim: 1, total: 8, aparos: [] };
    M.emitir("ondas", [
      { id: 1, picos: onda(140, 1), picosRec: [], inteiro: onda(140, 1), ...inteira },
      { id: 2, picos: onda(140, 4), picosRec: [], inteiro: onda(140, 4), ...inteira },
      { id: 3, picos: [], picosRec: onda(140, 9).map((v, i) => i < 60 ? v : 0) }]);
    M.emitir("nivel", { guitarra: 0.1, voz: 0.03, saida: 0 });
  };

  M.sincronia = (mais = {}) => ({ medindo: false, guitarra: { ajuste: 0, total: 20, medido: 0, aparelho: true }, microfone: { ajuste: 12, total: 71, medido: 0, aparelho: true }, ...mais });

  function responder() {
    M.emitir("dispositivos", structuredClone(X.dispositivos));
    M.emitir("status", { ...X.status });
    M.emitir("dados", { ...(X.salvos[op.get("salvos") || "vazio"]), ...(op.get("tamanho") ? { app: JSON.stringify({ versao: 1, tamanho: +op.get("tamanho") }) } : {}) });
    M.emitir("loops", structuredClone(X.loops));
    M.emitir("janela", { telaCheia: false, versao: "0.0.0" });
    if (op.get("cena") === "cheia") M.cheia();
    M.pronto = true;
  }

  window.__JUCE__ = { backend: {
    emitEvent(_, { acao, valor }) {
      valor = valor === undefined ? undefined : structuredClone(valor);
      M.log.push({ acao, valor });
      if (acao === "param") M.param[valor.id] = valor.v; else M.ultimo[acao] = valor;
      if (acao === "pronto") setTimeout(responder, 0);
      if (acao === "plugins.ler") fetch(`/plugins/${valor}.json`).then(r => r.ok ? r.text() : "").then(texto => M.emitir("plugin", { arquivo: valor, texto: M.semRede ? "" : texto }));
      if (acao === "sincronia.pedir") M.emitir("sincronia", M.sincronia());
    },
    addEventListener: (nome, f) => { (ouvintes[nome] = ouvintes[nome] || []).push(f); }
  } };

  if (op.get("parado")) document.write("<style>*,*::before,*::after{animation:none!important;transition:none!important;caret-color:transparent!important}</style>");
})();
