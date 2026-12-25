// Os pedais deste computador: de qual pacote é cada um e o que está desativado. Desativado, o pedal continua instalado, mas sai da cadeia,
// da lista Adicionar pedal e dos atalhos, e o preset que usa esse pedal toca sem ele. Quem ativa e desativa é o plugins.js.
import { PEDAIS } from "./parametros.js";
import { ler } from "./estado.js";

export const DO_PROGRAMA = ["sat", "solo", "flanger", "eco", "mola"];      // já estão no programa, mas só aparecem com o pacote Clássicos
export const BASE = "base", CLASSICOS = "classicos";
export const pacoteDe = id => DO_PROGRAMA.includes(id) ? CLASSICOS : (PEDAIS.find(p => p.id === id) || {}).plugin || BASE;
export const marcaDoPacote = pacote => "pacote:" + pacote;
export const pacoteAtivo = pacote => !ler("pedais.inativos").includes(marcaDoPacote(pacote));
export const pedalAtivo = id => !ler("pedais.inativos").includes(id) && pacoteAtivo(pacoteDe(id));
