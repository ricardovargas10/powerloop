// Os textos do app. Mudar uma frase é mudar aqui.
// Os nomes dos pedais, dos controles e dos modos ficam na lista de parâmetros (estado/parametros.js).
export const T = {
  paginas: { nome: "Principal", palco: "Palco", timbre: "Timbre", pedais: "Pedais", loops: "Loops", ritmo: "Ritmo", voz: "Voz", presets: "Presets", biblioteca: "Biblioteca", estudio: "Estúdio", ajustes: "Configurações", ajuda: "Ajuda", mais: "Mais" },
  topo: { menu: "Menu", voltar: "Voltar", avancar: "Avançar", anterior: "Preset anterior", proximo: "Próximo preset", escolher: "Escolher preset", nenhum: "Selecionar preset", salvar: "Salvar preset", dicaSalvar: "Salvar o som atual como preset", entrada: "Entrada", afinador: "Afinador" },
  transporte: {
    nome: "Transporte", gravar: "Gravar", encerrar: "Encerrar gravação", reproduzir: "Reproduzir", parar: "Parar", desfazer: "Desfazer", posicao: "Posição",
    diminuir: "Diminuir andamento", aumentar: "Aumentar andamento", bpm: n => Math.round(n) + " BPM", compasso: "Compasso e tempo", contagem: "Contagem", metronomo: "Metrônomo", bateria: "Bateria", master: "Master"
  },
  palco: { presets: "Presets", verTodos: "Ver todos", primeira: "Gravar loop", sobreAPrimeira: "A primeira gravação define a duração", pedais: "Pedais em uso", pedaleira: "Abrir pedaleira", faixas: "Ver loop", camada: "Gravar camada" },
  timbre: { ativar: "Ativar", desativar: "Desativar", abrir: "Abrir", adicionar: "Adicionar pedal", incluir: "Adicionar", naCadeia: "Na cadeia", mais: "Mais pedais", restaurar: "Restaurar", remover: "Remover" },
  loop: {
    atual: "Loop atual", semGravacao: "Sem gravações", nenhumAberto: "Nenhum loop aberto", resumo: (s, n) => `${s.toFixed(1).replace(".", ",").replace(",0", "")} s, ${n} ${n === 1 ? "faixa gravada" : "faixas gravadas"}`, porSalvar: "Não salvo",
    botoes: {
      contagem: ["Contagem", "Um compasso antes da gravação"], metronomo: ["Metrônomo", "Somente no monitor, fora da gravação"],
      duracao: "Duração", desfazer: ["Desfazer"], gravadas: "Importar da biblioteca", novo: "Novo loop", fechar: "Fechar loop", exportar: "Exportar", adicionar: "Nova faixa", adicionarVoz: "Faixa de voz"
    },
    exportar: { completo: "Loop completo", umArquivo: "Um arquivo WAV", separadas: "Faixas separadas", porFaixa: "Um arquivo WAV por faixa", arquivo: "Exportar loop", pasta: "Pasta de destino", pronto: nome => "Exportado: " + nome },
    estados: { vazia: "Vazia", contagem: "Contagem", aguardando: "Pronta para gravar", gravando: "Gravando", tocando: "Reproduzindo", parada: "Parada" },
    contando: n => "Contagem " + n,
    duracoes: n => n === 0 ? "Livre" : n === 1 ? "1 compasso" : `${n} compassos`, livre: "Encerramento manual", duracaoDefinida: "Definida pela primeira gravação",
    gravando: tempo => "Gravando " + tempo,
    nomeDaFaixa: n => "Faixa " + n, nomeDaVoz: n => n === 1 ? "Voz" : "Voz " + n,
    semMicrofone: "Nenhum microfone selecionado", abrirVoz: "Abrir Voz", microfoneEmMudo: "Microfone em mudo",
    removida: nome => `${nome} removida`, adicionada: nome => `${nome} adicionada`,
    semNome: "Informe o nome do loop",
    salvo: nome => `Loop "${nome}" salvo`, aberto: nome => `Loop "${nome}" aberto`,
    faixaAdicionada: nome => `"${nome}" adicionada ao loop`, ocupado: "Indisponível durante a gravação"
  },
  faixa: {
    nome: "Nome da faixa", instrumento: "Instrumento", volume: "Volume", camada: "Gravar camada", mudo: "Mudo", apagar: "Apagar gravação", remover: "Remover faixa"
  },
  corte: {
    inicio: "Início", fim: "Fim", afastar: "Reduzir zoom", aproximar: "Aumentar zoom", tudo: "Ajustar", dicaTudo: "Exibir a gravação inteira", cortar: "Editar", dicaCortar: "Início, fim e trechos do loop", todas: "Aplicado a todas as faixas", aparar: "Aparar",
    dicaAparar: "Remover um trecho do loop", automatico: "Corte automático", dicaAutomatico: "Detectar início e fim", pronto: "Concluir",
    semEspaco: "Sem espaço para um novo trecho", restaurar: "Restaurar trecho",
    leitura: (ini, fim, aparado, dur) => `Início ${ini}  ·  Fim ${fim}` + (aparado ? `  ·  Aparado ${aparado}` : "") + `  ·  Duração ${dur}`,
    inicioDoTrecho: n => `Início do trecho ${n}`, fimDoTrecho: n => `Fim do trecho ${n}`
  },
  bateria: {
    sequenciador: "Sequenciador", restaurar: "Restaurar", passo: (peca, n) => `${peca}, passo ${n}`, andamento: "Andamento", compasso: "Compasso", mixagem: "Mixagem",
    metronomo: "Metrônomo no loop", dicaMetronomo: "Somente no monitor, fora das gravações",
    maisDevagar: "Diminuir andamento", maisRapido: "Aumentar andamento", tap: "Tap tempo", dicaTap: "Definir o andamento pelo toque", doLoop: "Andamento do loop", dicaDoLoop: "Calculado pela duração do loop",
    virada: "Virada", dicaVirada: "No próximo compasso", iniciar: "Reproduzir", parar: "Parar",
    viradaParada: "Inicie a bateria para usar a virada", seguindo: bpm => Math.round(bpm) + " BPM"
  },
  amplificador: {
    nome: "Amplificador", ligar: "Ligar amplificador", guitarra: "Valvulado limpo, caixa 2x12", baixo: "Baixo, uma oitava abaixo, caixa 2x10"
  },
  voz: {
    microfone: "Microfone", quantidade: "Quantidade", tratamento: "Tratamento", ambiencia: "Ambiência e nível", dobra: "Dobra", harmonia: "Harmonia", modificador: "Efeito de voz",
    efeitos: "Efeitos", mudo: "Mudo", dicaMudo: "Silenciar o microfone", ouvir: "Monitoração", dicaOuvir: "Retorno da voz. Use com fone de ouvido.",
    restaurar: "Restaurar", restaurada: "Voz restaurada"
  },
  presets: {
    salvar: "Salvar preset", exemplo: "Nome do preset", importar: "Importar presets", exportar: "Exportar preset", buscar: "Buscar presets",
    abas: { todos: "Todos", favoritos: "Favoritos", guitarra: "Guitarra", baixo: "Baixo", violao: "Violão", setups: "Setups, em breve" },
    conteudo: "Pedais, amplificador e instrumento", comoNovo: "Salvar como novo", alterado: "Alterado", deFabrica: "Presets de fábrica",
    usar: "Carregar", emUso: "Em uso", semAtalho: "Sem atalho", semPedais: "Sem pedais", pedais: n => n === 0 ? "sem pedais" : n === 1 ? "1 pedal" : `${n} pedais`,
    favoritar: "Adicionar aos favoritos", desfavoritar: "Remover dos favoritos", atualizar: "Substituir", dicaAtualizar: "Pelo som atual", antes: "Mover antes", depois: "Mover depois",
    listaVazia: "Nenhum preset salvo", nada: "Nenhum preset encontrado", limpar: "Limpar filtros", semNome: n => "Preset " + n, jaExiste: "Já existe um preset com este nome", comDesativados: nomes => nomes.length === 1 ? `Pedal desativado: ${nomes[0]}` : `Pedais desativados: ${nomes.join(", ")}`,
    salva: nome => `"${nome}" salvo`, atualizada: nome => `"${nome}" atualizado`, descartadas: nome => `Alterações em "${nome}" descartadas`, somDescartado: "Som anterior descartado", excluida: nome => `"${nome}" excluído`, exportada: arquivo => "Exportado: " + arquivo,
    adicionados: nomes => nomes.length === 1 ? `"${nomes[0]}" adicionado` : `${nomes.length} presets adicionados`,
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
    sessao: "Última sessão", sessaoAnterior: "Sessão anterior",                      // só o nome da pasta de cada uma, nunca aparece: não mudar
    recuperada: "Gravação não salva da última sessão",
    exemplo: "Nome do loop", salvar: "Salvar loop", naoSalvar: "Não salvar", sobreONome: "O nome identifica o loop na Biblioteca", antesDeFechar: "O loop atual tem gravações não salvas", comoSalvar: "Grave um loop e selecione Salvar loop", botaoAbrir: "Abrir", dicaPorCima: "Pelas faixas atuais",
    salvos: "Loops salvos", vazio: "Nenhum loop salvo", pasta: "Pasta", faixas: n => `${n} ${n === 1 ? "faixa" : "faixas"}`, abertoAgora: "Aberto agora", excluido: nome => `"${nome}" movido para a Lixeira`,
    trocar: nome => `Substituir "${nome}"?`, excluir: nome => `Excluir "${nome}"?`
  },
  gravadas: { vazio: "Nenhuma gravação salva", adicionar: "Adicionar", dicaAdicionar: "Adicionar ao loop atual" },
  ajustes: {
    titulo: "Configurações", secoes: { audio: "Áudio", transmissao: "Transmissão", desempenho: "Desempenho", atalhos: "Atalhos", interface: "Interface", sobre: "Sobre" },
    instrumento: "Instrumento", entrada: "Entrada do instrumento", ganho: "Ganho de entrada", ganhoVoz: "Ganho do microfone", subGanho: "Nível do instrumento antes dos pedais", microfone: "Microfone", saida: "Saída principal", master: "Master",
    automatica: "Automática", automatico: "Automático", nenhuma: "Nenhuma", nenhum: "Nenhum", padraoDoSistema: "Padrão do sistema",
    semInstrumento: "Nenhum instrumento detectado", semMicrofone: "Nenhum microfone detectado",
    transmissao: "Transmissão", subTransmissao: "Saída dedicada para Discord, OBS e videochamadas", dispositivo: "Dispositivo", selecionar: "Selecionar", escolhaTransmissao: "Selecione o dispositivo de transmissão", semCabo: "Nenhum cabo virtual detectado",
    envia: { instrumento: "Instrumento", voz: "Voz", loops: "Loops e bateria" }, semMetronomo: "Metrônomo não incluído", nivelDeEnvio: "Nível de envio",
    testar: "Teste de saída", subTestar: "Lado esquerdo, depois o direito", reproduzirTeste: "Reproduzir teste", reproduzindo: "Reproduzindo", volumeAoIniciar: "Restaurar volume ao iniciar",
    cpu: "Uso da CPU", falhas: "Falhas de áudio", paginaInicial: "Página inicial", tamanho: "Tamanho da interface", semAnimacao: "Reduzir animações",
    notaTransmissao: "Selecione o mesmo dispositivo como microfone no outro programa",
    latencia: "Latência", latenciaTotal: "Latência total", niveisDeLatencia: { certo: "baixa", medio: "média", alto: "alta" }, driver: "Driver", buffer: "Buffer", subBuffer: "Valores menores reduzem a latência e aumentam o uso da CPU",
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
  inicio: {
    titulo: "Configuração inicial", etapa: (n, total) => `Etapa ${n} de ${total}`, depois: "Configurar depois", voltar: "Voltar", continuar: "Continuar", concluir: "Concluir", concluida: "Configuração concluída", primeira: "Configuração concluída. Escolha um preset no Palco.",
    ligacao: "Interface de áudio, cabo USB para guitarra ou entrada de linha. A entrada de microfone pode adicionar ruído.",
    etapas: {
      instrumento: ["Conecte o instrumento", "Selecione a entrada e toque algumas notas."],
      saida: ["Selecione a saída", "Reproduza o teste e ajuste o Master."],
      microfone: ["Conecte o microfone", "Opcional. Usado para voz e violão."]
    },
    sinal: { aguardando: "Aguardando sinal", detectado: "Sinal detectado", alto: "Sinal alto", reduza: "Reduza o ganho ou o volume do instrumento", db: n => (n < 0 ? "−" : "") + Math.abs(n) + " dB" }
  },
  backup: {
    nome: "Backup", detalhe: "Presets, loops, atalhos e configurações", exportar: "Exportar backup", restaurar: "Restaurar backup", botaoRestaurar: "Restaurar",
    exportando: p => `Exportando, ${p}%`, restaurando: p => `Restaurando, ${p}%`, exportado: nome => "Exportado: " + nome, restaurado: "Backup restaurado",
    confirmar: d => `Restaurar o backup de ${new Date(d.criado).toLocaleDateString("pt-BR")}, com ${d.presets} ${d.presets === 1 ? "preset" : "presets"} e ${d.loops} ${d.loops === 1 ? "loop" : "loops"}? Presets, atalhos e configurações atuais serão substituídos. Loops atuais serão mantidos.`
  },
  diagnostico: { nome: "Diagnóstico", detalhe: "Registro técnico para o suporte", salvar: "Salvar arquivo", titulo: "Salvar diagnóstico" },
  pedais: { abas: { meus: "Meus pedais", catalogo: "Catálogo" }, buscar: "Buscar pedais", base: "Pedais base", abrir: "Abrir", desativado: "Desativado", ativar: nome => `Ativar ${nome}`,
    resumo: (total, ativos) => (total === 1 ? "1 pedal" : `${total} pedais`) + (ativos === total ? "" : ativos === 1 ? ", 1 ativo" : `, ${ativos} ativos`) },
  plugins: {
    pacotes: "Pacotes", avulsos: "Pedais avulsos", classicos: "Clássicos", baixar: "Baixar", baixando: "Baixando…", atualizar: "Atualizar", remover: "Remover", tem: "Instalado",
    conteudo: (pedais, presets) => (pedais === 1 ? "1 pedal" : `${pedais} pedais`) + (presets ? presets === 1 ? ", 1 preset" : `, ${presets} presets` : ""),
    carregando: "Carregando catálogo", semCatalogo: "Não foi possível carregar o catálogo", tentar: "Tentar novamente", falhou: "Não foi possível baixar o pacote",
    instalado: nome => `${nome} instalado`, atualizado: nome => `${nome} atualizado`, removido: nome => `${nome} removido`
  },
  feedback: {
    titulo: "Enviar feedback", detalhe: "Problemas e sugestões", tipos: { problema: "Problema", sugestao: "Sugestão" }, enviar: "Enviar",
    exemplos: { problema: "O que aconteceu e em qual página", sugestao: "O que você gostaria de ver no PowerLoop" },
    dados: "Dados técnicos", subDados: "Versão, driver, latência e uso da CPU", nota: "O envio não inclui nome, e-mail nem arquivos.", enviando: "Enviando…", enviado: "Feedback enviado", falhou: "Não foi possível enviar o feedback"
  },
  licencas: { nome: "Licenças", detalhe: "Componentes de terceiros", ver: "Ver licenças" },
  // vai: a página e a seção que o botão abre; abre: a janela
  ajuda: {
    buscar: "Buscar na ajuda", nada: "Nenhum resultado", limpar: "Limpar busca", configuracao: "Configuração inicial", subConfiguracao: "Instrumento, saída e microfone", iniciar: "Iniciar", subAtalhos: "Teclas do programa e globais",
    grupos: { guia: "Guia", problemas: "Solução de problemas" },
    assuntos: {
      guia: [
        { titulo: "Gravar um loop", vai: "loops", botao: "Abrir Loops", passos: ["Em Loops, selecione Gravar na faixa 1 e toque.", "Selecione Gravar novamente para encerrar. Esse ponto define a duração do loop. Com a Duração em compassos, a gravação é encerrada automaticamente.", "Grave as demais faixas. Todas têm a mesma duração e são reproduzidas juntas.", "Em uma faixa gravada, Gravar adiciona uma camada. Desfazer remove a última.", "Selecione Salvar loop e informe um nome. O loop salvo aparece na Biblioteca."] },
        { titulo: "Gravar voz", vai: "loops", botao: "Abrir Loops", passos: ["Em Voz, selecione o microfone e confira o nível.", "Escolha os efeitos: Reverb, Harmonia e Efeito de voz entram na gravação. Para gravar sem reverb, selecione Desativado.", "Em Loops, selecione Faixa de voz e depois Gravar.", "Use fone de ouvido: com caixas de som, o microfone capta o loop."] },
        { titulo: "Fechar o loop e abrir outro", vai: "loops", botao: "Abrir Loops", passos: ["Em Loops, selecione Fechar loop. Com gravações não salvas, o PowerLoop pergunta antes.", "Escolha um dos loops salvos ou selecione Novo loop."] },
        { titulo: "Montar a pedaleira", vai: "timbre", botao: "Abrir Timbre", passos: ["Em Timbre, selecione Adicionar pedal e escolha o efeito.", "Selecione o pedal na cadeia para ajustar os controles. Amplificador abre os controles do amplificador.", "O pisante liga e desliga o efeito.", "Nos botões giratórios, clique duplo restaura o valor, Shift reduz o passo do ajuste e o número pode ser digitado."] },
        { titulo: "Baixar, ativar e desativar pedais", vai: "pedais:meus", botao: "Abrir Pedais", passos: ["Em Pedais, Catálogo, selecione Baixar no pacote ou no pedal avulso.", "Meus pedais mostra tudo o que está instalado, separado por pacote.", "A chave desativa um pedal ou o pacote inteiro: ele sai da cadeia, da lista Adicionar pedal e dos atalhos, sem ser removido.", "Remover retira o pacote do computador. Os presets que você alterou continuam na lista."] },
        { titulo: "Salvar e carregar presets", vai: "presets", botao: "Abrir Presets", passos: ["O preset guarda os pedais, o amplificador e o instrumento. Bateria, andamento e voz não mudam ao trocar de preset.", "Selecione Salvar preset para substituir o preset em uso ou salvar como novo. O ponto ao lado do nome indica alterações não salvas.", "Para carregar, selecione Carregar no cartão do preset.", "Os quatro primeiros presets têm atalho, de F1 a F4 no mapa padrão."] },
        { titulo: "Transmitir para Discord e OBS", vai: "ajustes:transmissao", botao: "Abrir Transmissão", passos: ["Em Configurações, Transmissão, selecione o dispositivo de um cabo virtual e ligue a chave.", "Selecione o conteúdo: instrumento, voz, loops e bateria.", "No outro programa, selecione o mesmo dispositivo como microfone.", "O metrônomo e a contagem são reproduzidos somente no monitor."] },
        { titulo: "Afinar o instrumento", abre: "afinador", botao: "Abrir Afinador", passos: ["Abra o Afinador e toque uma corda por vez.", "Aperte ou solte a corda até a indicação Afinado.", "A saída permanece em mudo enquanto o Afinador está aberto."] },
        { titulo: "Migrar para outro computador", vai: "ajustes:sobre", botao: "Abrir Backup", passos: ["Em Configurações, Sobre, exporte o backup.", "No outro computador, selecione Restaurar e abra o arquivo.", "Entradas, saídas e latência são configuradas em cada computador."] }
      ],
      problemas: [
        { titulo: "Sem som", vai: "ajustes:audio", botao: "Abrir Áudio", passos: ["Confira o nível do Master.", "Em Configurações, Áudio, selecione a saída e reproduza o teste.", "Feche o Afinador: ele mantém a saída em mudo."] },
        { titulo: "Instrumento sem sinal", vai: "ajustes:audio", botao: "Abrir Áudio", passos: ["Confira o cabo e o volume do instrumento. Com sinal fraco, aumente o Ganho de entrada.", "Em Configurações, Áudio, selecione a entrada e observe o medidor.", "Violão e voz usam o microfone.", "No Noise Gate, reduza o Limite: valores altos cortam notas fracas."] },
        { titulo: "Latência alta", vai: "ajustes:desempenho", botao: "Abrir Desempenho", passos: ["Em Configurações, Desempenho, selecione o driver Baixa latência ou Exclusivo.", "Selecione um buffer menor.", "Use fone com fio. Conexões Bluetooth adicionam latência."] },
        { titulo: "Estalos ou falhas no áudio", vai: "ajustes:desempenho", botao: "Abrir Desempenho", passos: ["Em Configurações, Desempenho, observe Uso da CPU e Falhas de áudio.", "Selecione um buffer maior.", "Feche programas com alto uso da CPU."] },
        { titulo: "Gravação fora do tempo", abre: "sincronia", botao: "Abrir Compensação", passos: ["Aproxime o fone do captador ou do microfone e selecione Calibrar.", "Se necessário, ajuste o valor em passos de 1 ms."] },
        { titulo: "Microfonia na voz", vai: "voz", botao: "Abrir Voz", passos: ["Use fone de ouvido com a Monitoração ligada.", "Com caixas de som, desligue a Monitoração."] },
        { titulo: "Atalho global sem resposta", vai: "ajustes:atalhos", botao: "Abrir Atalhos", passos: ["Em Configurações, Atalhos, os atalhos em vermelho estão em uso por outro programa.", "Selecione o atalho e pressione outra combinação com Ctrl ou Alt."] }
      ]
    }
  },
  atalhos: {
    dica: "Atalhos globais funcionam com o PowerLoop em segundo plano.", dicaTecla: "Pressione a tecla. Esc cancela, Delete remove.", restaurar: "Restaurar padrão",
    grupos: { loop: "Loops", bateria: "Ritmo", pedais: "Pedais", predefinicoes: "Presets", voz: "Voz", geral: "Geral" },
    acoes: { rec: n => "Gravar faixa " + n, mudo: n => "Mudo da faixa " + n, desfazer: "Desfazer", pararTudo: "Reproduzir ou parar", metronomo: "Metrônomo", contagem: "Contagem", bateria: "Bateria", virada: "Virada", tap: "Tap tempo",
      som: n => "Preset " + n, mudoVoz: "Mudo da voz", instrumento: "Guitarra ou baixo", afinador: "Afinador", voltar: "Voltar", avancar: "Avançar", telaCheia: "Tela cheia" },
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
    "backup-em-andamento": "Backup em andamento",
    "backup-nao-exportou": "Não foi possível exportar o backup",
    "backup-muito-grande": "Os loops ultrapassam 4 GB, o limite do backup",
    "backup-invalido": "Arquivo de backup inválido",
    "backup-versao-nova": "Backup de uma versão mais recente do PowerLoop",
    "backup-sem-espaco": "Espaço insuficiente em disco",
    "backup-nao-restaurou": "Não foi possível restaurar o backup",
    "loop-nao-renomeou": "Não foi possível renomear o loop",
    "loop-nao-excluiu": "Não foi possível excluir o loop"
  },
  geral: { salvar: "Salvar", cancelar: "Cancelar", fechar: "Fechar", desfazer: "Desfazer", renomear: "Renomear", excluir: "Excluir", substituir: "Substituir", abrir: "Abrir", exportar: "Exportar", buscar: "Buscar", maisAcoes: "Mais ações" }
};
