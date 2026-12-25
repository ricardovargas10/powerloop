// Dados de exemplo usados pelos testes da tela: o que o programa manda e o que cada versão deixou salvo.
window.EXEMPLOS = {
  dispositivos: {
    tipo: "Windows Audio (Low Latency Mode)",
    tipos: ["Windows Audio", "Windows Audio (Low Latency Mode)", "Windows Audio (Exclusive Mode)", "DirectSound"],
    entradas: ["Entrada (Placa de som)", "Microfone (USB Microphone)"],
    saidas: ["Fones de ouvido (Placa de som)", "Alto-falantes (Placa de som)", "Cabo virtual (Virtual Cable)"],
    entrada: "Entrada (Placa de som)", saida: "Fones de ouvido (Placa de som)",
    guitarraEscolha: "auto", guitarraDetectada: "Entrada (Placa de som)",
    vozEscolha: "auto", vozDetectada: "Microfone (USB Microphone)", vozAberta: "Microfone (USB Microphone)",
    saidaEscolha: "windows", saidaWindows: "Fones de ouvido (Placa de som)", chamadaEscolha: "", chamadaAberta: "",
    buffers: [128, 256, 480], buffer: 480, taxa: 48000
  },
  status: { ligado: true, atrasoMs: 20, taxa: 48000, buffer: 480, tipo: "Windows Audio", entrada: "Entrada (Placa de som)", saida: "Fones de ouvido (Placa de som)", placa: true, cpu: 0.063, falhas: 0 },
  loops: {
    pasta: "C:\\Loops",
    lista: [
      { nome: "Refrão", data: 1766000000000, faixas: 2, seg: 8.0, gravadas: [{ indice: 0, nome: "Base", instrumento: 0 }, { indice: 1, nome: "Baixo", instrumento: 1 }] },
      { nome: "Ideia lenta", data: 1765000000000, faixas: 1, seg: 12.5, gravadas: [{ indice: 0, nome: "Violão", instrumento: 2 }] }
    ]
  },

  // o que fica em %APPDATA%\PowerLoop\dados (cada valor é o texto do arquivo)
  salvos: {
    novo: {},                                            // a primeira vez no computador: nenhum arquivo
    vazio: { app: JSON.stringify({ versao: 1 }) },       // já usou o programa, com tudo de fábrica
    // som guardado pela 0.3.1, com todos os valores diferentes dos de fábrica
    "0.3.1": {
      atual: JSON.stringify({
        knobs: { "bateria.volume": 41, "gate.limite": 15.6, "gate.soltura": 12, "wah.posicao": 71, "wah.sens": 22, "wah.intens": 83, "comp.sust": 50.2, "comp.ataque": 70.4, "comp.nivel": 61,
          "fuzz.sust": 19.2, "fuzz.tom": 31.2, "fuzz.volume": 44, "solo.drive": 73, "solo.tom": 100, "solo.nivel": 8.2, "dist.drive": 64, "dist.tom": 54.2, "dist.nivel": 75.4,
          "sat.ganho": 81, "sat.tom": 12, "sat.nivel": 33, "chorus.vel": 77, "chorus.prof": 20, "chorus.nivel": 14, "eco.tempo": 66, "eco.rep": 71, "eco.mix": 15,
          "delay.tempo": 100, "delay.rep": 11, "delay.mix": 52, "mola.decai": 91, "mola.tom": 5, "mola.mix": 63, "rev.tamanho": 18, "rev.tom": 88, "rev.mix": 47,
          "amp.ganho": 50.6, "amp.grave": 52.6, "amp.medio": 31.8, "amp.agudo": 79.2, "amp.presenca": 56.8, "amp.volume": 75.4,
          "voz.limpeza": 11, "voz.compressor": 82, "voz.grave": 33, "voz.médio": 74, "voz.agudo": 25, "voz.reverb": 66, "voz.eco": 47, "voz.volume": 58, "voz.dobra": 79 },
        grupos: { bateriaModo: 1, bateriaEstilo: 3, "voz.harmonia": 2, "voz.zoeira": 5, "wah.modo": 1, "solo.modo": 1, "chorus.modo": 1, "eco.modo": 2, instrumento: 1 },
        padrao: ["1010000010100001", "0000100000001010", "1111101010101010"], bpm: 133,
        pedais: { "gate.on": false, "wah.on": true, "comp.on": true, "fuzz.on": true, "solo.on": true, "dist.on": true, "sat.on": true, "chorus.on": true, "eco.on": true, "delay.on": false, "mola.on": true, "rev.on": false, "amp.on": false, "voz.on": false }
      }),
      atalhos: JSON.stringify({ afinador: "KeyA" }),
      predefinicoes: "[]"
    },
    // pré-definição da 0.1.x: só existiam Noise Gate, Distortion, Delay e Reverb. O som atual está com pedais novos ligados.
    antigo: {
      predefinicoes: JSON.stringify([{ nome: "Base", estado: {
        knobs: { "bateria.volume": 60, "gate.limite": 33, "gate.soltura": 44, "dist.drive": 55, "dist.tom": 66, "dist.nivel": 77, "delay.tempo": 25, "delay.rep": 35, "delay.mix": 45, "rev.tamanho": 10, "rev.tom": 20, "rev.mix": 30,
          "amp.ganho": 62, "amp.grave": 55, "amp.medio": 48, "amp.agudo": 60, "amp.presenca": 40, "amp.volume": 70 },
        grupos: { bateriaModo: 2, bateriaEstilo: 0 }, padrao: ["1000000010100000", "0000100000001000", "1010101010101010"], bpm: 100,
        pedais: { "gate.on": true, "dist.on": true, "delay.on": false, "rev.on": true, "amp.on": true, "voz.on": true } } }]),
      atual: JSON.stringify({ knobs: {}, grupos: {}, pedais: { "gate.on": true, "wah.on": true, "sat.on": true, "chorus.on": true, "eco.on": true, "mola.on": true, "dist.on": false, "delay.on": true, "rev.on": true, "amp.on": true, "voz.on": true } }),
      atalhos: JSON.stringify({ play1: "KeyQ", rec1: "Digit1" })     // até a 0.2.10 cada faixa tinha um Play
    },
    // vários presets, com instrumento, favorito e muitos pedais ligados
    presets: {
      predefinicoes: JSON.stringify([["Base limpa", 0, true, "comp", "delay", "rev"], ["Base com drive", 0, false, "sat", "rev"], ["Solo", 0, true, "gate", "solo", "delay", "rev"], ["Ambiente", 2, false, "chorus", "eco", "mola"], ["Funk com wah", 0, false, "comp", "wah", "rev"],
        ["Baixo com compressão", 1, false, "comp"], ["Todos os pedais ligados, com um nome bem comprido", 0, false, "gate", "oitavas", "wah", "comp", "fuzz", "solo", "dist", "sat", "phaser", "flanger", "chorus", "tremolo", "eco", "delay", "mola", "rev"], ["Direto", 1, false]
      ].map(([nome, instrumento, favorito, ...ligados], i) => ({ id: "exemplo-" + i, nome, favorito, criado: 1766000000000, alterado: 1766000000000, estado: { versao: 1, knobs: {}, grupos: { instrumento }, bpm: 92, pedais: Object.fromEntries(ligados.map(id => [id + ".on", true])), cadeia: ligados } }))),
      atual: JSON.stringify({ knobs: {}, grupos: {}, pedais: { "gate.on": true, "dist.on": true, "rev.on": true, "amp.on": true, "voz.on": true } })
    },
    // ajustes da 0.4.5: página inicial, tamanho da interface, animações e transmissão
    ajustes: { app: JSON.stringify({ versao: 1, volume: 90, volumeAoIniciar: 0, inicio: "loops", tamanho: 125, semAnimacao: 1, "transmissao.voz": 0, "transmissao.nivel": 35 }) },
    estragado: { atual: "{\"knobs\":", predefinicoes: "x", atalhos: "}", atalhosGlobais: "" }
  }
};
// os presets de fábrica entram na lista uma vez: aqui, só a primeira abertura (novo) os recebe
Object.entries(EXEMPLOS.salvos).forEach(([nome, s]) => { if (nome !== "novo") s.fabrica = JSON.stringify(["limpo", "blues", "rock", "solo", "chorus", "funk", "ambiente", "baixo"].map(x => "fabrica-" + x)); });
