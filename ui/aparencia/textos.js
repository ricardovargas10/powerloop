// Os textos do app. Mudar uma frase é mudar aqui.
// Os nomes dos pedais e dos botões ficam na lista de parâmetros (estado/parametros.js).
export const T = {
  loop: {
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
  corte: {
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
    nenhuma: "Nenhuma ainda", listaVazia: "Nenhuma pré-definição salva. Monte o som e salve-o abaixo.", semNome: n => "Som " + n,
    salva: nome => `"${nome}" salva`, atualizada: nome => `"${nome}" atualizada`, excluida: nome => `"${nome}" excluída`,
    trocar: nome => `Trocar "${nome}" pelo som atual?`, excluir: nome => `Excluir "${nome}"?`,
    emUso: "em uso · ", atalho: tecla => `atalho ${tecla}`, semAtalho: "sem atalho"
  },
  loops: {
    vazio: "Nenhum loop salvo ainda.", pasta: p => "Ficam em " + p, faixas: n => `${n} ${n === 1 ? "faixa gravada" : "faixas gravadas"}`, abertoAgora: " · aberto agora",
    abrir: "As faixas atuais serão fechadas. Deseja abrir este loop?", trocar: nome => `Trocar "${nome}" pelas faixas de agora?`,
    excluir: nome => `Excluir "${nome}"? O loop será movido para a Lixeira.`
  },
  gravadas: { vazio: "Nenhuma faixa gravada nos loops salvos", adicionar: "Adicionar" },
  atalhos: {
    grupos: { loop: "Loop station", bateria: "Bateria", pedais: "Pedais", predefinicoes: "Pré-definições", voz: "Voz", geral: "Geral" },
    acoes: { rec: n => "Rec · faixa " + n, mudo: n => "Mudo · faixa " + n, desfazer: "Desfazer", pararTudo: "Tocar / parar faixas", metronomo: "Metrônomo", bateria: "Play / stop", virada: "Virada", tap: "Tap tempo",
      som: n => "Pré-definição " + n, mudoVoz: "Mudo", instrumento: "Guitarra / Baixo", afinador: "Afinador", telaCheia: "Tela cheia" },
    colunas: ["Ação", "Atalho", "Global"], pressione: "Pressione…", nenhum: "—", emUso: "Em uso por outro programa",
    exigeModificador: "Atalhos globais exigem Ctrl ou Alt", removido: (tecla, acao) => `${tecla} removido de "${acao}"`, restaurados: "Atalhos padrão restaurados"
  },
  aparelhos: {
    automatico: "Automático", nenhuma: "Nenhuma", nenhum: "Nenhum", conecte: "Conecte a guitarra", semMicrofone: "Sem microfone", desligada: "Desligada",
    igualAoWindows: "Igual ao Windows", saida: "Saída", saidaWindows: "Saída · igual ao Windows",
    modos: {
      "Windows Audio": ["Normal", "Maior compatibilidade, com mais latência"],
      "Windows Audio (Low Latency Mode)": ["Baixa latência", "Os demais sons do computador continuam funcionando"],
      "Windows Audio (Exclusive Mode)": ["Exclusivo", "Menor latência. Os demais sons do computador ficam indisponíveis nesta saída enquanto o PowerLoop estiver aberto"],
      "ASIO": ["ASIO", "Para interface de áudio ou driver ASIO"]
    },
    grupoModo: "Modo do áudio", grupoBuffer: "Tamanho do buffer", padrao: "Padrão", menorAtraso: "Menor atraso",
    amostras: (n, fixo) => n + " amostras" + (fixo ? " · tamanho fixo neste modo" : ""),
    dicaBuffer: "Buffers menores reduzem a latência. Se o som falhar, escolha um tamanho maior.",
    semSom: "Sem som", guitarraDesligada: "Guitarra desligada", plugue: "Plugue a guitarra"
  },
  afinador: {
    titulo: "Afinador", mudo: "O som do instrumento fica mudo enquanto o afinador estiver aberto.",
    tocar: "Toque uma corda", afinado: "Afinado", abaixo: "Abaixo do tom", acima: "Acima do tom",
    cordas: ["Guitarra · afinação padrão: E2 A2 D3 G3 B3 E4", "Baixo · afinação padrão: E1 A1 D2 G2", "Violão (microfone) · afinação padrão: E2 A2 D3 G3 B3 E4"]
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
  geral: { sim: "Sim", nao: "Não", salvar: "Salvar", cancelar: "Cancelar", fechar: "Fechar" }
};
