# Histórico de versões

Todas as mudanças do PowerLoop ficam anotadas aqui.

O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/) e as versões seguem o
[Semantic Versioning](https://semver.org/lang/pt-BR/) (MAJOR.MINOR.PATCH):

- **PATCH** (0.1.0 → 0.1.1): só correção de problema.
- **MINOR** (0.1.0 → 0.2.0): coisa nova (pedal, função, tela).
- **MAJOR** (0.x → 1.0.0): quando o PowerLoop estiver pronto e estável pras lives. Enquanto começar com 0, tudo ainda pode mudar.
- **Teste**: versões com `-beta.1`, `-beta.2`... (ex.: 0.2.0-beta.1) saem como "pre-release" no GitHub e só aparecem no launcher em "Teste (beta)".

## [Ainda não lançado]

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

### Mudado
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

### Mudado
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

[Ainda não lançado]: https://github.com/ricardovargas10/powerloop/compare/v0.2.1...HEAD
[0.2.1]: https://github.com/ricardovargas10/powerloop/compare/v0.1.2...v0.2.1
[0.1.2]: https://github.com/ricardovargas10/powerloop/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/ricardovargas10/powerloop/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/ricardovargas10/powerloop/releases/tag/v0.1.0
