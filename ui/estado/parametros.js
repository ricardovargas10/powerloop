// Tudo o que tem valor no PowerLoop: nome, valor de fábrica, limites, como o motor recebe e onde é salvo.
// Pedal novo: uma entrada em PEDAIS, as cores dele na aparência e o som no motor.
// Pedal de receita (pedais-de-receita.js ou plugin): entra por registrarPedal, sem mudar nada aqui.
// Os valores vão de 0 a 100; min, max e sufixo dizem só como o número aparece.

import { PEDAIS_DE_RECEITA } from "./pedais-de-receita.js";

export const PEDAIS = [
  { id: "gate", nome: "Noise Gate", sub: "Redução de ruído", ligado: 1,
    controles: [["limite", "Limite", 45, { min: -80, max: 0, sufixo: " dB" }], ["soltura", "Soltura", 30, { min: 20, max: 300, sufixo: " ms" }]] },
  { id: "oitavas", nome: "Oitavas", sub: "Oitava abaixo e acima",
    controles: [["abaixo", "Abaixo", 60], ["acima", "Acima", 35], ["direto", "Direto", 70]] },
  { id: "wah", nome: "Wah Wah", sub: "Filtro dinâmico",
    modo: { opcoes: ["Automático", "Fixo"], dica: "Automático: resposta à palhetada. Fixo: posição constante." },
    controles: [["posicao", "Posição", 35], ["sens", "Abertura", 60], ["intens", "Intensidade", 50]] },
  { id: "comp", nome: "Compressor", sub: "Controle de dinâmica",
    controles: [["sust", "Sustentação", 55], ["ataque", "Ataque", 30], ["nivel", "Nível", 25]] },
  { id: "fuzz", nome: "Fuzz", sub: "Saturação extrema",
    controles: [["sust", "Sustentação", 60], ["tom", "Tom", 45], ["volume", "Volume", 40]] },
  { id: "solo", nome: "Distorção Solo", sub: "Realce de médios",
    modo: { opcoes: ["Normal", "Solo"], dica: "Solo: médios em destaque." },
    controles: [["drive", "Drive", 55], ["tom", "Tom", 55], ["nivel", "Nível", 42]] },
  { id: "dist", nome: "Distorção", sub: "Alto ganho",
    controles: [["drive", "Drive", 65], ["tom", "Tom", 50], ["nivel", "Nível", 55]] },
  { id: "sat", nome: "Saturação", sub: "Overdrive valvulado",
    controles: [["ganho", "Ganho", 45], ["tom", "Tom", 55], ["nivel", "Nível", 50]] },
  { id: "phaser", nome: "Phaser", sub: "Modulação de fase",
    modo: { opcoes: ["Suave", "Intenso"], dica: "Suave: 4 estágios. Intenso: 8 estágios." },
    controles: [["vel", "Velocidade", 30], ["prof", "Profundidade", 60], ["res", "Ressonância", 40]] },
  { id: "flanger", nome: "Flanger", sub: "Modulação com realimentação",
    controles: [["vel", "Velocidade", 25], ["prof", "Profundidade", 60], ["intens", "Intensidade", 50]] },
  { id: "chorus", nome: "Chorus", sub: "Modulação estéreo",
    modo: { opcoes: ["Chorus", "Vibrato"], dica: "Vibrato: somente o sinal modulado." },
    controles: [["vel", "Velocidade", 30], ["prof", "Profundidade", 50], ["nivel", "Nível", 50]] },
  { id: "tremolo", nome: "Tremolo", sub: "Modulação de volume",
    modo: { opcoes: ["Suave", "Cortado"], dica: "Suave: variação gradual. Cortado: interrupções rítmicas." },
    controles: [["vel", "Velocidade", 55], ["prof", "Profundidade", 60], ["nivel", "Nível", 50]] },
  { id: "eco", nome: "Eco", sub: "Tempo livre",
    modo: { opcoes: ["Analógico", "Modulado", "Reverso"], dica: "Analógico: repetições mais escuras. Modulado: chorus nas repetições. Reverso: repetições invertidas." },
    controles: [["tempo", "Tempo", 28, { min: 60, max: 1250, sufixo: " ms" }], ["rep", "Repetições", 35], ["mix", "Mix", 30]] },
  { id: "delay", nome: "Delay", sub: "Sincronizado", ligado: 1, segueBateria: true,
    controles: [["tempo", "Tempo", 62, { passos: ["1/16", "1/8", "1/8 pont.", "1/4", "1/2"] }], ["rep", "Repetições", 40], ["mix", "Mix", 25]] },
  { id: "mola", nome: "Reverb de Mola", sub: "Ambiência de mola",
    controles: [["decai", "Decaimento", 40], ["tom", "Tom", 60], ["mix", "Mix", 30]] },
  { id: "rev", nome: "Reverb", sub: "Ambiência de sala", ligado: 1,
    controles: [["tamanho", "Tamanho", 55], ["tom", "Tom", 45], ["mix", "Mix", 30]] }
];

