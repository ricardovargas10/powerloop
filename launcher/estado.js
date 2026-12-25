// O que o launcher sabe e o que ele faz: canais, versões, instalação e a conversa com o programa (C++). Nada de tela aqui.
import { compara, ler, semV, minimaNasNotas } from "./versoes.js";

const JB = window.__JUCE__ && window.__JUCE__.backend;
export const cmd = (acao, valor) => { if (JB) JB.emitEvent("comando", { acao, valor }); };
const ouvintes = new Set();
export const quandoMudar = f => ouvintes.add(f);
const mudou = () => ouvintes.forEach(f => f());

// Release e Pre-release são dois perfis: cada um tem a sua versão instalada e as duas ficam no computador.
// Trocar de canal só troca qual delas abre: nada é desinstalado.
export const E = {
  instaladas: [], atuais: {}, geracao: 0, launcher: "", dev: false,          // o que veio do programa
  versoes: [], buscou: false, erroBusca: null,                               // a lista do GitHub
  canal: "estavel", adiado: false, falha: null, concluido: null, abrindo: false,
  baixando: "", atualizandoLauncher: false, progresso: null                  // progresso: { feito, total }
};
let launcherTentado = false, jaInstalouSozinho = false;

export const atual = () => E.atuais[E.canal] || "";
const instalada = tag => E.instaladas.includes(tag);
const ordenadas = () => E.versoes.filter(v => v.url).sort((a, b) => compara(b.tag, a.tag));
// Release: só as que fecham um número. Pre-release: todas
export const doCanal = () => ordenadas().filter(v => E.canal === "teste" || !v.teste);
export const maisNova = (canal = E.canal) => ordenadas().find(v => canal === "teste" || !v.teste) || null;
export const info = tag => E.versoes.find(v => v.tag === tag);
// nome que aparece: a Release se chama pelo número do meio (0.8); as partes, e uma Release que já tem outra mais nova
// no mesmo número, pelo número completo (0.8.3)
const grande = tag => { const n = ler(tag).n; return n[0] * 1000 + n[1]; };
const substituida = tag => E.versoes.some(v => v.url && !v.teste && grande(v.tag) === grande(tag) && compara(v.tag, tag) > 0);
export const nome = tag => { const v = info(tag), p = ler(tag); return v && !v.teste && !substituida(tag) ? p.n[0] + "." + p.n[1] + (p.corr ? "-" + p.corr : "") : semV(tag); };

// Atualizar é escolha da pessoa. A exceção é a versão mínima, definida só quando uma mudança técnica exige:
// antes da data, a pessoa recebe o aviso com o prazo; depois, precisa atualizar para continuar. Sem data, vale na hora.
export const minima = () => minimaNasNotas(E.versoes);
const abaixoDaMinima = () => { const m = minima(); return !!(m && atual() && compara(atual(), m.versao) < 0); };
const prazoPassou = () => { const m = minima(); return !m.data || new Date() >= new Date(m.data + "T00:00:00"); };
// a que atende a mínima: a mais nova do canal da pessoa ou, se ela não atender, a mais nova de todas
const destinoMinimo = () => [maisNova(), ordenadas()[0]].find(v => v && compara(v.tag, minima().versao) >= 0) || null;
const obrigatorio = () => abaixoDaMinima() && prazoPassou() && !!destinoMinimo();
// cada canal compara só a versão dele com a mais nova dele: o que está instalado no outro não conta
const temNova = () => { const n = maisNova(); return !!(n && atual() && compara(n.tag, atual()) > 0); };

export const ocupado = () => !!E.baixando || E.atualizandoLauncher;
// o botão grande: abre a versão do canal, instala a primeira ou, com a mínima vencida, atualiza
export function botao() {
  if (obrigatorio()) return "atualizar";
  return atual() ? "abrir" : "instalar";
}
export const podeUsarBotao = () => !ocupado() && !E.abrindo && (!!atual() || !!maisNova());
// o aviso de agora: { tipo, nova (versão que o botão do aviso instala), adiar }
export function aviso() {
  if (ocupado() || !E.buscou) return null;
  if (E.falha) return { tipo: E.falha.codigo === "abrir-falhou" ? "falhaAbrir" : "falhaInstalar" };
  if (E.concluido) return { tipo: E.concluido.tipo };
  if (obrigatorio()) return { tipo: "obrigatorio", nova: destinoMinimo() };
  if (abaixoDaMinima() && !E.adiado && destinoMinimo()) return { tipo: "prazo", nova: destinoMinimo(), adiar: true };
  if (temNova() && !E.adiado) return { tipo: "disponivel", nova: maisNova(), adiar: true };
  if (!atual() && E.instaladas.length && maisNova()) return { tipo: "canalVazio", nova: maisNova() };
  if (E.erroBusca) return { tipo: atual() ? "semVerificar" : "semInstalacao" };
  return null;
}

