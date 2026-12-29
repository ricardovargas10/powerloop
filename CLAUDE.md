# PowerLoop — regras do projeto

## Textos do produto: comunicação profissional (regra fixa do Ric)

Tudo o que aparece para quem usa o PowerLoop (botões, títulos, dicas, avisos, telas do launcher, notas de versão)
segue o padrão de software comercial de áudio (Ableton, Logic, Pro Tools, Steam). Nada descritivo nem literal.

- **Botões e ações: o termo do ofício, em 1 ou 2 palavras.** "Aparar", "Dividir", "Restaurar", "Gravar", "Afinar".
  Nunca a frase que descreve o que acontece ("Remover trecho", "Tirar o pedaço do meio", "Ajustar onde começa").
- **Rótulos e leituras: substantivos curtos.** "Início · Fim · Duração", nunca "Começo… Fica…".
- **Dicas (tooltip): uma linha, só quando o nome não basta.** Nada de explicar o óbvio nem contar como funciona por dentro.
- **Avisos: o fato, sem conversa.** "Não foi possível salvar o loop", nunca "Ops, deu ruim ao salvar".
- **Notas de versão:** seções Novo / Alterado / Corrigido / Removido ("Alterado", nunca "Mudado"); frases curtas
  e objetivas, sem tutorial.
- **Termos que o Ric usa são os nomes oficiais** (Release, Pre-release, Aparar…). Não traduzir nem "simplificar".
- Pedais com nome simples em português, sem marca nem nome registrado; "Wah wah".
- Antes de publicar, reler cada texto novo e perguntar: "um app profissional escreveria assim?"

## Aparência (aprovada pelo Ric em 23/12/2026)

- Desenho de referência: https://claude.ai/artifact/53GA593N3gK9z6rgYuw4JE. A interface é limpa em todas as páginas, com
  o amplificador, os loops, a bateria e a voz. **Somente os pedais** têm aparência de equipamento real: pintura com textura, parafusos,
  jaques, botões e pisante. O pedal é o mesmo componente em todo lugar (`componentes/pedal.js`: grande no Timbre, miniatura na cadeia e no Palco).
- Letra Geist (licença OFL, em `assets/`), sem mudar o espaçamento entre letras. Nada em maiúsculas por CSS. Texto nunca abaixo de 12 px.
- Ícones: todos em `componentes/icones.js`, desenhados aqui, em traço de 1,7 na grade de 24. Botão com situação troca o ícone junto (`trocarIcone`): tocar e pausar,
  volume e mudo. Botão só com ícone leva `aria-label` e `title`. O botão de parar usa o ícone de pausa, nunca um quadrado (pedido do Ric, 25/12/2026).
- Toque: todo controle responde em pelo menos 40 px, mesmo quando é desenhado menor (`--alem`, em `pecas.css`). Arrastar é sempre com `arrastavel` (`componentes/arrastar.js`).
  Cor ao passar o mouse só dentro de `@media (hover: hover)`.
- Contraste: chave, trilho e passo vazio usam `--controle` (3 para 1 com os painéis). Botão giratório: arrastar, roda, Shift para ajuste fino, clique duplo restaura e o número
  pode ser digitado, sempre pelo `botao-giratorio.js`.
- Ação que apaga ou restaura tem Desfazer no aviso (`avisar(texto, desfazer)`). Volume e nível sempre com o número ao lado.
- Nada quebra de 360 × 640 a 2560 × 1440, deitado ou em pé: os tamanhos do `testar.py` são conferidos em todas as páginas.

## Menu lateral (regra fixa do Ric)

- Botão hambúrguer liga e desliga: um clique abre, o menu **fica aberto** ao lado da página, e outro clique no mesmo botão fecha. Nunca cobre a página, nunca fecha sozinho
  e o botão não sai do lugar.

## Abertura, Pedais e Biblioteca (0.6, regra do Ric)

- **Palco:** um assunto por vez, na ordem de uso: preset, pedais, gravar. Antes da primeira gravação, um botão de gravar na página e um no transporte. Nada novo entra
  no Palco sem outra coisa sair.
- **Pedais:** `estado/colecao.js` diz de qual pacote é cada pedal e se está ativo; `ativarPedal` e `ativarPacote`, em `estado/plugins.js`, mudam. Desativado, o pedal sai da
  cadeia, da lista Adicionar pedal e dos atalhos, e continua instalado.
- **Nada sem nome (Ric, 29/12/2026):** nenhuma lista mostra gravação sem um nome dado pela pessoa. Novo loop, Fechar loop, Abrir e o X da janela pedem o nome antes
  (`antesDeFechar`, em `estado/salvos.js`); Não salvar manda a cópia de segurança para a Lixeira. Se o programa cair, a gravação volta aberta, por salvar.
