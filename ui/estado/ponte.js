// Ligação com o programa (motor de som, em C++): cmd() manda um comando, ouvir() recebe um evento.
const programa = window.__JUCE__ && window.__JUCE__.backend;
export const cmd = (acao, valor) => { if (programa) programa.emitEvent("comando", { acao, valor }); };
export const ouvir = (evento, f) => { if (programa) programa.addEventListener(evento, f); };