// ---------- comandos ----------
function definirPerfil(perfil, tag) { E.atuais[perfil] = tag; cmd("perfil", { perfil, tag }); }
// só baixa e instala: o PowerLoop nunca abre sozinho, quem abre é o clique em Abrir
export function instalar(v) {
  if (ocupado() || !v) return;
  E.falha = E.concluido = null;
  if (instalada(v.tag)) {                                    // já está no computador pelo outro canal: este passa a usar, sem baixar de novo
    definirPerfil(E.canal, v.tag);
    E.adiado = false; E.concluido = { tipo: "instalado", tag: v.tag };
    return mudou();
  }
  if (!v.url) return;
  E.baixando = v.tag; E.progresso = null; E.ultimoPedido = v;
  cmd("instalar", { tag: v.tag, url: v.url, perfil: E.canal });
  mudou();
}
export function usarBotao() {
  if (!podeUsarBotao()) return;
  const qual = botao();
  if (qual === "atualizar") return instalar(destinoMinimo());
  if (qual === "instalar") return instalar(maisNova());
  E.abrindo = true; E.falha = null; mudou(); cmd("abrir", atual());
}
export const repetir = () => { const v = E.ultimoPedido; E.falha = null; instalar(v && info(v.tag) || maisNova()); };
export function adiar() { E.adiado = true; mudou(); }
export function cancelar() { cmd("cancelar"); E.atualizandoLauncher = false; E.baixando = ""; E.progresso = null; mudou(); }
export function escolherCanal(canal) { E.canal = canal; E.concluido = E.falha = null; E.adiado = false; launcherTentado = false; cmd("escolha", canal); mudou(); automatico(); }
export function verificar() { E.buscou = false; E.erroBusca = E.falha = E.concluido = null; launcherTentado = false; mudou(); cmd("verificar"); }

// depois de buscar a lista: primeiro o launcher se atualiza, depois a primeira instalação do computador
function automatico() {
  if (!E.buscou || E.erroBusca || ocupado()) return;
  if (!launcherTentado) {
    launcherTentado = true;
    // o launcher tem Release própria: a atualização dele não depende do canal nem da versão do app
    const l = E.versoes.filter(v => v.soLauncher && !v.teste && v.launcherUrl && v.geracao > (E.geracao || 0)).sort((x, y) => y.geracao - x.geracao)[0];
    if (l && !E.dev) {
      E.atualizandoLauncher = true;
      cmd("anotar", "launcher novo encontrado: " + l.tag);
      cmd("atualizarLauncher", { url: l.launcherUrl, geracao: l.geracao, tag: l.tag });
      return mudou();
    }
  }
  // o launcher antigo guardava uma pre-release como versão única: ela passa para o perfil Pre-release
  const v = E.atuais.estavel && info(E.atuais.estavel);
  if (v && v.teste) { if (!E.atuais.teste) definirPerfil("teste", v.tag); definirPerfil("estavel", ""); }
  // cada canal só muda com o clique da pessoa nele. A única instalação automática é a primeira do computador (nenhuma versão instalada)
  if (!atual() && !E.instaladas.length && !jaInstalouSozinho && maisNova()) {
    jaInstalouSozinho = true;
    cmd("anotar", "primeira instalação neste PC: " + maisNova().tag);
    instalar(maisNova());
  }
  mudou();
}

// ---------- o que o programa informa ----------
export function comecar() {
  if (!JB) return mudou();
  const ouvir = (evento, f) => JB.addEventListener(evento, d => { f(d); mudou(); });
  ouvir("estado", d => {
    const primeiro = !E.geracao;
    Object.assign(E, { instaladas: d.instaladas || [], atuais: d.atuais || {}, geracao: d.geracao, launcher: d.launcher, dev: d.dev, canal: d.escolha === "teste" ? "teste" : "estavel" });
    if (primeiro && d.atualizado) E.concluido = { tipo: "launcherAtualizado" };
  });
  ouvir("versoes", d => { E.versoes = d.lista || []; E.erroBusca = d.erro ? { codigo: d.erro, status: d.status } : null; E.buscou = true; automatico(); });
  ouvir("progresso", d => { if (d) E.progresso = { feito: d.feito, total: d.total }; });
  ouvir("instalado", tag => { E.baixando = ""; E.progresso = null; E.adiado = false; E.concluido = { tipo: "instalado", tag }; });
  ouvir("launcherErro", () => { E.atualizandoLauncher = false; automatico(); });
  ouvir("erro", e => { E.baixando = ""; E.progresso = null; E.abrindo = false; E.concluido = null; E.falha = e; });
  mudou();
  cmd("pronto");
}
