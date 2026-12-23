# Gera os .zip de uma versão pra subir no GitHub (Releases).
# Uso:  powershell -ExecutionPolicy Bypass -File empacotar.ps1             (app; o launcher só se o .zip da versão dele não existir)
#       powershell -ExecutionPolicy Bypass -File empacotar.ps1 -Launcher   (só o launcher)
# A versão do app vem do CMakeLists.txt (project VERSION + POWERLOOP_TESTE); a tag do GitHub é "v" + a versão.
# O launcher tem versão própria (POWERLOOP_LAUNCHER_VERSAO); a tag dele é "launcher-v" + a versão.
param([switch]$Launcher)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$cm = Get-Content CMakeLists.txt -Raw
$versao = [regex]::Match($cm, 'project\(PowerLoop VERSION ([0-9.]+)').Groups[1].Value
$teste = [regex]::Match($cm, 'set\(POWERLOOP_TESTE "([^"]*)"\)').Groups[1].Value
if ($teste) { $versao = "$versao-$teste" }
$versaoLan = [regex]::Match($cm, 'set\(POWERLOOP_LAUNCHER_VERSAO ([0-9.]+)\)').Groups[1].Value
if (-not $versaoLan) { throw "Falta POWERLOOP_LAUNCHER_VERSAO no CMakeLists.txt" }

$app = "dist\PowerLoop-v$versao.zip"
$lan = "dist\PowerLoop-Launcher-v$versaoLan.zip"
$lanFixo = "dist\PowerLoop-Launcher.zip"   # nome fixo: é o do link que sempre baixa o launcher mais novo
$fazerLan = $Launcher -or -not (Test-Path $lan)   # o .zip do launcher já publicado não é refeito: sobe o mesmo arquivo

cmake -S . -B build | Out-Null
$alvos = @()
if (-not $Launcher) { $alvos += "PowerLoop" }
if ($fazerLan) { $alvos += "PowerLoopLauncher" }
cmake --build build --config Release --parallel --target $alvos
if ($LASTEXITCODE -ne 0) { throw "A compilação falhou" }

New-Item -ItemType Directory -Force dist | Out-Null
if (-not $Launcher) { Compress-Archive -Force "build\PowerLoop_artefacts\Release\PowerLoop.exe" $app }
if (-not $Launcher) {   # fica só neste computador: traduz os endereços do registro de erros desta versão
    New-Item -ItemType Directory -Force dist\simbolos | Out-Null
    Copy-Item -Force "build\PowerLoop_artefacts\Release\PowerLoop.pdb" "dist\simbolos\PowerLoop-v$versao.pdb"
}
if ($fazerLan) { Compress-Archive -Force "build\PowerLoopLauncher_artefacts\Release\PowerLoop Launcher.exe" $lan }
Copy-Item -Force $lan $lanFixo
if ($Launcher) { Write-Output "Pronto: $lan e $lanFixo  (tag do GitHub: launcher-v$versaoLan)"; exit }
Write-Output "Pronto: $app e $lan  (tag do GitHub: v$versao$(if ($teste) {' - marcar como pre-release'}))"
