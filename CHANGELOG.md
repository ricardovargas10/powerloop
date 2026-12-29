# Histórico de versões

Todas as mudanças do PowerLoop ficam anotadas aqui.

O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/) e os números seguem o
[Semantic Versioning](https://semver.org/lang/pt-BR/) (MAJOR.MINOR.PATCH):

- **Versão principal** (0.2, 0.3…): cada uma tem um objetivo. Quando o objetivo é concluído, ela sai como **Release**,
  com as novidades de todas as partes reunidas.
- **Partes** (0.2.1, 0.2.2…): as etapas até o objetivo. Saem como **Pre-release** e só aparecem para quem escolheu
  Pre-release no launcher.
- **1.0**: quando o PowerLoop estiver completo. Enquanto começar com 0, tudo ainda pode mudar.

## [Ainda não lançado]

## [0.6.2] - 2026-12-29

### Novo
- **Faixa de voz** na página Loops: grava o microfone com os efeitos da página Voz. No Palco, as faixas de voz aparecem depois da primeira gravação.
- **Fechar loop**: mostra os loops salvos para abrir outro ou começar um novo.
- **Nome antes de fechar o PowerLoop**: com gravações não salvas, a janela Salvar loop abre antes de encerrar.
- **Aviso de microfone** ausente ou em mudo ao gravar voz ou violão.

### Alterado
- **Timbre**: a cadeia mostra somente os pedais. O amplificador abre pelo botão Amplificador.
- **Reverb da voz** como opção, Desativado ou Ativado, ao lado de Harmonia e Efeito de voz.
- **Gravação não salva** após uma interrupção: volta aberta na próxima vez, pronta para receber um nome.

### Removido
- **Recuperar gravação** na página Loops. Nenhuma gravação fica na lista sem nome.

## [0.6.1] - 2026-12-25

### Novo
- **Página Pedais**: todos os pedais instalados, separados por pacote, com busca.
- **Ativar e desativar** pedais ou pacotes inteiros, sem remover do computador.
- **Recuperar gravação** na página Loops: a cópia automática da última sessão e da anterior.
- **Aviso de loop não salvo** no Palco e na página Loops.

### Alterado
- **Palco** reorganizado: presets, pedais em uso e gravação, nesta ordem. As faixas aparecem conforme você grava.
- **Transporte** reduzido a Gravar e aos controles de ritmo até a primeira gravação.
- **Primeira abertura** com um preset carregado.
- **Menu** em nova ordem, com a Biblioteca no fim.
- **Catálogo** de pacotes e pedais avulsos dentro da página Pedais, no lugar de Plugins.
- **Salvar loop** em uma janela, com nome obrigatório. Presets também exigem nome.
- **Novo loop** e **Abrir** oferecem salvar as gravações atuais antes de continuar.
- **Salvar preset** e a latência aparecem na barra superior somente quando exigem atenção.

### Corrigido
- **Biblioteca** exibe somente os loops salvos por você.
- **Atalhos** de pedais não instalados não aparecem mais na lista.

## [0.5.2-1] - 2026-12-25

### Corrigido
- **Menu**: abre e fecha pelo mesmo botão, permanece aberto ao trocar de página e não cobre o conteúdo. O estado é mantido ao reabrir o programa.

## [0.5.2] - 2026-12-25

### Alterado
- **Enviar feedback** direto pelo programa, sem conta e sem navegador.

## [0.5.1] - 2026-12-25

### Novo
- **Plugins**: pacotes de pedais e pedais avulsos, para baixar e remover sem atualizar o programa.
- **Pacotes** Blues Elétrico, Funk Rock, Hard Rock 80, Thrash Metal e Clássicos, com pedais e presets próprios.
- **Pedais avulsos** Vibrato e Eco Reverso.
- **Voltar e Avançar** entre páginas, na barra superior, com Alt + setas e os botões laterais do mouse.
- **3 pedais**: Boost, Blues (overdrive leve) e Hard Rock (distorção aberta).
- **Reverb da voz** com chave própria, ligado de fábrica.
- **Microfone** na página Voz: dispositivo e ganho.
- **Enviar feedback**: relato de problemas e sugestões, no menu e na Ajuda.

### Alterado
- **Menu** recolhido, aberto pelo botão da barra superior. A página ocupa a janela inteira.
- **Configurações**: novo nome da página Ajustes.
- Presets de fábrica **Blues**, com overdrive leve, e **Solo**, com distorção aberta e sem delay. Presets editados não mudam.
- Voz de fábrica com reverb, sem harmonia e sem efeito.
- **Pedais base**: novas instalações recebem 14 pedais. Saturação, Distorção Solo, Flanger, Eco e Reverb de Mola passam para o pacote Clássicos. Quem já usa o PowerLoop mantém todos.

## [0.4.14] - 2026-12-25

### Novo
- **Duração** da primeira gravação: Livre, 1, 2, 4 ou 8 compassos, com encerramento automático.
- **Andamento do loop**: BPM calculado pela duração gravada, na página Ritmo.
- **Ganho de entrada** do instrumento, de −20 a 20 dB, em Ajustes e na configuração inicial.
- **Mudo** em cada faixa do Palco e **Contagem** no transporte, com atalho configurável.

### Alterado
- **Bateria** alinhada ao loop: recomeça no tempo 1 a cada volta. Sem loop em reprodução, segue o próprio andamento.
- **Palco** ajustado a telas de notebook, com 4 presets, 8 pedais e 4 faixas sem rolagem.
- Configuração inicial com as formas de conexão do instrumento.

### Corrigido
- Clique duplo do metrônomo na volta do loop quando a gravação termina logo depois do compasso.

## [0.4.13] - 2026-12-25

### Novo
- **8 presets de fábrica**: Limpo, Blues, Rock, Solo, Limpo com Chorus, Funk, Ambiente e Baixo, com volume nivelado. Em listas existentes, entram no final.
- **Indicação de preset alterado** na barra superior, no Palco e na página Presets.
- **Salvar preset** sem sair da página, com Substituir e Salvar como novo.
- **Desfazer** ao trocar de preset com alterações e ao substituir um preset.
- Preset em uso restaurado ao iniciar.

### Alterado
- **Conteúdo do preset**: pedais, amplificador e instrumento. Bateria, andamento e voz não mudam ao trocar de preset, inclusive nos presets já salvos.

## [0.4.12] - 2026-12-25

### Novo
- **Controles giratórios**: clique duplo restaura o valor de fábrica, a roda do mouse ajusta, Shift reduz o passo e o valor pode ser digitado.
- **Valor numérico** no Master e no volume das faixas.
- **Restaurar** na página Voz, com Desfazer.
- **Desfazer** ao excluir um preset.
- Indicação de latência baixa (até 10 ms), média (até 20 ms) ou alta.

### Alterado
- **Edição do loop**: indicação "Aplicado a todas as faixas", com o corte exibido também nas demais faixas gravadas.
- **Atalhos globais** de Gravar faixa 1 a 4: Ctrl+Shift+F1 a F4, no lugar de Ctrl+Alt+1 a 4. Atalhos personalizados não mudam.
- Setas com Shift nos controles giratórios: ajuste fino. PageUp e PageDown ajustam em passos de 10.
- Botões com nome próprio: Salvar preset, Salvar loop e Ver loop.
- Maior contraste em chaves, volumes e passos do sequenciador.
- **Timbre**: pedal inteiro visível em telas de notebook.
- Aviso ao gravar em uma faixa nova pelo transporte e ao excluir um loop, com o destino na Lixeira.
- Presets com nome repetido não são aceitos.

### Corrigido
- Atalhos globais de gravação em conflito com os símbolos ¹ ² ³ £ do teclado ABNT2.
- Teclado nas janelas: Tab permanece na janela aberta e, ao fechar, o foco retorna ao botão de origem.

## [0.4] - 2026-12-25

### Novo
- **Interface em páginas**: Palco, Timbre, Loops, Ritmo, Voz, Presets, Biblioteca e Ajustes, com transporte e barra superior em todas elas.
- **Palco**: presets, pedais e faixas do loop em botões grandes.
- **Pedaleira**: cadeia com os pedais escolhidos, na ordem do sinal, salva em cada preset.
- **8 pedais**: Saturação, Chorus, Eco, Reverb de Mola, Oitavas, Phaser, Flanger e Tremolo.
- **Presets** em cartões, com favoritos, filtros por instrumento, busca e arquivos .powerpreset.
- **Exportar** loops em WAV de 24 bits: loop completo ou um arquivo por faixa.
- **Transmissão** com seleção de conteúdo, nível de envio e medidor.
- **Calibrar**: medição do atraso entre a saída e a entrada, com correção da posição das gravações.
- **Última sessão**: gravação em andamento guardada automaticamente na Biblioteca.
- **Controle por toque** e layout adaptável a telas verticais e janelas estreitas.
- **Configuração inicial** em 3 etapas e página **Ajuda**, com guia e solução de problemas.
- **Backup** de presets, loops, atalhos e ajustes, com restauração.
- **Volume do metrônomo**, independente do preset.
- **Tamanho da interface** (80% a 150%), página inicial e Reduzir animações.
- **Setups**, **Estúdio** e **Músicas**: prévia das próximas versões, com a indicação "Em breve".

### Alterado
- Pré-definições passa a Presets, Chamada a Transmissão, Atraso a Latência e Volume geral a Master.
- Sinal em estéreo a partir do Chorus, inclusive na gravação das faixas.
- Limitador na saída e na Transmissão, com proteção nos picos.
- Transição suave em todos os controles de som.
- **Volume de fábrica** de Compressor, Fuzz, Distorção Solo e Distorção nivelado com o som sem pedais. Presets salvos não mudam.
- Afinador com a indicação da corda mais próxima.

### Corrigido
- Distorção na saída em volumes médios e altos.
- Estalos ao girar controles ou trocar de preset.
- Atalhos do teclado inativos com o afinador aberto.
- Substituição de um loop salvo: o loop anterior é preservado quando não é possível salvar o novo.

### Removido
- Janela do Menu. O conteúdo passa para Presets, Biblioteca e Ajustes.

## [0.4.11] - 2026-12-25

### Novo
- **Ícones** em Reproduzir, Parar, Metrônomo, Bateria, Afinador, Editar, Mudo, Monitoração, Exportar, Importar, Restaurar, Remover e zoom.
- Pedais de cada preset nos cartões do Palco.

### Alterado
- Ícones de Ritmo e Ajustes.
- **Mudo** da faixa ao lado do volume.
- **Adicionar pedal** em duas colunas, com indicação dos pedais que já estão na cadeia.
- Faixas no celular: Gravar ao lado do nome, com volume e edição em uma linha.
- Metrônomo e Bateria disponíveis no transporte em janelas menores.
- Títulos e blocos alinhados em todas as páginas.

### Corrigido
- Botões Restaurar e Remover sobre o pedal em janelas médias.

## [0.4.10] - 2026-12-25

### Alterado
- **Volume de fábrica** de Compressor, Fuzz, Distorção Solo e Distorção nivelado com o som sem pedais. Presets salvos não mudam.

### Corrigido
- Rolagem horizontal na página Loops durante a edição com zoom.
- Atalhos de teclado inativos após renomear uma faixa e selecionar a onda.

## [0.4.9] - 2026-12-25

### Novo
- **Oitavas**: oitava abaixo e acima, em notas e acordes.
- **Phaser**, com os modos Suave e Intenso.
- **Flanger**, com profundidade e intensidade.
- **Tremolo**, com os modos Suave e Cortado.

## [0.4.8] - 2026-12-25

### Alterado
- **Launcher 1.1**, com o novo visual e as notas de todas as versões.

### Corrigido
- Atalhos do navegador ativos na janela: recarregar, salvar página, zoom, voltar e ferramentas de desenvolvedor.

## [0.4.7] - 2026-12-25

### Novo
- **Controle por toque** em todas as páginas, com área de toque ampliada nos controles pequenos e nas alças de edição.

### Alterado
- Palco em monitor vertical: uma faixa por linha, com a onda na largura total.
- Palco em monitores grandes: cartões com altura limitada.
- Edição de loop em telas estreitas: controles de zoom agrupados.

### Corrigido
- Rolagem da página iniciada sobre a onda movia o marcador de tempo.
- Segundo toque durante um ajuste alterava o valor.
- Menu do navegador exibido ao clicar com o botão direito ou ao manter o toque.
- Zoom acidental com dois dedos ou toque duplo.

## [0.4.6] - 2026-12-24

### Novo
- **Configuração inicial** em 3 etapas: instrumento, saída e microfone, com indicação de sinal. Abre na primeira execução e pela Ajuda.
- Página **Ajuda**, com guia, solução de problemas e busca.
- **Backup** em Ajustes, Sobre: exportação e restauração de presets, loops, atalhos e ajustes.
- **Diagnóstico** em arquivo de texto, para o suporte.
- **Licenças** dos componentes de terceiros.

## [0.4.5] - 2026-12-24

### Novo
- **Transmissão** com seleção de conteúdo (Instrumento, Voz, Loops e bateria), nível de envio e medidor.
- **Teste de saída**, com som no lado esquerdo e no direito.
- **Uso da CPU** e **falhas de áudio** em Desempenho.
- **Página inicial**, **tamanho da interface** (80% a 150%) e **Reduzir animações** em Interface.
- **Restaurar volume ao iniciar**, em Áudio.
- Afinador com a indicação da corda mais próxima.

### Alterado
- Transmissão com chave para ligar e desligar. O último dispositivo permanece selecionado.
- Compensação de gravação exibida em Desempenho.

### Corrigido
- Metrônomo e contagem incluídos na Transmissão. Agora são reproduzidos somente no monitor.

## [0.4.4] - 2026-12-23

### Novo
- **Presets** em cartões, com os pedais de cada um, favoritos, filtros por instrumento e busca.
- **Importar e exportar presets**, em arquivos `.powerpreset`.
- **Biblioteca** com busca em loops e gravações.
- **Setups**, **Estúdio** e **Músicas**: prévia das próximas versões, com a indicação "Em breve".

### Alterado
- Ações de presets e loops reunidas em um menu: Substituir, Renomear, Mover, Exportar e Excluir.
- Presets e loops recebem identificação e data, em preparação para a sincronização entre computadores.

## [0.4.3] - 2026-12-23

### Novo
- **Exportar**, na página Loops: o loop completo em um arquivo WAV ou um arquivo por faixa, em 24 bits. Corte, trechos aparados e volumes são mantidos. A bateria e o metrônomo não são incluídos.
- **Volume do metrônomo**, na página Ritmo. O ajuste também vale para a contagem e não depende do preset.

## [0.4.2] - 2026-12-23

### Novo
- **Palco**: página inicial com presets, pedais e faixas do loop em botões grandes.
- **Pedaleira**: cadeia com os pedais escolhidos, na ordem do sinal. Adicionar, Remover e Restaurar em cada pedal. A cadeia fica salva nos presets.
- **Novo loop**, na página Loops. A gravação anterior permanece na Biblioteca, em Última sessão.
- Compasso e tempo no transporte, durante a gravação e a reprodução.
- Botões giratórios ajustáveis pelo teclado.

### Alterado
- Pedais com novo acabamento: pintura texturizada, cabos, botões e pisante.
- Loops, Ritmo, Voz e amplificador no novo desenho da interface.
- Faixas com menu de ações: Apagar gravação e Remover faixa.
- No telefone e em janelas estreitas, Voz fica no menu Mais.

## [0.4.1] - 2026-12-23

### Novo
- **Páginas**: Timbre, Loops, Ritmo, Voz, Presets, Biblioteca e Ajustes, em um menu lateral. Em janelas estreitas, o menu fica embaixo.
- **Transporte** em todas as páginas: Gravar, Reproduzir, Desfazer, posição, andamento, Metrônomo, Bateria e Master.
- **Barra superior** com o preset em uso, preset anterior e próximo, nível de entrada, instrumento, latência e afinador.
- **Ajustes** com Áudio, Transmissão, Desempenho, Atalhos, Interface e Sobre.

### Alterado
- Interface redesenhada, com letras maiores e a fonte incluída no programa.
- Textos revisados em todo o programa. Pré-definições passa a Presets, Chamada a Transmissão, Atraso a Latência e Volume geral a Master.
- Atalhos do teclado ativos em todas as páginas.

### Removido
- Janela do Menu. O conteúdo passa para Presets, Biblioteca e Ajustes.

## [0.3.9] - 2026-12-23

### Novo
- **Sincronia**: Calibrar mede o atraso real entre a saída e a entrada e corrige a posição das gravações. Ajuste manual em passos de 1 ms, separado para guitarra e microfone. No menu Atraso.
- **Última sessão**: gravação em andamento guardada automaticamente em Loops salvos, com a sessão anterior preservada.
- Interfaces de áudio USB reconhecidas como entrada da guitarra no modo Automático.

### Alterado
- Limitador na saída e na Chamada: som sem alteração abaixo de -1 dB e proteção nos picos. Volumes altos soam um pouco mais fortes.
- Transição suave em todos os controles de pedais, amplificador, voz e bateria.

### Corrigido
- Distorção na saída em volumes médios e altos.
- Estalos ao girar controles ou trocar de pré-definição.
- Recuperação automática do som em caso de valor inválido no processamento.

## [0.3.8] - 2026-12-23

### Novo
- **Registro de erros** local, em `%APPDATA%\PowerLoop\registro.txt`.

### Alterado
- Motor de som reorganizado: um arquivo por pedal, com amplificador, bateria, voz e Loop Station separados. Som idêntico ao da 0.3.1.

## [0.3.7] - 2026-12-23

### Novo
- **Versão vertical**: interface adaptável a telas verticais e a janelas a partir de 480 de largura.
- Janela reaberta no mesmo tamanho, na mesma posição e na mesma tela em que foi fechada.

### Corrigido
- Pré-definições em mais de uma linha quando não cabem na barra.
- Listas abertas sempre dentro da janela.

## [0.3.6] - 2026-12-23

### Alterado
- Loop Station, barra superior, menus e janelas convertidos em componentes. A tela principal passa a definir apenas a posição de cada um. Nenhuma mudança visual.

## [0.3.5] - 2026-12-23

### Alterado
- Pedais, Amplificador, Voz, Bateria e Afinador convertidos em componentes independentes, prontos para uso em mais de uma tela. Nenhuma mudança visual.

## [0.3.4] - 2026-12-23

### Alterado
- Cores, letras, medidas e textos do app reunidos em uma camada única de aparência. Nenhuma mudança visual.

## [0.3.3] - 2026-12-23

### Novo
- Volume geral restaurado ao abrir o app.
- Cópia de segurança automática de pré-definições, atalhos e ajustes a cada nova versão.

### Alterado
- Valores de pedais, amplificador, voz, bateria e loop centralizados, independentes da interface.

## [0.3.2] - 2026-12-23

### Corrigido
- Atalhos do teclado inativos enquanto o afinador está aberto.
- Substituição de um loop salvo: o loop anterior é preservado quando não é possível salvar o novo.

## [0.3.1] - 2026-12-23

### Novo
- **Saturação**: pedal de ganho com resposta à palhetada. Toque leve permanece limpo, toque forte satura.
- **Chorus**: modulação em estéreo, com os modos Chorus e Vibrato.
- **Eco**: tempo livre de 60 a 1250 ms, nos tipos Analógico, Modulado e Reverso.
- **Reverb de Mola**: ambiência de mola com ajuste de decaimento.
- Os quatro pedais no mapa de atalhos.

### Alterado
- Sinal em estéreo a partir do Chorus, inclusive na gravação das faixas.
- Pré-definições de versões anteriores mantêm os pedais novos desligados.

### Corrigido
- Barra de rolagem clara no menu.

## [0.2] - 2026-12-23

### Novo
- **Loop station em camadas**: a primeira gravação define o tamanho do loop e todas as faixas tocam juntas. Rec em uma faixa gravada soma uma camada.
- **Marcador de tempo** único, móvel, para todas as faixas.
- **Editor de corte**: início, fim e zoom. Aparar remove trechos do loop, com até 8 regiões restauráveis.
- **Faixas gravadas**: menu com as faixas de todos os loops salvos, para uso no loop atual.
- **Metrônomo** na saída de monitoração, com compasso e tempos no visor.
- **4 pedais**: Wah Wah, Compressor, Fuzz e Distorção Solo.
- **Afinador** para guitarra, baixo e violão.
- **Mapa de atalhos**: teclas para gravação, reprodução, pedais, bateria, voz e pré-definições, também em segundo plano.
- **Launcher**: atualização automática do launcher, instalação inicial e canais Release e Pre-release.

### Alterado
- Um botão por faixa: gravar, tocar e somar camada. O loop termina no momento em que o Rec é pressionado.
- Amplificador limpo com mais folga: Reverb, Delay e Compressor sem distorção.
- Compressor com efeito mais perceptível e Wah Wah sem perda nas notas agudas.
- Distortion desligado e volume inicial das faixas em 50.
- Launcher com nova tela de download e menu simplificado.
- Textos do app e do launcher revisados.

### Corrigido
- O launcher só abre o PowerLoop ao clicar em Abrir.
- O ruído da entrada não é gravado nem exibido em faixas sem som.

### Removido
- Play por faixa. Cada faixa tem Mudo, Volume e Apagar.

## [0.2.13] - 2026-12-23

### Alterado
- Menu centralizado na tela, com altura fixa em todas as abas.

## [0.2.12] - 2026-12-23

### Novo
- **Faixas gravadas**: menu com as faixas de todos os loops salvos. A faixa escolhida entra no loop atual.
- **Atalhos**: Metrônomo, Guitarra / Baixo e liga/desliga de cada pedal, também em segundo plano.

### Alterado
- **Aparar** remove o trecho do loop, em todas as faixas, e o restante é emendado. Antes, o trecho ficava em silêncio.
- Um novo trecho do Aparar surge no ponto clicado ou à direita do último trecho ajustado.
- Volume inicial das faixas em 50.

### Corrigido
- O ruído da entrada aparecia na onda como gravação em faixas sem som.
- Loops salvos com corte podiam estalar no início da volta ao serem reabertos.

## [0.2.11] - 2026-12-22

### Novo
- **Loop único**: a primeira gravação define o tamanho do loop. Todas as faixas têm o mesmo tamanho e tocam juntas.
- **Camadas**: Rec em uma faixa gravada soma uma camada, no ponto do loop em que foi tocada. A gravação que passa do fim do loop segue do início, em outra camada.
- **Início pelo som**: na primeira gravação, o loop começa na primeira nota.
- **Marcador único**: um marcador para todas as faixas. Arrastar move todas ao mesmo tempo.

### Alterado
- Um botão por faixa: gravar, tocar e somar camada.
- O loop termina no momento em que o Rec é pressionado, sem o atraso da placa de som.
- O silêncio é mantido em todas as faixas.
- Cortar ajusta o início e o fim do loop, em todas as faixas. Aparar silencia um trecho da faixa.
- Desfazer remove uma camada por vez.
- Contagem somente com o loop parado.
- Atalhos de Play por faixa substituídos por Mudo (Shift+1 a 9).

### Corrigido
- Loops salvos sem a faixa base abriam com as faixas fora do ponto em que foram gravadas.

### Removido
- Play por faixa.
- Faixas independentes.

## [0.2.10-3] - 2026-12-15

### Novo
- **Metrônomo**: clique em cada tempo, no andamento da bateria, com o primeiro tempo acentuado. Só na saída (fone): não entra na gravação. Acompanha o 1 de cada volta da base.
- **Compasso** no visor do Loop Station: número do compasso e os 4 tempos, durante a gravação e a reprodução.

### Removido
- Fechamento automático da base no compasso (0.2.10-2). A base volta a terminar no Rec final.

## [0.2.10-2] - 2026-12-15

### Novo
- **Base no compasso**: com a Contagem ligada e faixas sincronizadas, a base começa no 1 da contagem e fecha no compasso mais próximo do Rec final, pelo andamento (BPM). Rec antes do fim do compasso: a gravação segue até ele.

### Alterado
- Faixas sincronizadas à base gravam sem contagem, já no tempo da volta.

## [0.2.10-1] - 2026-12-15

### Corrigido
- Botão Cortar sem resposta em faixas tocando ou paradas: o clique era tratado como movimento do marcador de tempo.
- Faixa base: a volta vai do primeiro som até o Rec final. O silêncio do fim deixa de ser removido e passa a contar no tempo.

### Alterado
- Cortar e Aparar disponíveis na faixa base com faixas sincronizadas: silenciam o trecho, sem alterar a volta.

## [0.2.10] - 2026-12-15

### Novo
- **Faixas sincronizadas** (padrão): a primeira faixa gravada é a base e define a volta. As demais seguem o tempo dela, com duração de 1, 2, 3 ou mais voltas.
- O silêncio antes da entrada de uma faixa é mantido: ela entra sempre no mesmo ponto da volta.
- Play em uma faixa entra no ponto em que a volta está. "Tocar faixas" recomeça todas juntas.
- Marcador de tempo compartilhado: movê-lo leva todas as faixas sincronizadas para o mesmo ponto.
- Seletor **Faixas sincronizadas / Faixas independentes** no topo do Loop Station.
- Indicação **Base** no estado da faixa que define a volta.

### Alterado
- Nas faixas sincronizadas, Cortar e Aparar silenciam o trecho, sem alterar a duração.
- Corte da faixa base indisponível enquanto houver faixas sincronizadas a ela.

## [0.2.9-1] - 2026-12-15

### Novo
- **Marcador de tempo móvel**: clique na onda (ou arraste o marcador) para ouvir a partir daquele ponto. Com a faixa parada, o próximo Play começa dali.

### Alterado
- Zoom do editor de corte (botões e roda do mouse) acompanha o marcador de tempo. Marcador fora da tela: a vista vai até ele.
- No editor de corte, clique sem arrastar posiciona o marcador; arrastar continua navegando pela gravação.

### Corrigido
- Posição do marcador em faixas com regiões aparadas.

## [0.2.9] - 2026-12-15

### Novo
- **Atalhos globais**: funcionam com o PowerLoop em segundo plano (atrás do OBS ou de um jogo) e no Stream Deck, pela ação Atalho (Hotkey). Exigem Ctrl ou Alt.
- Padrões globais: Ctrl+Alt+1–4 (Rec), Ctrl+Alt+Shift+1–4 (Play), Ctrl+Alt+Espaço (tocar/parar faixas), Ctrl+Alt+Z (desfazer), Ctrl+Alt+B (bateria), Ctrl+Alt+M (mudo da voz), Ctrl+Alt+F1–F4 (pré-definições).
- Atalhos com Ctrl e Alt também dentro do PowerLoop.
- Ação Afinador no mapa de atalhos.

### Alterado
- **Mapa de atalhos** (Menu › Atalhos): colunas Atalho e Global, nomes das ações revisados. Atalho global em uso por outro programa aparece destacado.

## [0.2.8-2] - 2026-12-15

### Alterado
- **Afinador**: janela centralizada na tela.

## [0.2.8-1] - 2026-12-14

### Alterado
- **Aparar**: substitui "Remover trecho". Até 8 regiões por faixa, cada uma ajustável e restaurável individualmente (botão × ou tecla Delete). Regiões sobrepostas são unidas.
- Editor de corte: leitura passa a ser Início · Fim · Aparado · Duração.

## [0.2.8] - 2026-12-14

### Novo
- **Remover trecho do meio da faixa** (opcional): no editor de corte do loop station, o botão Remover trecho marca um pedaço no meio da gravação, ajustável pelas alças vermelhas. O trecho deixa de tocar e as duas partes se juntam com uma transição curta, sem estalo. A gravação original continua inteira: Restaurar trecho devolve o som completo. O trecho fica salvo junto com o loop.

## [0.2.7-1] - 2026-12-14

### Corrigido
- **Launcher**: ao terminar uma instalação ou atualização, o PowerLoop não abre mais sozinho. O launcher mostra que a versão foi instalada e o app só abre ao clicar em Abrir.

## [0.2.7] - 2026-12-14

### Alterado
- **Amplificador limpo**: mais folga. Palhetadas fortes continuam limpas, sem distorcer; só os pedais de distorção e os canais Crunch e Distorcido saturam. Com isso, Reverb, Delay e Compressor passam a soar limpos.
- **Distortion** vem desligado de fábrica.
- **Volume do som padrão**: deixa de passar do limite e saturar a saída.
- **Compressor**: efeito mais perceptível. Notas fracas sobem e as fortes mantêm o volume, então a sustentação fica evidente e o volume não cai ao ligar o pedal.
- **Wah wah**: o filtro passa a reforçar a faixa escolhida sem tirar o corpo do som, e as notas agudas não somem mais. Faixa do pedal ampliada até 2,6 kHz.
- **Launcher**: tamanhos revistos para proporções mais compactas (seletor, botão principal, textos, notícias e avisos).

## [0.2.6] - 2026-12-14

### Novo
- **Afinador**: botão Afinar na barra superior. Mostra a nota, a oitava, a frequência e o desvio em cents, com indicação de Afinado, Abaixo do tom ou Acima do tom. Funciona com guitarra, baixo (inclusive cordas graves, a partir de cerca de 25 Hz) e violão pelo microfone, conforme o instrumento selecionado.
- O som do instrumento fica mudo enquanto o afinador estiver aberto; a bateria e o loop continuam normalmente.

### Alterado
- **Abertura do launcher**: enquanto procura atualizações, o launcher exibe apenas um indicador de carregamento com "Procurando atualizações…", em vez de montar a tela aos poucos.

### Removido
- Indicador "Stream Deck · Em breve" da barra superior. A integração com o Stream Deck será feita pelo mapa de atalhos (versão 0.2.8).

## [0.2.5] - 2026-12-14

### Alterado
- **Textos do app revisados**: descrições, dicas, avisos e mensagens passam a seguir um tom profissional e consistente, com termos padronizados (por exemplo, latência, pré-definição e modificador de voz).
- Mensagens de erro de loops agora indicam claramente a ação que não pôde ser concluída.

## [0.2.4] - 2026-12-14

### Alterado
- **Nova tela de download no launcher**: exibe a operação em andamento (Baixando atualização, Instalando o PowerLoop ou Atualizando o launcher), o progresso em porcentagem, o volume baixado em relação ao total e o botão Cancelar.
- **Menu do launcher simplificado**: reúne apenas Verificar atualizações e Abrir pasta de instalação. O histórico completo de versões continua disponível em Ver tudo.

## [0.2.3] - 2026-12-14

### Corrigido
- **Release e Pre-release instalados lado a lado**: cada canal mantém a sua própria versão do PowerLoop. Ao trocar de canal, o launcher abre a versão correspondente, sem desinstalar a outra. Se o canal ainda não tiver uma versão no computador, o launcher oferece a instalação.
- Ao voltar do Pre-release para o Release, o launcher continuava abrindo a pre-release. Agora abre a versão Release.

## [0.2.2] - 2026-12-14

### Novo
- **Atualização automática do launcher**: novas versões do launcher passam a ser instaladas automaticamente. Quem usa o launcher da 0.2.1 ou anterior precisa baixá-lo manualmente uma única vez.
- **Instalação inicial**: na primeira execução, o launcher instala a versão mais recente do PowerLoop.
- **Canais Release e Pre-release**: o Release recebe apenas as versões completas (ex.: 0.3), com as novidades de todas as partes reunidas; o Pre-release recebe cada parte (0.3.1, 0.3.2…) antes do lançamento completo. No Pre-release, o launcher fica roxo.
- **Gerenciamento de versões**: apenas a versão em uso fica no computador; as anteriores são removidas após a atualização.
- **Atualizações opcionais**: o launcher avisa quando há uma versão nova, e atualizar fica a critério do usuário. Se uma mudança técnica exigir, poderá ser definida uma versão mínima, sempre com aviso e data informados com antecedência.
- **Registro de atividades** (`launcher.log`) na pasta de instalação, para suporte técnico.

### Corrigido
- A seleção de **Instrumento** (Guitarra, Baixo ou Violão) voltou à barra superior: vale imediatamente, mesmo sem gravar, e novas faixas já são criadas com ela. Em cada faixa, o instrumento continua definindo a gravação.
- As listas da barra superior se ajustam a telas menores, sem cortar o texto.

## [0.2.1] - 2026-12-14

### Novo (1º lote de pedais)
- **Wah Wah**: abre e fecha o som. "Automático" abre com a força da palhetada; "Parado" fica na posição escolhida. Botões: Posição, Abertura e Intensidade.
- **Compressor**: deixa o som limpo mais firme e com mais sustentação. Botões: Sustentação, Ataque e Nível.
- **Fuzz**: distorção grossa. Botões: Sustentação, Tom e Volume.
- **Distorção Solo**: pra riff e solo, com a chave "Solo" que realça o meio do som. Botões: Drive, Tom e Nível.
- Os pedais agora ficam em duas fileiras de 4, na ordem em que o som passa por eles. Os novos começam desligados.

## [0.1.2] - 2026-12-14

### Corrigido
- A voz não fazia nada: agora o microfone passa pelo PowerLoop de verdade, com limpeza, compressor, grave/médio/agudo, reverb, eco, volume, dobra, harmonia (agora com "Desligada") e os efeitos zoeira (rádio, megafone, robô, voz grossa, voz fina). Pedais "Efeitos" e "Mudo" (tecla M) funcionando.
- Botão Play fica verde enquanto a faixa toca.

### Alterado
- Cada faixa tem um botão de instrumento: Guitarra, Baixo, Violão ou Voz. Ele já ajusta o som (Baixo liga o modo baixo; Violão e Voz gravam o microfone). Saiu o Guitarra/Baixo da barra de cima.
- A saída abre igual à do Windows (fone ou caixa de som) e troca junto quando você troca no Windows. Dá pra fixar uma saída se quiser.
- Nova saída "Chamada": manda tudo, com a sua voz junto, pro Discord ou pra live (ex.: cabo do Voicemeeter).
- Listas de guitarra, microfone, saída e chamada mais simples: só o nome de cada aparelho.
- ✂ Cortar com zoom: a onda fica grande, ocupa a linha toda e tem régua de segundos. Roda do mouse aproxima, arrastar o fundo anda, e tem os botões −, + e Tudo.
- Pedal "Ouvir no fone" na voz (começa desligado, pra não microfonar com caixa de som).
- Violão pelo microfone com som natural (sem emular nada).

## [0.1.1] - 2026-12-12

### Corrigido
- O corte de cada faixa pelo tamanho do som não funcionava: agora o silêncio do começo e do fim sai sozinho e a faixa fica só com o que foi tocado.
- Pra ajustar o corte: o botão ✂ Cortar mostra a gravação inteira com duas alças amarelas (dá pra ouvir enquanto ajusta). "Automático" volta pro corte que o programa fez.
- Enquanto grava, a onda não fica mais andando nem esticando: cada pedaço fica parado no lugar.
- Barra de cima quebrando o texto do Stream Deck e do volume geral. O Stream Deck aparece como "Em breve" (ainda não existe; antes dizia "Conectado").
- Estalo no ponto em que a faixa recomeça.

### Alterado
- Nova ordem da tela: Loop station, Pedais, Amplificador e Voz, Bateria.
- Loops salvos guardam a gravação inteira e o corte, então dá pra ajustar de novo depois de abrir.

## [0.1.0] - 2026-12-12

Primeira versão.

### Adicionado
- Som da guitarra ligada direto no PC, com o menor atraso possível e escolha de entrada, saída e atraso no topo.
- Amp de guitarra limpo com caixa 2x12 (ou modo baixo, uma oitava abaixo), e alto-falantes que mexem com o som.
- Pedais: noise gate, distorção, delay (seguindo o tempo da bateria) e reverb.
- Bateria: só clique ou bateria completa, estilos, tap tempo e virada, com luz mostrando quando está tocando.
- Loop station: faixas ilimitadas, Rec e Play separados, cada faixa do tamanho do que foi tocado, contagem 1·2·3·4 opcional, desfazer, mudo e volume por faixa.
- Loops salvos: salvar, abrir, renomear e excluir (ficam em Documentos\PowerLoop\Loops).
- Pré-definições de som (F1 a F4) e o som atual guardado sozinho pra próxima vez.
- Atalhos do teclado editáveis, tela cheia (F11) e barra da janela escura.
- Launcher: mostra as versões, pergunta se quer atualizar, abre o PowerLoop e fecha sozinho.

[Ainda não lançado]: https://github.com/ricardovargas10/powerloop/compare/v0.2.10-3...HEAD
[0.2.10-3]: https://github.com/ricardovargas10/powerloop/compare/v0.2.10-2...v0.2.10-3
[0.2.10-2]: https://github.com/ricardovargas10/powerloop/compare/v0.2.10-1...v0.2.10-2
[0.2.10-1]: https://github.com/ricardovargas10/powerloop/compare/v0.2.10...v0.2.10-1
[0.2.10]: https://github.com/ricardovargas10/powerloop/compare/v0.2.9-1...v0.2.10
[0.2.9-1]: https://github.com/ricardovargas10/powerloop/compare/v0.2.9...v0.2.9-1
[0.2.9]: https://github.com/ricardovargas10/powerloop/compare/v0.2.8-2...v0.2.9
[0.2.8-2]: https://github.com/ricardovargas10/powerloop/compare/v0.2.8-1...v0.2.8-2
[0.2.8-1]: https://github.com/ricardovargas10/powerloop/compare/v0.2.8...v0.2.8-1
[0.2.8]: https://github.com/ricardovargas10/powerloop/compare/v0.2.7-1...v0.2.8
[0.2.7-1]: https://github.com/ricardovargas10/powerloop/compare/v0.2.7...v0.2.7-1
[0.2.7]: https://github.com/ricardovargas10/powerloop/compare/v0.2.6...v0.2.7
[0.2.6]: https://github.com/ricardovargas10/powerloop/compare/v0.2.5...v0.2.6
[0.2.5]: https://github.com/ricardovargas10/powerloop/compare/v0.2.4...v0.2.5
[0.2.4]: https://github.com/ricardovargas10/powerloop/compare/v0.2.3...v0.2.4
[0.2.3]: https://github.com/ricardovargas10/powerloop/compare/v0.2.2...v0.2.3
[0.2.2]: https://github.com/ricardovargas10/powerloop/compare/v0.2.1...v0.2.2
[0.2.1]: https://github.com/ricardovargas10/powerloop/compare/v0.1.2...v0.2.1
[0.1.2]: https://github.com/ricardovargas10/powerloop/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/ricardovargas10/powerloop/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/ricardovargas10/powerloop/releases/tag/v0.1.0
