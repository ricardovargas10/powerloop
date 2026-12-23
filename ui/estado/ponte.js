// Ligação com o programa (motor de som, em C++): cmd() manda um comando, ouvir() recebe um evento.
const programa = window.__JUCE__ && window.__JUCE__.backend;
export const cmd = (acao, valor) => { if (programa) programa.emitEvent("comando", { acao, valor }); };

// erros da tela vão para o registro do programa (registro.txt, no computador da pessoa)
let registrados = 0;
const registrar = texto => { if (++registrados <= 50) cmd("registro", String(texto).slice(0, 1000)); };
window.addEventListener("error", e => registrar(`${e.message} (${String(e.filename || "").split("/").pop()}:${e.lineno})`));
window.addEventListener("unhandledrejection", e => registrar((e.reason && (e.reason.stack || e.reason.message)) || e.reason));

export const ouvir = (evento, f) => { if (programa) programa.addEventListener(evento, f); };
