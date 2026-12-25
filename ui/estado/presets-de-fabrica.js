// Os presets que acompanham o PowerLoop, na ordem em que entram na lista: os quatro primeiros ficam no Palco.
// pedais: os ligados. valores: só o que é diferente do valor de fábrica do controle.
// A lista é JSON: o teste de som lê este mesmo texto, toca cada preset e confere o volume entre eles (Source/testes/TestePresets.h).
export const PRESETS_DE_FABRICA = [
  { "id": "fabrica-limpo", "nome": "Limpo", "instrumento": 0, "pedais": ["gate", "comp", "rev"],
    "valores": { "comp.sust": 35, "comp.ataque": 45, "rev.mix": 22, "amp.ganho": 50, "amp.agudo": 62, "comp.nivel": 30 } },
  { "id": "fabrica-blues", "nome": "Blues", "instrumento": 0, "pedais": ["gate", "sat", "mola"],
    "valores": { "sat.ganho": 50, "sat.tom": 55, "mola.mix": 22, "amp.medio": 56, "sat.nivel": 30 } },
  { "id": "fabrica-rock", "nome": "Rock", "instrumento": 0, "pedais": ["gate", "dist", "rev"],
    "valores": { "dist.drive": 62, "dist.tom": 66, "rev.tamanho": 35, "rev.mix": 14, "amp.medio": 55, "amp.presenca": 50, "dist.nivel": 38 } },
  { "id": "fabrica-solo", "nome": "Solo", "instrumento": 0, "pedais": ["gate", "solo", "delay", "rev"],
    "valores": { "solo.modo": 1, "solo.drive": 62, "solo.tom": 60, "delay.tempo": 50, "delay.rep": 35, "delay.mix": 22, "rev.mix": 20, "solo.nivel": 30 } },
  { "id": "fabrica-chorus", "nome": "Limpo com Chorus", "instrumento": 0, "pedais": ["gate", "comp", "chorus", "rev"],
    "valores": { "comp.sust": 45, "chorus.vel": 28, "chorus.prof": 55, "rev.tamanho": 60, "rev.mix": 28, "amp.ganho": 50, "amp.agudo": 62, "comp.nivel": 24 } },
  { "id": "fabrica-funk", "nome": "Funk", "instrumento": 0, "pedais": ["gate", "wah", "comp", "rev"],
    "valores": { "wah.posicao": 42, "wah.sens": 55, "wah.intens": 35, "comp.sust": 50, "comp.ataque": 45, "rev.tamanho": 25, "rev.mix": 10, "amp.ganho": 45, "amp.grave": 45, "amp.agudo": 70, "amp.presenca": 60, "comp.nivel": 14 } },
  { "id": "fabrica-ambiente", "nome": "Ambiente", "instrumento": 0, "pedais": ["gate", "comp", "eco", "rev"],
    "valores": { "gate.limite": 35, "gate.soltura": 60, "comp.sust": 55, "comp.ataque": 60, "eco.modo": 1, "eco.tempo": 34, "eco.rep": 48, "eco.mix": 36, "rev.tamanho": 86, "rev.tom": 50, "rev.mix": 55, "amp.ganho": 45, "comp.nivel": 12 } },
  { "id": "fabrica-baixo", "nome": "Baixo", "instrumento": 1, "pedais": ["gate", "comp"],
    "valores": { "comp.sust": 55, "comp.ataque": 15, "comp.nivel": 55, "amp.ganho": 85, "amp.grave": 52, "amp.medio": 56, "amp.agudo": 54, "amp.volume": 42 } }
];
