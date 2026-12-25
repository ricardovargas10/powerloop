// Versões e notas: comparar, ler e dar nome. Só contas, sem estado e sem tela.
// MAJOR.MINOR.PATCH; "-1", "-2"… são correções (vêm DEPOIS da versão: 0.2.7-1 é mais nova que 0.2.7);
// "-beta.1" etc. são versões de teste antigas (vêm ANTES da versão)
export function ler(tag) {
  const m = String(tag || "").trim().replace(/^v/i, "").match(/^(\d+)\.(\d+)\.(\d+)(?:-([0-9A-Za-z.-]+))?/);
  if (!m) return { n: [0, 0, 0], corr: 0, pre: [] };
  const corr = m[4] && /^\d+$/.test(m[4]) ? +m[4] : 0;
  return { n: [+m[1], +m[2], +m[3]], corr, pre: m[4] && !corr ? m[4].split(".") : [] };
}
export function compara(a, b) {                              // > 0 quando a é mais nova que b
  const x = ler(a), y = ler(b);
  for (let i = 0; i < 3; i++) if (x.n[i] !== y.n[i]) return x.n[i] - y.n[i];
  if (x.corr !== y.corr) return x.corr - y.corr;
  if (!x.pre.length || !y.pre.length) return y.pre.length - x.pre.length;      // sem "-beta" vem depois do beta
  for (let i = 0; i < Math.max(x.pre.length, y.pre.length); i++) {
    const p = x.pre[i], q = y.pre[i];
    if (p === undefined) return -1; if (q === undefined) return 1;
    const pn = /^\d+$/.test(p), qn = /^\d+$/.test(q);
    if (pn && qn && +p !== +q) return +p - +q;
    if (pn !== qn) return pn ? -1 : 1;
    if (p !== q) return p < q ? -1 : 1;
  }
  return 0;
}
export const semV = tag => String(tag || "").replace(/^v/i, "");
export const tamanho = bytes => bytes > 0 ? (bytes / 1048576).toFixed(1).replace(".", ",") + " MB" : "";

// a versão mínima, gravada nas notas pelo publicar.py --minima: <!-- minima: 0.6.0 2027-03-01 -->
export function minimaNasNotas(versoes) {
  let m = null;
  versoes.forEach(v => {
    const r = String(v.notas || "").match(/<!--\s*minima:\s*v?(\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?)(?:\s+(\d{4}-\d{2}-\d{2}))?\s*-->/);
    if (r && (!m || compara(r[1], m.versao) > 0)) m = { versao: r[1], data: r[2] || "" };
  });
  return m;
}
// as notas em partes: [{ titulo, itens: [...] }]. O negrito fica marcado com ** para a tela
export function partesDasNotas(texto) {
  const partes = [];
  String(texto || "").replace(/<!--[\s\S]*?-->/g, "").split(/\r?\n/).forEach(linha => {
    const l = linha.trim(), titulo = l.match(/^#+\s*(.*)$/);
    if (!l) return;
    if (titulo) partes.push({ titulo: titulo[1], itens: [] });
    else { if (!partes.length) partes.push({ titulo: "", itens: [] }); partes[partes.length - 1].itens.push(l.replace(/^[-*]\s+/, "")); }
  });
  return partes.filter(p => p.itens.length);
}
