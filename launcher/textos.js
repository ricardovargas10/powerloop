// Os textos do launcher. Mudar uma frase é mudar aqui.
const pacote = (versao, tamanho) => "PowerLoop " + versao + (tamanho ? ", " + tamanho : "");
const semConexao = codigo => codigo === "sem-conexao";

export const T = {
  slogan: "Timbre, loops e ritmo em um só programa.",
  opcoes: "Opções", fechar: "Fechar", cancelar: "Cancelar", maisTarde: "Mais tarde", tentarNovamente: "Tentar novamente", atualizar: "Atualizar",
  verificar: "Verificar atualizações", pasta: "Abrir pasta de instalação", launcher: v => "Launcher " + v,
  carregando: "Verificando atualizações", atualizandoLauncher: "Atualizando o launcher",
  canal: "Canal",
  canais: { estavel: ["Release", "Versão estável"], teste: ["Pre-release", "Acesso antecipado"] },
  botao: { abrir: "Abrir", abrindo: "Abrindo…", instalar: "Instalar", atualizar: "Atualizar" },
  instalada: v => v ? "Versão instalada: " + v : "Nenhuma versão instalada",
  progresso: { instalacao: "Instalação", atualizacao: "Atualização", preparando: "Preparando o download", andamento: (feito, total) => feito + (total ? " de " + total : "") },
  novidades: v => "Novidades da " + v, todas: "Todas as versões", semNotas: "Sem notas nesta versão", nenhumaVersao: "Nenhuma versão publicada", emUso: "Instalada",
  // aviso acima do canal: [título, detalhe]
  avisos: {
    disponivel: d => ["Atualização disponível", pacote(d.nova, d.tamanho)],
    canalVazio: d => [`Canal ${d.canal} não instalado`, pacote(d.nova, d.tamanho) + ". A versão do outro canal será mantida."],
    obrigatorio: d => ["Atualização obrigatória", `A versão ${d.atual} não é mais compatível. Nova versão: ${d.nova}.`],
    prazo: d => ["Atualização recomendada", `A versão ${d.atual} deixa de funcionar em ${d.data}. Nova versão: ${d.nova}.`],
    instalado: d => ["Instalação concluída", pacote(d.versao)],
    launcherAtualizado: d => ["Launcher atualizado", "Versão " + d.launcher],
    semInstalacao: d => [semConexao(d.codigo) ? "Sem conexão" : "Servidor indisponível", semConexao(d.codigo) ? "A primeira instalação requer conexão com a internet." : d.erro],
    semVerificar: d => ["Não foi possível verificar atualizações", d.erro],
    falhaInstalar: d => ["Falha na instalação", d.erro],
    falhaAbrir: d => ["Falha ao abrir", d.erro]
  },
  // códigos que o programa (C++) manda
  erros: {
    "sem-conexao": () => "Verifique a conexão com a internet.",
    "nao-encontrado": () => "Servidor de atualizações indisponível.",
    "limite": () => "Limite de consultas atingido. Tente novamente em alguns minutos.",
    "servidor": e => "Erro do servidor" + (e.status ? ": " + e.status : "") + ".",
    "abrir-falhou": e => "Não foi possível abrir o PowerLoop" + (e.tag ? " " + e.tag.replace(/^v/, "") : "") + ".",
    "download-nao-iniciou": () => "Não foi possível iniciar o download.",
    "download-interrompido": () => "Download interrompido. Verifique a conexão com a internet.",
    "arquivo-invalido": () => "O arquivo baixado está incompleto ou corrompido.",
    outro: () => "Tente novamente em alguns instantes."
  }
};
export const textoDoErro = e => (T.erros[e && e.codigo] || T.erros.outro)(e || {});
