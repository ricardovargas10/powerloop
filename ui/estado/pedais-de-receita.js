// Pedais de receita que acompanham o programa. O som é descrito aqui e o motor lê (Source/motor/pedais/Receita.h).
// Um plugin traz pedais neste mesmo formato. A lista é JSON: o teste de som lê este texto.
// grupo: o nome na lista de Adicionar pedal; depois: o pedal que vem antes dele na cadeia; controles: [nome no som, rótulo, valor de fábrica].
export const PEDAIS_DE_RECEITA = [
  { "id": "boost", "nome": "Boost", "sub": "Volume limpo", "grupo": "Drive", "depois": "comp",
    "controles": [["ganho", "Volume", 40], ["tom", "Tom", 70], ["medios", "Médios", 58]],
    "receita": { "tipo": "drive", "curva": 4, "grave": 60, "ganhoMin": 0, "ganhoMax": 15, "posF": 850, "posQ": 0.6, "tomMin": 3500, "tomMax": 11000 } },
  { "id": "blues", "nome": "Blues", "sub": "Overdrive leve", "grupo": "Drive", "depois": "boost",
    "controles": [["ganho", "Drive", 35], ["tom", "Tom", 55], ["nivel", "Nível", 50]],
    "receita": { "tipo": "drive", "curva": 0, "bias": 0.28, "grave": 75, "preF": 900, "preQ": 0.6, "preDb": 3, "ganhoMin": 4, "ganhoMax": 25, "limpo": 0.38, "posF": 500, "posQ": 0.7, "posDb": 1.5, "corpoDb": 1, "tomMin": 2400, "tomMax": 8500, "desconto": 2 } },
  { "id": "hard", "nome": "Hard Rock", "sub": "Distorção aberta", "grupo": "Drive", "depois": "blues",
    "controles": [["ganho", "Drive", 55], ["medios", "Médios", 58], ["tom", "Tom", 60], ["nivel", "Nível", 50]],
    "receita": { "tipo": "drive", "curva": 2, "estagios": 2, "grave": 130, "preF": 900, "preQ": 0.5, "preDb": 5, "ganhoMin": 12, "ganhoMax": 38, "posF": 720, "posQ": 0.6, "posDb": 2, "corpoDb": 1.5, "brilhoDb": 3, "tomMin": 3200, "tomMax": 10000, "desconto": 5, "saida": -11 } }
];
