// As contas do corte: início, fim e trechos aparados, em frações da gravação inteira (0 a 1).
export const MAX_APAROS = 8;                                           // o motor aceita até 8
export const minimoAparo = c => c.total > 0 ? 0.02 / c.total : 0.005;  // 20 ms
export const minimoLoop = c => c.total > 0 ? Math.min(1, 0.15 / c.total) : 0.02;
export const aparado = c => c.aparos.reduce((s, r) => s + r.b - r.a, 0);
export const duracao = c => c.fim - c.ini - aparado(c);

// os trechos ficam dentro do corte, em ordem e sem se sobrepor
export function ajustaAparos(c) {
  const mt = minimoAparo(c), ok = [];
  for (const r of [...c.aparos].sort((p, q) => p.a - q.a)) {
    const a = Math.max(r.a, c.ini + mt), b = Math.min(r.b, c.fim - mt);
    if (b - a < mt) continue;
    if (ok.length && a <= ok[ok.length - 1].b) ok[ok.length - 1].b = Math.max(ok[ok.length - 1].b, b);
    else ok.push({ a, b });
  }
  c.aparos = ok;
}

// move uma alça: "ini", "fim" ou "a2" / "b2" (começo e fim do trecho aparado 2)
export const valorDaAlca = (c, qual) => qual === "ini" || qual === "fim" ? c[qual] : c.aparos[+qual.slice(1)]?.[qual[0]];
export function moverAlca(c, qual, x) {
  const m = minimoLoop(c), mt = minimoAparo(c);
  if (qual === "ini") c.ini = Math.max(0, Math.min(c.fim - m, x));
  else if (qual === "fim") c.fim = Math.min(1, Math.max(c.ini + m, x));
  else {
    const i = +qual.slice(1), r = c.aparos[i];
    if (!r) return;
    const antes = i > 0 ? c.aparos[i - 1].b : c.ini, depois = i < c.aparos.length - 1 ? c.aparos[i + 1].a : c.fim;
    if (qual[0] === "a") r.a = Math.max(antes + mt, Math.min(r.b - mt, x));
    else r.b = Math.min(depois - mt, Math.max(r.a + mt, x));
  }
  ajustaAparos(c);
}

// trecho novo, dentro do que aparece na tela (a a b): no ponto escolhido; sem ponto, à direita do último ajustado;
// sem nenhum dos dois, no maior espaço livre. Devolve o meio do trecho, ou null se não há espaço.
export function novoAparo(c, { a: va, b: vb }, alvo, ultimoFim) {
  const mt = minimoAparo(c), hi = Math.min(vb, c.fim), livres = [];
  let x = Math.max(va, c.ini);
  for (const r of [...c.aparos, { a: hi, b: hi }]) {
    const b = Math.min(r.a, hi);
    if (b - x >= mt * 4) livres.push({ a: x, b });
    x = Math.max(x, r.b);
  }
  if (!livres.length) return null;
  let meio = alvo, g = meio != null ? livres.find(l => meio >= l.a && meio <= l.b) : null;
  if (!g) {
    g = (ultimoFim != null && livres.find(l => l.a >= ultimoFim - mt)) || livres.reduce((m, l) => l.b - l.a > m.b - m.a ? l : m);
    meio = (g.a + g.b) / 2;
  }
  const larg = Math.min((g.b - g.a - 2 * mt) / 2, Math.max(mt, Math.min((vb - va) * 0.04, (g.b - g.a) * 0.2)));
  meio = Math.max(g.a + mt + larg, Math.min(g.b - mt - larg, meio));
  c.aparos.push({ a: meio - larg, b: meio + larg });
  ajustaAparos(c);
  return { meio, fim: meio + larg };
}

// ponto da gravação inteira ↔ ponto do loop que toca
export function posicaoNoLoop(c, g) {
  const d = duracao(c), x = c.aparos.reduce((x, r) => g > r.a ? x - (Math.min(g, r.b) - r.a) : x, g - c.ini);
  return d > 0 ? Math.max(0, Math.min(1, x / d)) : 0;
}
export const posicaoNaGravacao = (c, pos) => c.aparos.reduce((x, r) => x >= r.a ? x + r.b - r.a : x, c.ini + pos * duracao(c));