export const PRIMEIRO_DEPOIS_DO_AMP = "phaser";                         // os anteriores da lista passam pelo amplificador
export const GRUPOS_DE_PEDAIS = [["Dinâmica", "gate", "comp"], ["Pitch", "oitavas"], ["Filtro", "wah"], ["Drive", "sat", "solo", "dist", "fuzz"], ["Modulação", "chorus", "phaser", "flanger", "tremolo"], ["Tempo", "delay", "eco"], ["Ambiência", "rev", "mola"]];

export const AMPLIFICADOR = [["ganho", "Ganho", 62], ["grave", "Grave", 55], ["medio", "Médio", 48], ["agudo", "Agudo", 60], ["presenca", "Presença", 40], ["volume", "Volume", 70]];

export const VOZ = {
  controles: [["limpeza", "Redução de ruído", 50], ["compressor", "Compressão", 45], ["grave", "Grave", 50], ["médio", "Médio", 50], ["agudo", "Agudo", 55], ["reverb", "Reverb", 30], ["eco", "Eco", 10], ["volume", "Volume", 75]],
  dobra: ["dobra", "Quantidade", 35],
  reverb: ["Desativado", "Ativado"],
  harmonia: ["Desativada", "3ª", "5ª", "Oitava"],
  zoeira: ["Nenhum", "Rádio", "Megafone", "Robô", "Grave", "Agudo"]
};

export const INSTRUMENTOS = ["Guitarra", "Baixo", "Violão", "Voz"];      // a Voz existe só como instrumento de faixa
export const INSTRUMENTO_VOZ = 3;

// bateria: 16 passos de bumbo, caixa e chimbal
export const PECAS_DA_BATERIA = ["Bumbo", "Caixa", "Chimbal"];
export const MODOS_DA_BATERIA = ["Desativada", "Metrônomo", "Bateria"];
export const ESTILOS = [
  { nome: "Rock",   padrao: ["1000000010100000", "0000100000001000", "1010101010101010"] },
  { nome: "Pop",    padrao: ["1000001010000000", "0000100000001000", "1010101010101010"] },
  { nome: "Funk",   padrao: ["1001001000100100", "0000100101001000", "1111111111111111"] },
  { nome: "Balada", padrao: ["1000000010000000", "0000000000001000", "1010101010101010"] },
  { nome: "Reggae", padrao: ["0000000010000000", "0000000010000000", "1010101010101010"] },
  { nome: "Bossa",  padrao: ["1001100110011001", "1001001001001000", "1010101010101010"] }
];

// ---------- a lista completa, pelo nome ----------
export const PARAMETROS = {};
const entre = (v, a, b) => Math.max(a, Math.min(b, v));

