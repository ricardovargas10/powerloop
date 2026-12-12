# Gera os .zip de uma versão pra subir no GitHub (Releases).
# Uso:  powershell -ExecutionPolicy Bypass -File empacotar.ps1
# A versão vem do CMakeLists.txt (project VERSION + POWERLOOP_TESTE). A tag do GitHub é "v" + a versão.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$cm = Get-Content CMakeLists.txt -Raw
$versao = [regex]::Match($cm, 'project\(PowerLoop VERSION ([0-9.]+)').Groups[1].Value
$teste = [regex]::Match($cm, 'set\(POWERLOOP_TESTE "([^"]*)"\)').Groups[1].Value
if ($teste) { $versao = "$versao-$teste" }

cmake -S . -B build | Out-Null
cmake --build build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw "A compilação falhou" }

New-Item -ItemType Directory -Force dist | Out-Null
$app = "dist\PowerLoop-v$versao.zip"
$lan = "dist\PowerLoop-Launcher-v$versao.zip"
Compress-Archive -Force "build\PowerLoop_artefacts\Release\PowerLoop.exe" $app
Compress-Archive -Force "build\PowerLoopLauncher_artefacts\Release\PowerLoop Launcher.exe" $lan
Write-Output "Pronto: $app e $lan  (tag do GitHub: v$versao$(if ($teste) {' - marcar como pre-release'}))"
