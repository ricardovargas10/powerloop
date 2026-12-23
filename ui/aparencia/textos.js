// Os textos do app. Mudar uma frase é mudar aqui.
// Os nomes dos pedais e dos botões ficam na lista de parâmetros (estado/parametros.js).
export const T = {
  secoes: {
    loop: ["Loop station", "A primeira gravação define o tamanho do loop. Rec grava, encerra e soma camadas."],
    pedais: ["Pedais", "Clique no pedal para ligar ou desligar. Arraste os botões para cima ou para baixo para ajustar."],
    amplificador: ["Amplificador", "No modo Baixo, a guitarra soa uma oitava abaixo."], voz: ["Voz", "Processamento do microfone USB"],
    bateria: ["Bateria", "Play / Stop inicia e para a bateria. O Delay acompanha o andamento."]
  },
  menu: { titulo: "Menu", sons: "Pré-definições de som", abas: { sons: "Pré-definições", loops: "Loops salvos", gravadas: "Faixas gravadas", atalhos: "Atalhos" } },
  loop: {
    topo: ["Faixas ilimitadas"], titulo: "Loop Station", sub: "Gravação em camadas", visor: { faixa: "Faixa", tempo: "Tempo", compasso: "Compasso" },
    botoes: {
      contagem: ["Contagem 1·2·3·4", "Contagem de 1 a 4 antes de gravar, com o loop parado."], metronomo: ["Metrônomo", "Clique em cada tempo, no andamento da bateria. Só no fone: não entra na gravação."],
      desfazer: ["Desfazer", "Desfaz a última gravação ou exclusão."], gravadas: ["Faixas gravadas", "Adicionar uma faixa de um loop salvo."], salvar: ["Salvar loop", "Salva as faixas para continuar depois."], adicionar: "+ Adicionar faixa"
    },
    estados: { vazia: "Vazia", contagem: "Contando", aguardando: "Aguardando som", gravando: "Gravando", tocando: "Tocando", parada: "Parada" },
    contando: n => "Contando… " + n,
    gravando: tempo => "Gravando " + tempo,
    comTempo: (estado, tempo) => estado + " · " + tempo,
    nomeDaFaixa: n => "Faixa " + n,
    faixaVazia: tecla => tecla ? `Pressione Rec (${tecla}) para gravar` : "Pressione Rec para gravar",
    tocar: "Tocar faixas", parar: "Parar tudo",
    removida: nome => `${nome} removida`,
    semNome: "Dê um nome ao loop",
    salvo: nome => `Loop "${nome}" salvo`, aberto: nome => `Loop "${nome}" aberto`,
    faixaAdicionada: nome => `"${nome}" adicionada`, ocupado: "Indisponível durante a gravação"
  },
  faixa: {
    nome: "Nome da faixa", instrumento: "Instrumento desta faixa", volume: "Vol", rec: "Rec", dicaRec: "Rec: grava, encerra e soma camadas", mudo: "Mudo", apagar: "Apagar",
    dicaApagar: "Apaga a gravação da faixa. Use Desfazer para recuperar.", remover: "Remover faixa"
  },
  corte: {
    inicio: "Início", fim: "Fim", afastar: "Afastar", aproximar: "Aproximar", tudo: "Tudo", dicaTudo: "Ver a gravação inteira", cortar: "✂ Cortar", dicaCortar: "Editar início e fim", aparar: "Aparar",
    dicaAparar: "Aparar um trecho do loop, no ponto clicado", automatico: "Automático", dicaAutomatico: "Restaurar o corte automático", pronto: "Pronto",
    semEspaco: "Sem espaço livre nesta área", restaurar: "Restaurar",
    leitura: (ini, fim, aparado, dur) => `Início ${ini}  ·  Fim ${fim}` + (aparado ? `  ·  Aparado ${aparado}` : "") + `  ·  Duração ${dur}`,
    inicioDoTrecho: n => `Início da região aparada ${n}`, fimDoTrecho: n => `Fim da região aparada ${n}`
  },
  pedal: { topo: ["9V DC", "True bypass"], pisar: "Pedal" },
  bateria: {
    topo: ["Marcador de tempo", "Sincroniza o Delay"], titulo: "Bateria", sub: "Clique ou bateria completa", andamento: "Andamento", compasso: "Compasso", volume: "Volume",
    maisDevagar: "Mais devagar", maisRapido: "Mais rápido", tap: "Tap tempo", dicaTap: "Toque no ritmo para definir o andamento.",
    virada: "Virada", dicaVirada: "Executa uma virada no próximo compasso.", play: "Play / Stop",
    tocando: "Tocando", parada: "Parada", viradaParada: "Ligue a bateria para usar a virada", seguindo: bpm => "Seguindo a bateria · " + bpm
  },
  amplificador: {
    topo: ["Simulador valvulado", "Caixa simulada"], ligar: "Liga e desliga o amplificador",
    guitarra: { titulo: "Amp Guitarra", sub: "Valvulado · limpo", caixa: "Caixa 2x12" },
    baixo: { titulo: "Amp Baixo", sub: "Guitarra uma oitava abaixo", caixa: "Caixa 2x10 de baixo" }
  },
  voz: {
    topo: ["Microfone USB", "Canal de voz"], titulo: "Voz", sub: "Limpeza · compressor · efeitos", dobra: "Dobra", harmonia: "Harmonia", notaHarmonia: "Segunda voz cantando junto", modificador: "Modificador de voz",
    efeitos: "Efeitos", mudo: "Mudo", dicaMudo: "Silencia o microfone", ouvir: "Ouvir no fone", dicaOuvir: "Retorno da voz no fone de ouvido. Mantenha desligado ao usar caixas de som."
  },
  predefinicoes: {
    titulo: "Pré-definições", salvarAtual: "+ Salvar som atual", editar: "Editar", salvar: "Salvar som atual", exemplo: "Nome (ex.: Base da live)",
    dica: "Salve o som montado (pedais, amplificador, bateria e voz). O som atual é guardado automaticamente e restaurado ao abrir o PowerLoop. As 4 primeiras pré-definições da lista recebem atalho.",
    usar: "Usar", atualizar: "Atualizar", dicaAtualizar: "Substitui esta pré-definição pelo som atual", subir: "Subir na lista", descer: "Descer na lista",
    nenhuma: "Nenhuma ainda", listaVazia: "Nenhuma pré-definição salva. Monte o som e salve-o abaixo.", semNome: n => "Som " + n,
    salva: nome => `"${nome}" salva`, atualizada: nome => `"${nome}" atualizada`, excluida: nome => `"${nome}" excluída`,
    trocar: nome => `Trocar "${nome}" pelo som atual?`, excluir: nome => `Excluir "${nome}"?`,
    emUso: "em uso · ", atalho: tecla => `atalho ${tecla}`, semAtalho: "sem atalho"
  },
  loops: {
    sessao: "Última sessão", sessaoAnterior: "Sessão anterior",
    dica: "Salve as faixas do loop para continuar depois. A gravação em andamento é guardada automaticamente em “Última sessão”; renomeie para mantê-la.", exemplo: "Nome do loop (ex.: Ideia do refrão)", salvar: "Salvar loop atual",
    botaoAbrir: "Abrir", salvarPorCima: "Salvar por cima", dicaPorCima: "Substitui este loop pelas faixas atuais",
    vazio: "Nenhum loop salvo ainda.", pasta: p => "Ficam em " + p, faixas: n => `${n} ${n === 1 ? "faixa gravada" : "faixas gravadas"}`, abertoAgora: " · aberto agora",
    abrir: "As faixas atuais serão fechadas. Deseja abrir este loop?", trocar: nome => `Trocar "${nome}" pelas faixas de agora?`,
    excluir: nome => `Excluir "${nome}"? O loop será movido para a Lixeira.`
  },
  gravadas: { dica: "Faixas dos loops salvos, adicionadas na primeira posição vazia. Em um loop de outro tamanho, a faixa se repete até preencher.", vazio: "Nenhuma faixa gravada nos loops salvos", adicionar: "Adicionar" },
  atalhos: {
    dica: "Clique em um atalho e pressione as teclas. Esc cancela, Delete remove.<br>Global: funciona com o PowerLoop em segundo plano e no Stream Deck (ação Atalho). Exige Ctrl ou Alt.", restaurar: "Restaurar padrão",
    grupos: { loop: "Loop station", bateria: "Bateria", pedais: "Pedais", predefinicoes: "Pré-definições", voz: "Voz", geral: "Geral" },
    acoes: { rec: n => "Rec · faixa " + n, mudo: n => "Mudo · faixa " + n, desfazer: "Desfazer", pararTudo: "Tocar / parar faixas", metronomo: "Metrônomo", bateria: "Play / stop", virada: "Virada", tap: "Tap tempo",
      som: n => "Pré-definição " + n, mudoVoz: "Mudo", instrumento: "Guitarra / Baixo", afinador: "Afinador", telaCheia: "Tela cheia" },
    colunas: ["Ação", "Atalho", "Global"], pressione: "Pressione…", nenhum: "—", emUso: "Em uso por outro programa",
    exigeModificador: "Atalhos globais exigem Ctrl ou Alt", removido: (tecla, acao) => `${tecla} removido de "${acao}"`, restaurados: "Atalhos padrão restaurados"
  },
  aparelhos: {
    guitarra: "Guitarra", microfone: "Microfone", instrumento: "Instrumento", dicaInstrumento: "Instrumento em uso. Vale para o som ao vivo e para as novas faixas.", atraso: "Atraso", dicaAtraso: "Latência entre tocar e ouvir. Clique para ajustar.",
    chamada: "Chamada", dicaChamada: "Envia o som do PowerLoop, com a sua voz, para o Discord ou para a transmissão.", volume: "Volume geral",
    automatico: "Automático", nenhuma: "Nenhuma", nenhum: "Nenhum", conecte: "Conecte a guitarra", semMicrofone: "Sem microfone", desligada: "Desligada",
    igualAoWindows: "Igual ao Windows", saida: "Saída", saidaWindows: "Saída · igual ao Windows",
    modos: {
      "Windows Audio": ["Normal", "Maior compatibilidade, com mais latência"],
      "Windows Audio (Low Latency Mode)": ["Baixa latência", "Os demais sons do computador continuam funcionando"],
      "Windows Audio (Exclusive Mode)": ["Exclusivo", "Menor latência. Os demais sons do computador ficam indisponíveis nesta saída enquanto o PowerLoop estiver aberto"],
      "ASIO": ["ASIO", "Para interface de áudio ou driver ASIO"]
    },
    grupoSincronia: "Gravação", grupoModo: "Modo do áudio", grupoBuffer: "Tamanho do buffer", padrao: "Padrão", menorAtraso: "Menor atraso",
    amostras: (n, fixo) => n + " amostras" + (fixo ? " · tamanho fixo neste modo" : ""),
    dicaBuffer: "Buffers menores reduzem a latência. Se o som falhar, escolha um tamanho maior.",
    semSom: "Sem som", guitarraDesligada: "Guitarra desligada", plugue: "Plugue a guitarra"
  },
  afinador: {
    titulo: "Afinador", abrir: "Afinar", dica: "Abre o afinador. O som do instrumento fica mudo enquanto ele estiver aberto.", mudo: "O som do instrumento fica mudo enquanto o afinador estiver aberto.",
    tocar: "Toque uma corda", afinado: "Afinado", abaixo: "Abaixo do tom", acima: "Acima do tom",
    cordas: ["Guitarra · afinação padrão: E2 A2 D3 G3 B3 E4", "Baixo · afinação padrão: E1 A1 D2 G2", "Violão (microfone) · afinação padrão: E2 A2 D3 G3 B3 E4"]
  },
  sincronia: {
    titulo: "Sincronia", dica: "Compensa o atraso entre tocar e gravar. Encoste o fone no captador da guitarra ou no microfone e clique em Calibrar.",
    calibrar: "Calibrar", medindo: "Medindo…", guitarra: "Guitarra e baixo", microfone: "Voz e violão", menos: "Menos 1 ms", mais: "Mais 1 ms", zerar: "Zerar",
    total: ms => `Atraso total ${ms} ms`, calibrado: " · calibrado", naoCaptado: " · sinal não captado", semAparelho: "Sem microfone", semSinal: "Aumente o volume geral ou aproxime o fone.",
    opcao: "Calibrar sincronia", subDaOpcao: "Ajusta o tempo das gravações aos seus aparelhos"
  },
  janela: { telaCheia: "Tela cheia", sairDaTelaCheia: "Sair da tela cheia", versao: v => "PowerLoop · versão " + v },
  // avisos do programa, pelo código que ele manda
  programa: {
    "nada-para-desfazer": "Não há nada para desfazer",
    "corte-gravando": "Corte indisponível durante a gravação",
    "loop-sem-nome": "Dê um nome ao loop",
    "loop-ja-existe": "Já existe um loop com este nome",
    "loop-nao-salvou": "Não foi possível salvar o loop",
    "loop-nao-abriu": "Não foi possível abrir este loop",
    "faixa-gravando": "Indisponível durante a gravação",
    "faixa-nao-abriu": "Não foi possível abrir esta faixa",
    "loop-nao-renomeou": "Não foi possível renomear o loop",
    "loop-nao-excluiu": "Não foi possível excluir o loop"
  },
  geral: { sim: "Sim", nao: "Não", salvar: "Salvar", cancelar: "Cancelar", fechar: "Fechar", desfazer: "Desfazer", renomear: "Renomear", excluir: "Excluir" }
};