function numero(id, fabrica, op = {}) {
  const { min = 0, max = 100, sufixo = "", passos } = op;
  PARAMETROS[id] = { id, fabrica, continuo: true,
    ajusta: v => entre(+v, 0, 100),
    texto: v => passos ? passos[Math.round(v / 100 * (passos.length - 1))] : Math.round(min + (max - min) * v / 100) + sufixo,
    doTexto: passos ? null : t => (parseFloat(String(t).replace("−", "-").replace(",", ".")) - min) / (max - min) * 100,      // o que a pessoa digita, na unidade do controle
    ...op };
}
const opcao = (id, fabrica, quantas, op = {}) => { PARAMETROS[id] = { id, fabrica, ajusta: v => entre(Math.round(+v), 0, quantas - 1), ...op }; };
const liga = (id, fabrica, op = {}) => { PARAMETROS[id] = { id, fabrica, ajusta: v => (v ? 1 : 0), ...op }; };

function criarPedal(p) {
  liga(p.id + ".on", p.ligado || 0, { salvo: "pedais", pedal: true });
  if (p.modo) opcao(p.id + ".modo", 0, p.modo.opcoes.length, { salvo: "grupos" });
  p.controles.forEach(([c, , v, op]) => numero(`${p.id}.${c}`, v, { ...op, salvo: "knobs" }));
}
PEDAIS.forEach(criarPedal);
// Entra na lista, na cadeia (depois do pedal que ela indica) e no grupo de Adicionar pedal. Devolve os nomes dos valores criados
export function registrarPedal(p) {
  const drive = p.receita.tipo === "drive", antes = PEDAIS.findIndex(x => x.id === p.depois), fim = PEDAIS.findIndex(x => x.id === (drive ? PRIMEIRO_DEPOIS_DO_AMP : "eco"));
  const lugar = antes >= 0 && (drive ? antes < fim : antes >= PEDAIS.findIndex(x => x.id === PRIMEIRO_DEPOIS_DO_AMP) && antes < fim) ? antes + 1 : fim, grupo = GRUPOS_DE_PEDAIS.find(g => g[0] === p.grupo);
  PEDAIS.splice(lugar, 0, p);
  if (grupo) grupo.push(p.id); else GRUPOS_DE_PEDAIS.push([p.grupo, p.id]);
  criarPedal(p);
  return Object.keys(PARAMETROS).filter(id => id.startsWith(p.id + "."));
}
PEDAIS_DE_RECEITA.forEach(registrarPedal);
// o plugin saiu: o pedal e os valores dele deixam de existir
export function esquecerPedal(id) {
  const i = PEDAIS.findIndex(p => p.id === id);
  if (i < 0) return;
  PEDAIS.splice(i, 1);
  GRUPOS_DE_PEDAIS.forEach(g => { const j = g.indexOf(id, 1); if (j > 0) g.splice(j, 1); });
  Object.keys(PARAMETROS).filter(x => x.startsWith(id + ".")).forEach(x => { delete PARAMETROS[x]; });
}
// os pedais que estão na pedaleira (o motor não precisa saber: fora dela, o pedal fica desligado)
PARAMETROS.cadeia = { id: "cadeia", fabrica: ["gate", "comp", "dist", "chorus", "delay", "rev"], ajusta: v => Array.isArray(v) ? PEDAIS.map(p => p.id).filter(id => v.includes(id)) : NaN, comando: null };
liga("amp.on", 1, { salvo: "pedais" });
opcao("amp.canal", 0, 1);                                               // o amplificador é sempre limpo
AMPLIFICADOR.forEach(([c, , v]) => numero("amp." + c, v, { salvo: "knobs" }));

liga("voz.on", 1, { salvo: "pedais" });
[...VOZ.controles, VOZ.dobra].forEach(([c, , v]) => numero("voz." + c, v, { salvo: "knobs" }));
liga("voz.reverbLigado", 1, { salvo: "pedais", comando: null });
PARAMETROS["voz.reverb"].comando = null;                                 // quem manda é o voz-reverb.js: desligado, vai 0
opcao("voz.harmonia", 0, VOZ.harmonia.length, { salvo: "grupos" });
opcao("voz.zoeira", 0, VOZ.zoeira.length, { salvo: "grupos" });
liga("voz.mudo", 0);
liga("voz.fone", 0);                                                    // sempre desligado ao abrir: evita microfonia em caixa de som

