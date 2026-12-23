// Aviso de que algo mudou. Quem quer saber se inscreve com ouvir() e recebe de volta a função para sair.
export function sinal() {
  const quem = new Set();
  return {
    ouvir(f) { quem.add(f); return () => quem.delete(f); },
    avisa(...dados) { [...quem].forEach(f => f(...dados)); }
  };
}
