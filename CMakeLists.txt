cmake_minimum_required(VERSION 3.22)
# Versão no padrão SemVer (semver.org): MAJOR.MINOR.PATCH
#   PATCH (0.1.1): só correção  ·  MINOR (0.2.0): coisa nova  ·  MAJOR (1.0.0): versão pronta/estável pras lives
#   Correção: preencha POWERLOOP_TESTE com o número da correção (ex.: "1" vira 0.2.7-1, que vem depois da 0.2.7)
project(PowerLoop VERSION 0.4.14 LANGUAGES C CXX)
set(POWERLOOP_TESTE "")
# Launcher: versão própria, separada da do app. Suba só quando o launcher mudar (correção = último número, novidade = o do meio).
# Sempre acima de 0.x: os launchers até a 0.2.1 usavam o número do app e não podem ficar por cima deste.
set(POWERLOOP_LAUNCHER_VERSAO 1.1.0)
# Número interno que os launchers comparam (1.2.3 = 10203). Sai da versão acima: não editar.
string(REPLACE "." ";" LV "${POWERLOOP_LAUNCHER_VERSAO}")
list(GET LV 0 LV_A)
list(GET LV 1 LV_B)
list(GET LV 2 LV_C)
math(EXPR POWERLOOP_LAUNCHER_GERACAO "${LV_A} * 10000 + ${LV_B} * 100 + ${LV_C}")
if(POWERLOOP_TESTE)
    set(POWERLOOP_VERSAO "${PROJECT_VERSION}-${POWERLOOP_TESTE}")
else()
    set(POWERLOOP_VERSAO "${PROJECT_VERSION}")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pacote do WebView2 (a tela do app) fica em libs\Microsoft.Web.WebView2.*
set(JUCE_WEBVIEW2_PACKAGE_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/libs" CACHE PATH "" FORCE)

add_subdirectory(libs/JUCE)

juce_add_gui_app(PowerLoop
    PRODUCT_NAME "PowerLoop"
    COMPANY_NAME "Ric"
    VERSION ${PROJECT_VERSION}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/icone.png"
    NEEDS_WEBVIEW2 TRUE)

juce_generate_juce_header(PowerLoop)

target_sources(PowerLoop PRIVATE
    Source/Main.cpp
    Source/motor/AudioEngine.cpp
    Source/motor/loop/LoopArquivos.cpp
    Source/motor/loop/LoopExportar.cpp
    Source/motor/loop/LoopTela.cpp
    Source/Janela.cpp)

# A tela vai embutida no programa (e, enquanto a pasta ui existir, é lida de lá)
file(GLOB_RECURSE POWERLOOP_UI CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ui/*)
# Geist (licença OFL, em geist-licenca.txt): a letra acompanha o programa em qualquer computador
juce_add_binary_data(PowerLoopUI SOURCES ${POWERLOOP_UI} assets/icone-256.png assets/geist.woff2 assets/geist-licenca.txt assets/licencas.json)

target_compile_definitions(PowerLoop PRIVATE
    JUCE_WEB_BROWSER=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_USE_CURL=0
    JUCE_ASIO=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:PowerLoop,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:PowerLoop,JUCE_VERSION>"
    PEDALEIRA_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/ui"
    POWERLOOP_REPO="ricardovargas10/powerloop"
    POWERLOOP_VERSAO="${POWERLOOP_VERSAO}"
    POWERLOOP_FONTE="${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    target_compile_options(PowerLoop PRIVATE /utf-8)
    # símbolos em um .pdb à parte (o .exe continua igual): traduzem os endereços do registro de erros
    target_compile_options(PowerLoop PRIVATE $<$<CONFIG:Release>:/Zi>)
    target_link_options(PowerLoop PRIVATE $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%_PDB%>)
endif()

target_link_libraries(PowerLoop
    PRIVATE
        PowerLoopUI
        juce::juce_gui_extra
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------- Launcher: confere as versões no GitHub, instala e abre o PowerLoop ----------
juce_add_gui_app(PowerLoopLauncher
    PRODUCT_NAME "PowerLoop Launcher"
    COMPANY_NAME "Ric"
    VERSION ${POWERLOOP_LAUNCHER_VERSAO}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/icone.png"
    NEEDS_WEBVIEW2 TRUE)

juce_generate_juce_header(PowerLoopLauncher)

target_sources(PowerLoopLauncher PRIVATE
    launcher/Launcher.cpp
    Source/Janela.cpp)

juce_add_binary_data(PowerLoopLauncherUI HEADER_NAME LauncherData.h NAMESPACE LauncherData
    SOURCES launcher/index.html launcher/launcher.css launcher/textos.js launcher/versoes.js launcher/estado.js launcher/tela.js
            # do PowerLoop, sem cópia: as cores, a letra, os botões, as listas, os ícones e o bloqueio do que é do navegador
            ui/aparencia/cores.css ui/aparencia/medidas.css ui/aparencia/base.css ui/aparencia/pecas.css ui/componentes/icones.js ui/estado/navegador.js assets/geist.woff2)

target_compile_definitions(PowerLoopLauncher PRIVATE
    JUCE_WEB_BROWSER=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:PowerLoopLauncher,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:PowerLoopLauncher,JUCE_VERSION>"
    POWERLOOP_REPO="ricardovargas10/powerloop"
    POWERLOOP_LAUNCHER_VERSAO="${POWERLOOP_LAUNCHER_VERSAO}"
    POWERLOOP_LAUNCHER_GERACAO=${POWERLOOP_LAUNCHER_GERACAO}
    POWERLOOP_FONTE="${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    target_compile_options(PowerLoopLauncher PRIVATE /utf-8)
endif()

target_link_libraries(PowerLoopLauncher
    PRIVATE
        PowerLoopLauncherUI
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
