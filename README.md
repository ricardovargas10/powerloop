# PowerLoop

Pedaleira de guitarra para as lives do Ric: amp, pedais, bateria, loop station e voz, num programa só para Windows.
A guitarra entra direto no PC (sem interface de áudio) e o som pode ser capturado no OBS.

![PowerLoop](assets/icone-256.png)

## Como instalar

1. Baixe o [PowerLoop Launcher](https://github.com/ricardovargas10/powerloop/releases/latest/download/PowerLoop-Launcher.zip), extraia o `.zip` e abra o `PowerLoop Launcher.exe`.
2. Ele se instala e cria o atalho **PowerLoop** na área de trabalho e no menu Iniciar. Daqui pra frente, abra sempre por esse atalho.
3. Escolha o canal no launcher: **Release** (versão estável) ou **Pre-release** (acesso antecipado às novidades). Os dois podem ficar instalados ao mesmo tempo.
4. O launcher se atualiza sozinho. O PowerLoop só é atualizado quando você confirma.

## Versões

As versões seguem o [Semantic Versioning](https://semver.org/lang/pt-BR/) (MAJOR.MINOR.PATCH) e cada mudança fica no [CHANGELOG.md](CHANGELOG.md).
Correção sobe o último número (0.1.1), coisa nova sobe o do meio (0.2.0) e a 1.0.0 sai quando estiver pronto pras lives.

## O que tem

- **Amp e pedais**: noise gate, distorção, delay, reverb e amp limpo com caixa 2x12 (ou modo baixo, uma oitava abaixo).
- **Bateria**: só clique ou bateria completa, estilos, tap tempo e virada. Liga e desliga sozinha, sem depender do loop.
- **Loop station**: faixas ilimitadas em um loop único, gravação em camadas, marcador para todas as faixas, desfazer, salvar e abrir loops.
- **Pré-definições de som**: salve o som montado e troque com F1–F4. O som atual volta sozinho quando o programa abre.
- **Atalhos do teclado** editáveis no Menu, e tela cheia (F11).

## Para quem for mexer no código

Precisa de Visual Studio Build Tools 2022 (C++) e CMake.

```powershell
git clone --recurse-submodules https://github.com/ricardovargas10/powerloop
cd powerloop
powershell -ExecutionPolicy Bypass -File preparar.ps1
```

- `Source/`: o programa (C++ / JUCE). `motor/` é o som: um arquivo por pedal, `Corrente.h` com a ordem deles, `loop/`, voz e afinador. `testes/` são os testes internos (`PowerLoop.exe --teste-som <pasta>`).
- `ui/`: a tela. `estado/` guarda os valores e fala com o motor, `componentes/` são as peças, `telas/` dizem quais peças aparecem e `aparencia/` tem as cores, as medidas e os textos.
- `launcher/`: o launcher (confere as versões publicadas em Releases).
- `testes/testar.py`: testes de som, loop, arquivos salvos e tela (precisa do Python com Pillow e do Edge). O `publicar.py` roda antes de publicar.
- `empacotar.ps1`: gera os `.zip` de uma versão nova para subir em Releases (a tag é `v` + a versão do `CMakeLists.txt`).
- Nova versão: mude a versão no `CMakeLists.txt`, anote no `CHANGELOG.md`, rode o `empacotar.ps1`, crie a tag e a Release com os dois `.zip` e o texto do CHANGELOG.
