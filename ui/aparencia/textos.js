// Os textos do app. Mudar uma frase é mudar aqui.
// Os nomes dos pedais, dos controles e dos modos ficam na lista de parâmetros (estado/parametros.js).
export const T = {
  paginas: { nome: "Principal", palco: "Palco", timbre: "Timbre", loops: "Loops", ritmo: "Ritmo", voz: "Voz", presets: "Presets", biblioteca: "Biblioteca", estudio: "Estúdio", ajustes: "Ajustes", mais: "Mais" },
  topo: { anterior: "Preset anterior", proximo: "Próximo preset", escolher: "Escolher preset", nenhum: "Selecionar preset", salvar: "Salvar", dicaSalvar: "Salvar o som atual como preset", entrada: "Entrada", afinador: "Afinador" },
  transporte: {
    nome: "Transporte", gravar: "Gravar", encerrar: "Encerrar gravação", reproduzir: "Reproduzir", parar: "Parar", desfazer: "Desfazer", posicao: "Posição",
    diminuir: "Diminuir andamento", aumentar: "Aumentar andamento", bpm: n => n + " BPM", compasso: "Compasso e tempo", metronomo: "Metrônomo", bateria: "Bateria", master: "Master"
  },
  palco: { presets: "Presets", verTodos: "Ver todos", semPedais: "Sem pedais", pedais: "Pedais", pedaleira: "Abrir pedaleira", faixas: "Abrir loop", camada: "Gravar camada" },
  timbre: { ativo: "Ativo", bypass: "Bypass", ativar: "Ativar", desativar: "Desativar", abrir: "Abrir", adicionar: "Adicionar pedal", incluir: "Adicionar", naCadeia: "Na cadeia", restaurar: "Restaurar", remover: "Remover" },
  loop: {
    atual: "Loop atual", semGravacao: "Sem gravações", resumo: (s, n) => `${s.toFixed(1).replace(".", ",").replace(",0", "")} s, ${n} ${n === 1 ? "faixa gravada" : "faixas gravadas"}`, descartar: "Fechar as faixas atuais?",
    botoes: {
      contagem: ["Contagem", "Um compasso antes da gravação"], metronomo: ["Metrônomo", "Somente no monitor, fora da gravação"],
      desfazer: ["Desfazer"], gravadas: "Importar da biblioteca", novo: "Novo loop", exportar: "Exportar", adicionar: "Nova faixa"
    },
    exportar: { completo: "Loop completo", umArquivo: "Um arquivo WAV", separadas: "Faixas separadas", porFaixa: "Um arquivo WAV por faixa", arquivo: "Exportar loop", pasta: "Pasta de destino", pronto: nome => "Exportado: " + nome },
    estados: { vazia: "Vazia", contagem: "Contagem", aguardando: "Pronta para gravar", gravando: "Gravando", tocando: "Reproduzindo", parada: "Parada" },
    contando: n => "Contagem " + n,
    gravando: tempo => "Gravando " + tempo,
    nomeDaFaixa: n => "Faixa " + n,
    removida: nome => `${nome} removida`,
    semNome: "Informe o nome do loop",
    salvo: nome => `Loop "${nome}" salvo`, aberto: nome => `Loop "${nome}" aberto`,
    faixaAdicionada: nome => `"${nome}" adicionada ao loop`, ocupado: "Indisponível durante a gravação"
  },
  faixa: {
    nome: "Nome da faixa", instrumento: "Instrumento", volume: "Volume", camada: "Gravar camada", mudo: "Mudo", apagar: "Apagar gravação", remover: "Remover faixa"
  },
  corte: {
    inicio: "Início", fim: "Fim", afastar: "Reduzir zoom", aproximar: "Aumentar zoom", tudo: "Ajustar", dicaTudo: "Exibir a gravação inteira", cortar: "Editar", dicaCortar: "Início, fim e trechos", aparar: "Aparar",
    dicaAparar: "Remover um trecho do loop", automatico: "Corte automático", dicaAutomatico: "Detectar início e fim", pronto: "Concluir",
    semEspaco: "Sem espaço para um novo trecho", restaurar: "Restaurar trecho",
    leitura: (ini, fim, aparado, dur) => `Início ${ini}  ·  Fim ${fim}` + (aparado ? `  ·  Aparado ${aparado}` : "") + `  ·  Duração ${dur}`,
    inicioDoTrecho: n => `Início do trecho ${n}`, fimDoTrecho: n => `Fim do trecho ${n}`
  },
  bateria: {
    sequenciador: "Sequenciador", restaurar: "Restaurar", passo: (peca, n) => `${peca}, passo ${n}`, andamento: "Andamento", compasso: "Compasso", mixagem: "Mixagem",
    metronomo: "Metrônomo no loop", dicaMetronomo: "Somente no monitor, fora das gravações", ativar: "Ativar", ativado: "Ativado",
    maisDevagar: "Diminuir andamento", maisRapido: "Aumentar andamento", tap: "Tap tempo", dicaTap: "Definir o andamento pelo toque",
    virada: "Virada", dicaVirada: "No próximo compasso", iniciar: "Reproduzir", parar: "Parar",
    viradaParada: "Inicie a bateria para usar a virada", seguindo: bpm => bpm + " BPM"
  },
  amplificador: {
    nome: "Amplificador", ligar: "Ligar amplificador", guitarra: "Valvulado limpo, caixa 2x12", baixo: "Baixo, uma oitava abaixo, caixa 2x10"
  },
  voz: {
    tratamento: "Tratamento", ambiencia: "Ambiência e nível", dobra: "Dobra", harmonia: "Harmonia", modificador: "Efeito de voz",
    efeitos: "Efeitos", mudo: "Mudo", dicaMudo: "Silenciar o microfone", ouvir: "Monitoração", dicaOuvir: "Retorno da voz. Use com fone de ouvido."
  },
  presets: {
    salvar: "Salvar preset", exemplo: "Nome do preset", importar: "Importar presets", exportar: "Exportar preset", buscar: "Buscar presets",
    abas: { todos: "Todos", favoritos: "Favoritos", guitarra: "Guitarra", baixo: "Baixo", violao: "Violão", setups: "Setups, em breve" },
    usar: "Carregar", emUso: "Em uso", semAtalho: "Sem atalho", semPedais: "Sem pedais", pedais: n => n === 0 ? "sem pedais" : n === 1 ? "1 pedal" : `${n} pedais`,
    favoritar: "Adicionar aos favoritos", desfavoritar: "Remover dos favoritos", atualizar: "Substituir", dicaAtualizar: "Pelo som atual", antes: "Mover antes", depois: "Mover depois",
    listaVazia: "Nenhum preset salvo", nada: "Nenhum preset encontrado", limpar: "Limpar filtros", semNome: n => "Preset " + n,
    salva: nome => `"${nome}" salvo`, atualizada: nome => `"${nome}" atualizado`, excluida: nome => `"${nome}" excluído`, exportada: arquivo => "Exportado: " + arquivo,
    importados: nomes => nomes.length === 1 ? `"${nomes[0]}" importado` : `${nomes.length} presets importados`,
    invalido: arquivo => `Arquivo de preset inválido: ${arquivo}`, versaoNova: arquivo => `Arquivo de uma versão mais recente do PowerLoop: ${arquivo}`,
    trocar: nome => `Substituir "${nome}"?`, excluir: nome => `Excluir "${nome}"?`
  },
  biblioteca: { abas: { loops: "Loops", gravadas: "Gravações", musicas: "Músicas, em breve" }, buscar: "Buscar na biblioteca", nada: "Nenhum resultado", limpar: "Limpar busca", hoje: "Hoje", ontem: "Ontem",
    musicas: "Músicas", textoMusicas: "Projetos do Estúdio, com faixas, versões e exportação." },
  breve: {
    selo: "Em breve", setups: "Setups", textoSetups: "Telas personalizadas com os pedais, o ritmo e os loops de cada música.",
    textoEstudio: "Gravação multipista, mixagem e exportação de músicas completas.",
    previa: { faixas: "Faixas", bateria: "Bateria", baixo: "Baixo", base: "Guitarra base", solo: "Solo", voz: "Voz", verso: "Verso", refrao: "Refrão", linha: "Linha de baixo" }
  },
  loops: {
    sessao: "Última sessão", sessaoAnterior: "Sessão anterior",                      // também é o nome da pasta de cada uma: não mudar
    exemplo: "Nome do loop", salvar: "Salvar loop", botaoAbrir: "Abrir", dicaPorCima: "Pelas faixas atuais",
    vazio: "Nenhum loop salvo", pasta: "Pasta", faixas: n => `${n} ${n === 1 ? "faixa" : "faixas"}`, abertoAgora: "Aberto agora",
    abrir: nome => `Fechar as faixas atuais e abrir "${nome}"?`, trocar: nome => `Substituir "${nome}"?`, excluir: nome => `Excluir "${nome}"?`
  },
  gravadas: { vazio: "Nenhuma gravação salva", adicionar: "Adicionar", dicaAdicionar: "Adicionar ao loop atual" },
  ajustes: {
    titulo: "Ajustes", secoes: { audio: "Áudio", transmissao: "Transmissão", desempenho: "Desempenho", atalhos: "Atalhos", interface: "Interface", sobre: "Sobre" },
    instrumento: "Instrumento", entrada: "Entrada do instrumento", microfone: "Microfone", saida: "Saída principal", master: "Master",
    automatica: "Automática", automatico: "Automático", nenhuma: "Nenhuma", nenhum: "Nenhum", padraoDoSistema: "Padrão do sistema",
    semInstrumento: "Nenhum instrumento detectado", semMicrofone: "Nenhum microfone detectado",
    transmissao: "Transmissão", subTransmissao: "Saída dedicada para Discord, OBS e videochamadas", dispositivo: "Dispositivo", selecionar: "Selecionar", escolhaTransmissao: "Selecione o dispositivo de transmissão", semCabo: "Nenhum cabo virtual detectado",
    envia: { instrumento: "Instrumento", voz: "Voz", loops: "Loops e bateria" }, semMetronomo: "Metrônomo não incluído", nivelDeEnvio: "Nível de envio",
    testar: "Teste de saída", subTestar: "Lado esquerdo, depois o direito", reproduzirTeste: "Reproduzir teste", reproduzindo: "Reproduzindo", volumeAoIniciar: "Restaurar volume ao iniciar",
    cpu: "Uso da CPU", falhas: "Falhas de áudio", paginaInicial: "Página inicial", tamanho: "Tamanho da interface", semAnimacao: "Reduzir animações",
    notaTransmissao: "Selecione o mesmo dispositivo como microfone no outro programa",
    latencia: "Latência", latenciaTotal: "Latência total", driver: "Driver", buffer: "Buffer", subBuffer: "Valores menores reduzem a latência e aumentam o uso da CPU",
    drivers: {
      "Windows Audio": ["Compartilhado", "Maior compatibilidade"],
      "Windows Audio (Low Latency Mode)": ["Baixa latência", "Compartilha a saída com outros programas"],
      "Windows Audio (Exclusive Mode)": ["Exclusivo", "Menor latência, sem outros sons na mesma saída"],
      "ASIO": ["ASIO", "Interfaces de áudio com driver ASIO"]
    },
    padrao: "Padrão", menorLatencia: "Menor latência", amostras: (n, fixo) => n + " amostras" + (fixo ? ", fixo neste driver" : ""),
    compensacao: "Compensação de gravação", subCompensacao: "Alinha as gravações ao que você ouve", compensado: (guitarra, voz) => `Instrumento ${guitarra}, voz ${voz}`, calibrar: "Calibrar",
    // no lugar da latência, na barra superior e em Desempenho
    situacao: { semSaida: "Saída indisponível", semEntrada: "Entrada desativada", semInstrumento: "Sem instrumento" },
    telaCheia: "Tela cheia", versao: v => "PowerLoop " + v
  },
  atalhos: {
    dica: "Atalhos globais funcionam com o PowerLoop em segundo plano.", dicaTecla: "Pressione a tecla. Esc cancela, Delete remove.", restaurar: "Restaurar padrão",
    grupos: { loop: "Loops", bateria: "Ritmo", pedais: "Pedais", predefinicoes: "Presets", voz: "Voz", geral: "Geral" },
    acoes: { rec: n => "Gravar faixa " + n, mudo: n => "Mudo da faixa " + n, desfazer: "Desfazer", pararTudo: "Reproduzir ou parar", metronomo: "Metrônomo", bateria: "Bateria", virada: "Virada", tap: "Tap tempo",
      som: n => "Preset " + n, mudoVoz: "Mudo da voz", instrumento: "Guitarra ou baixo", afinador: "Afinador", telaCheia: "Tela cheia" },
    colunas: ["Ação", "Atalho", "Global"], pressione: "Pressione…", nenhum: "Definir", emUso: "Em uso por outro programa",
    exigeModificador: "Atalhos globais exigem Ctrl ou Alt", removido: (tecla, acao) => `${tecla} removido de "${acao}"`, restaurados: "Atalhos padrão restaurados"
  },
  afinador: {
    titulo: "Afinador", mudo: "Saída em mudo", tocar: "Aguardando sinal", afinado: "Afinado", abaixo: "Aperte a corda", acima: "Solte a corda",
    cordas: "Cordas", afinacao: "Afinação padrão, 440 Hz"
  },
  sincronia: {
    titulo: "Compensação de gravação", dica: "Aproxime o fone do captador ou do microfone e inicie a calibração.",
    calibrar: "Calibrar", medindo: "Medindo…", guitarra: "Guitarra e baixo", microfone: "Voz e violão", menos: "Diminuir 1 ms", mais: "Aumentar 1 ms", zerar: "Zerar",
    total: ms => `Total ${ms} ms`, calibrado: " · calibrado", naoCaptado: " · sem sinal", semAparelho: "Nenhum microfone detectado", semSinal: "Sinal não detectado. Aumente o Master ou aproxime o fone."
  },
  // avisos do programa, pelo código que ele manda
  programa: {
    "nada-para-desfazer": "Nada para desfazer",
    "corte-gravando": "Edição indisponível durante a gravação",
    "loop-sem-nome": "Informe o nome do loop",
    "loop-ja-existe": "Já existe um loop com este nome",
    "loop-nao-salvou": "Não foi possível salvar o loop",
    "loop-nao-abriu": "Não foi possível abrir o loop",
    "exportar-gravando": "Exportação indisponível durante a gravação",
    "loop-nao-exportou": "Não foi possível exportar o loop",
    "faixa-gravando": "Indisponível durante a gravação",
    "faixa-nao-abriu": "Não foi possível abrir a gravação",
    "arquivo-nao-salvou": "Não foi possível salvar o arquivo",
    "loop-nao-renomeou": "Não foi possível renomear o loop",
    "loop-nao-excluiu": "Não foi possível excluir o loop"
  },
  geral: { salvar: "Salvar", cancelar: "Cancelar", fechar: "Fechar", desfazer: "Desfazer", renomear: "Renomear", excluir: "Excluir", substituir: "Substituir", abrir: "Abrir", exportar: "Exportar", buscar: "Buscar", maisAcoes: "Mais ações" }
};