- **Timbre:** a cadeia só tem pedais. O amplificador abre pelo botão Amplificador, nunca na fila.
- **Biblioteca:** só entra o que a pessoa salvou com nome.
- **Menu:** Palco; Timbre, Pedais, Presets; Loops, Ritmo, Voz; Estúdio, Biblioteca.

## Janelas flutuantes (regra fixa do Ric)

- Toda janela flutuante (afinador, compensação de gravação e as próximas) abre **no centro da tela**, na horizontal e na vertical.
  Nunca presa no topo. Usar a classe `.modal`, sem mudar a posição dela.

## Reaproveitar, nunca recriar (regra fixa do Ric)

Cada peça existe em um lugar só e é posicionada onde for preciso. Mudou ali, muda em todas as telas. As camadas da pasta `ui/`:

- `estado/`: o valor de tudo, a conversa com o motor e o que é salvo. Nenhum valor mora na tela.
  Pedal novo = uma entrada em `PEDAIS` (`parametros.js`), as cores dele em `cores.css` e o som no motor.
- `componentes/`: cada peça é uma função que devolve `{ el, remover }`. Lê do estado e pede mudanças ao estado.
  Sem `id` no HTML (usar `data-e="nome"`): a mesma peça pode aparecer duas vezes. Todo componente novo entra no teste de dois lugares.
- `telas/`: `principal.js` é a estrutura (menu, barra superior, página, transporte) e `paginas.js` diz quais componentes aparecem
  em cada página. Página nova = uma entrada em `PAGINAS`, o nome em `textos.js` e o ícone em `icones.js`. Trocar de página é `ir()`, em `estado/navegacao.js`.
- `aparencia/`: cores (`cores.css`), letras e medidas (`medidas.css`), a estrutura e as páginas (`estrutura.css`, `paginas.css`), um `.css` por componente e todos os textos (`textos.js`).
  Nenhuma cor fora do `cores.css`. O programa (C++) manda códigos; o texto fica no `textos.js`.
- Preset = só os pedais, o amplificador e o instrumento (Ric, 25/12/2026). Bateria, andamento e voz ficam fora dele e vão para o Setup (0.5). Trocar de preset nunca mexe neles.
  Os de fábrica ficam em `estado/presets-de-fabrica.js`: som novo passa por `PowerLoop.exe --teste-presets <pasta>`, com até 1 dB de diferença do Limpo.
- Bateria e metrônomo seguem o compasso do loop e recomeçam no 1 a cada volta. O loop nunca é cortado nem arredondado: a Duração em compassos só decide quando a primeira gravação encerra.
- Plugins (0.5.1): `plugins/*.json`, um arquivo por pacote ou pedal avulso, e o `catalogo.json` (`python plugins/montar.py`). O app lê do GitHub, na main, só quando a pessoa abre a página ou clica em Baixar.
  O pedal é uma receita (`Source/motor/pedais/Receita.h`): só texto, nenhum código baixado. Nome de pacote, pedal e preset nunca tem banda, artista, música nem marca.
- O que é salvo mantém o formato antigo: a Release e a Pre-release usam a mesma pasta. Campo novo entra sem mudar os que existem.
- Dois arquivos em `ui/` nunca têm o mesmo nome (a tela embutida é achada pelo nome).

O motor (`Source/motor/`) segue a mesma ideia: um arquivo por pedal em `pedais/`, com o som e o ajuste dos botões. A ordem dos
pedais fica no `Corrente.h`. O motor não sabe nada da tela.

## Testes

- `python testes/testar.py` antes de publicar (o `publicar.py` roda sozinho e para se algo falhar).
- **Teste nunca aparece na tela (Ric, 29/12/2026):** tudo o que abre janela roda em uma área de trabalho separada, por `testes/escondido.py` (o `testar.py` já usa). Programa avulso: `python testes/escondido.py <comando>`.
  Lá o Windows não aceita teclas simuladas: o teste do atalho global confere só o registro.
- `node testes/launcher.mjs` testa o launcher; o `publicar.py --launcher` roda sozinho. O launcher usa as cores, a letra, os botões e os ícones de `ui/`.
- Mudança visual ou de som feita de propósito: conferir e gravar a referência nova com `--aceitar`.

## Versões

- Partes da versão: 0.2.1, 0.2.2…; a Release se chama pelo número do meio (0.2).
- Correções e ajustes pequenos: 0.2.8-1, 0.2.8-2… (`POWERLOOP_TESTE` no CMakeLists.txt). Vêm depois da 0.2.8 e antes da 0.2.9.
- O launcher tem versão própria (`POWERLOOP_LAUNCHER_VERSAO`, texto em `launcher/CHANGELOG.md`): sobe só quando ele muda.
  Sai por `python publicar.py --launcher`, na tag `launcher-vX.Y.Z`, e é sempre a "Latest" do GitHub. As versões do app, nunca.
- Nada no app instala, atualiza ou abre sozinho: tudo depende do clique do Ric. Exceção: a primeira instalação num PC
  sem versão nenhuma, e o launcher se atualizando.
