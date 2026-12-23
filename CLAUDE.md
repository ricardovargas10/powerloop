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

## Janelas flutuantes (regra fixa do Ric)

- Toda janela flutuante (afinador, menu de loops e as próximas) abre **no centro da tela**, na horizontal e na vertical.
  Nunca presa no topo. Usar a classe `.modal`, sem mudar a posição dela.

## Versões

- Partes da versão: 0.2.1, 0.2.2…; a Release se chama pelo número do meio (0.2).
- Correções e ajustes pequenos: 0.2.8-1, 0.2.8-2… (`POWERLOOP_TESTE` no CMakeLists.txt). Vêm depois da 0.2.8 e antes da 0.2.9.
- O launcher tem versão própria (`POWERLOOP_LAUNCHER_VERSAO`, texto em `launcher/CHANGELOG.md`): sobe só quando ele muda.
  Sai por `python publicar.py --launcher`, na tag `launcher-vX.Y.Z`, e é sempre a "Latest" do GitHub. As versões do app, nunca.
- Nada no app instala, atualiza ou abre sozinho: tudo depende do clique do Ric. Exceção: a primeira instalação num PC
  sem versão nenhuma, e o launcher se atualizando.
