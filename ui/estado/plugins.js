// Plugins de pedais: o catálogo, o que está instalado e como um pedal novo entra no app sem reabrir.
// O arquivo de cada um é só texto (JSON) com a descrição do som: nenhum código é baixado. Nada é baixado sem o clique da pessoa.
import { cmd, ouvir } from "./ponte.js";
import { PEDAIS, PARAMETROS, GRUPOS_DE_PEDAIS, registrarPedal, esquecerPedal } from "./parametros.js";
import { ler, mudar, nascer } from "./estado.js";
import { mandarReceitas, vigiar, tirar, temPedal } from "./cadeia.js";
import { DO_PROGRAMA, CLASSICOS as ID_CLASSICOS, pacoteDe, marcaDoPacote, pacoteAtivo, pedalAtivo } from "./colecao.js";
import { acaoDePedal } from "./atalhos.js";
import { predefinicoes, incluirPresets, retirarPresets, reaplicarPreset } from "./predefinicoes.js";
import { guardar, abrirTexto } from "./guardar.js";
import { avisar } from "./janelas.js";
import { sinal } from "./sinal.js";
import { T } from "../aparencia/textos.js";

const P = T.plugins;
export const plugins = { catalogo: null, situacao: "", baixando: "", instalados: [] };      // situacao: "", "carregando" ou "erro"
export const nosPlugins = sinal();

// ---------- pedais que já estão no programa, mas só aparecem com o plugin ----------
const CLASSICOS = { id: ID_CLASSICOS, nome: P.classicos, versao: 1, nativos: DO_PROGRAMA, pedais: [], presets: [] };
export const pedalInstalado = id => !DO_PROGRAMA.includes(id) || plugins.instalados.some(p => (p.nativos || []).includes(id));
export const naLista = id => pedalInstalado(id) && pedalAtivo(id);       // pode entrar na cadeia

// ---------- conferir o arquivo ----------
const TIPOS = { drive: ["ganho", "tom", "nivel", "medios"], chorus: ["vel", "prof", "nivel"], phaser: ["vel", "prof", "res"], flanger: ["vel", "prof", "intens"], tremolo: ["vel", "prof", "nivel"], eco: ["tempo", "rep", "mix"] };
const ID = /^[a-z][a-z0-9-]{1,30}$/, COR = /^#[0-9a-f]{6}$/i, texto = (t, n) => String(t ?? "").replace(/[<>&"'`]/g, "").trim().slice(0, n), lista = x => Array.isArray(x) ? x : [];
const numeros = o => Object.fromEntries(Object.entries(o || {}).filter(([, v]) => Number.isFinite(v)));
function pedalLimpo(p) {
  const tipo = p && p.receita && p.receita.tipo, nomes = TIPOS[tipo];
  if (!nomes || !ID.test(p.id) || PEDAIS.some(x => x.id === p.id)) return null;
  const controles = lista(p.controles).filter(c => nomes.includes(c[0])).slice(0, 4).map(([id, nome, v]) => [id, texto(nome, 16), Math.max(0, Math.min(100, +v || 0))]);
  const faixas = Object.fromEntries(Object.entries(p.receita.faixas || {}).filter(([k, v]) => nomes.includes(k) && Array.isArray(v) && v.length === 2 && v.every(Number.isFinite)));
  return controles.length ? { id: p.id, nome: texto(p.nome, 24), sub: texto(p.sub, 32), grupo: texto(p.grupo, 20) || GRUPOS_DE_PEDAIS[3][0], depois: String(p.depois || ""), controles, cores: lista(p.cores).length === 3 && p.cores.every(c => COR.test(c)) ? [...p.cores] : null, receita: { ...numeros(p.receita), tipo, faixas } } : null;
}
function limpo(d) {
  if (!d || d.powerloop !== "plugin" || !ID.test(d.id)) return null;
  const pedais = lista(d.pedais).slice(0, 16).map(pedalLimpo).filter(Boolean), nativos = lista(d.nativos).filter(id => DO_PROGRAMA.includes(id));
  const presets = lista(d.presets).slice(0, 32).filter(p => p && ID.test(p.id)).map(p => ({ id: p.id, nome: texto(p.nome, 60), instrumento: p.instrumento === 1 ? 1 : 0, pedais: lista(p.pedais).map(String), valores: numeros(p.valores) }));
  return pedais.length || nativos.length ? { powerloop: "plugin", id: d.id, nome: texto(d.nome, 40), versao: +d.versao || 1, pedais, nativos, presets } : null;
}