// comando = como o motor recebe, quando não é um parâmetro de som comum
const direto = acao => v => [acao, v];
numero("bateria.volume", 60, { salvo: "knobs", comando: direto("bateria.volume") });
opcao("bateria.modo", 2, 3, { comando: direto("bateria.modo") });
opcao("bateria.estilo", 0, ESTILOS.length, { comando: null });
PARAMETROS["bateria.bpm"] = { id: "bateria.bpm", fabrica: 92, ajusta: v => entre(Math.round(+v * 100) / 100, 40, 240), comando: direto("bateria.bpm") };      // com casas: o andamento do loop raramente é inteiro
PARAMETROS["bateria.padrao"] = { id: "bateria.padrao", fabrica: ESTILOS[0].padrao,
  ajusta: v => Array.isArray(v) && v.length === 3 && v.every(l => /^[01]{16}$/.test(l)) ? [...v] : NaN,
  comando: v => ["bateria.padrao", v.map(l => [...l].reduce((m, b, i) => m | (b === "1" ? 1 << i : 0), 0))] };
opcao("instrumento", 0, 3, { comando: direto("instrumento") });

// Ajustes do programa: não fazem parte de um preset. ajuste = o nome dele no arquivo app.json
const enviar = qual => v => ["transmissao", { qual, v }];
const escolha = (id, fabrica, serve, op) => { PARAMETROS[id] = { id, fabrica, ajusta: v => serve(v) ? v : NaN, comando: null, ...op }; };
export const PAGINAS_INICIAIS = ["palco", "timbre", "loops", "ritmo", "voz", "presets", "biblioteca"], TAMANHOS_DA_INTERFACE = [80, 90, 100, 110, 125, 150];
numero("geral.ganho", 50, { min: -20, max: 20, sufixo: " dB", ajuste: "ganho", comando: v => ["entrada.ganho", Math.round((v * .4 - 20) * 10) / 10] });      // do instrumento, antes dos pedais
numero("geral.ganhoVoz", 50, { min: -20, max: 20, sufixo: " dB", ajuste: "ganhoVoz", comando: v => ["voz.ganho", Math.round((v * .4 - 20) * 10) / 10] });
numero("geral.volume", 60, { ajuste: "volume", comando: direto("volume") });
liga("geral.volumeAoIniciar", 1, { ajuste: "volumeAoIniciar", comando: null });
numero("metronomo.volume", 80, { ajuste: "metronomo", comando: direto("metronomo.volume") });
["instrumento", "voz", "loops"].forEach(qual => liga("transmissao." + qual, 1, { ajuste: "transmissao." + qual, comando: enviar(qual) }));
numero("transmissao.nivel", 80, { ajuste: "transmissao.nivel", comando: enviar("nivel") });
escolha("transmissao.aparelho", "", v => typeof v === "string", { ajuste: "transmissao.aparelho" });      // o último usado, para religar
escolha("geral.preset", "", v => typeof v === "string", { ajuste: "preset" });      // o preset em uso, pela identificação
escolha("pedais.inativos", [], v => Array.isArray(v) && v.every(x => typeof x === "string"), { ajuste: "pedaisInativos" });      // pedais e pacotes desativados (colecao.js)
escolha("interface.inicio", "palco", v => PAGINAS_INICIAIS.includes(v), { ajuste: "inicio" });
escolha("interface.tamanho", 100, v => TAMANHOS_DA_INTERFACE.includes(v), { ajuste: "tamanho" });
liga("geral.configurado", 0, { ajuste: "configurado", comando: null });      // a configuração inicial já foi concluída ou dispensada
liga("interface.menu", 0, { ajuste: "menu", comando: null });            // o menu lateral aberto, como a pessoa deixou
liga("interface.semAnimacao", 0, { ajuste: "semAnimacao", comando: null });
export const DURACOES = [0, 1, 2, 4, 8];                                 // da primeira gravação, em compassos; 0 = livre
escolha("loop.duracao", 0, v => DURACOES.includes(v), { comando: v => ["loop.duracao", v] });
liga("loop.contagem", 0, { comando: v => ["loop.contagem", !!v] });
liga("loop.metronomo", 0, { comando: v => ["loop.metronomo", !!v] });