// ---------- entrar e sair ----------
function ativar(p) {
  const ids = p.pedais.flatMap(x => { const novos = registrarPedal({ ...x, plugin: p.id }); vigiar(x.id); acaoDePedal(x.id, x.nome); return novos; });
  mandarReceitas(); nascer(ids);
  plugins.instalados.push(p);
}
function desativar(p) {
  p.pedais.forEach(x => { tirar(x.id); esquecerPedal(x.id); acaoDePedal(x.id); });
  plugins.instalados = plugins.instalados.filter(x => x !== p);
  mandarReceitas();
}
const salvar = () => { guardar("plugins", plugins.instalados); nosPlugins.avisa(); };

export const instalado = id => plugins.instalados.find(p => p.id === id);
export function instalar(id) {
  if (plugins.baixando) return;
  plugins.baixando = id; nosPlugins.avisa();
  cmd("plugins.ler", id);
}
function chegou(id, d) {
  const velho = instalado(id);
  if (velho) desativar(velho);
  const p = limpo(d);
  plugins.baixando = "";
  if (!p || p.id !== id) { if (velho) ativar(velho); nosPlugins.avisa(); return avisar(P.falhou); }
  ativar(p); if (pacoteAtivo(id)) incluirPresets(p.presets); salvar();
  avisar(velho ? P.atualizado(p.nome) : P.instalado(p.nome));
}
export function desinstalar(id) {
  const p = instalado(id);
  if (!p) return;
  const presets = retirarPresets(p.presets), inativos = ler("pedais.inativos"), eram = PEDAIS.filter(x => pacoteDe(x.id) === id).map(x => x.id);
  desativar(p); mudar("pedais.inativos", inativos.filter(x => x !== marcaDoPacote(id) && !eram.includes(x))); salvar();
  avisar(P.removido(p.nome), () => { mudar("pedais.inativos", inativos); ativar(p); incluirPresets(presets); salvar(); });
}

// ---------- ativar e desativar, sem desinstalar ----------
function trocarInativos(marca, v, saem) {
  const igual = predefinicoes.emUso >= 0 && !predefinicoes.alterado, outras = ler("pedais.inativos").filter(x => x !== marca);
  mudar("pedais.inativos", v ? outras : [...outras, marca]);
  if (!v) saem.filter(temPedal).forEach(tirar);
  if (igual) reaplicarPreset();
}
export const ativarPedal = (id, v) => trocarInativos(id, v, [id]);
// os presets do pacote saem e voltam com ele
export function ativarPacote(id, v) {
  const p = instalado(id);
  if (!v && p) retirarPresets(p.presets);
  trocarInativos(marcaDoPacote(id), v, PEDAIS.filter(x => pacoteDe(x.id) === id).map(x => x.id));
  if (v && p) incluirPresets(p.presets);
}

export function pedirCatalogo() {
  if (plugins.situacao === "carregando") return;
  plugins.situacao = plugins.catalogo ? "" : "carregando"; nosPlugins.avisa();
  cmd("plugins.ler", "catalogo");
}
ouvir("plugin", ({ arquivo, texto: t }) => {
  const d = abrirTexto(t);
  if (arquivo !== "catalogo") return chegou(arquivo, d);
  if (d && d.powerloop === "catalogo") {
    plugins.catalogo = lista(d.plugins).filter(p => p && ID.test(p.id)).map(p => ({ id: p.id, nome: texto(p.nome, 40), texto: texto(p.texto, 120), versao: +p.versao || 1, avulso: !!p.avulso, presets: +p.presets || 0,
      pedais: [...lista(p.nativos).filter(id => DO_PROGRAMA.includes(id)).map(id => PEDAIS.find(x => x.id === id)), ...lista(p.pedais).filter(x => ID.test(x.id)).map(x => ({ id: x.id, nome: texto(x.nome, 24), cores: lista(x.cores).every(c => COR.test(c)) ? x.cores : null }))] }));
    plugins.situacao = "";
  } else if (!plugins.catalogo) plugins.situacao = "erro";
  nosPlugins.avisa();
});

// ao abrir ou restaurar um backup, antes do som: os pedais precisam existir quando os valores deles chegarem.
// Quem já usava o app continua com todos os pedais que tinha
export function lerPlugins(guardado, primeiraVez) {
  [...plugins.instalados].forEach(desativar);
  const l = abrirTexto(guardado);
  if (guardado === undefined) { if (!primeiraVez) ativar(CLASSICOS); guardar("plugins", plugins.instalados); }
  else lista(l).forEach(d => { const p = d && d.id === CLASSICOS.id ? CLASSICOS : limpo(d); if (p && !instalado(p.id)) ativar(p); });
  nosPlugins.avisa();
}
