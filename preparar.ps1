# Baixa o que o PowerLoop precisa pra compilar (JUCE e WebView2) e compila.
# Uso:  powershell -ExecutionPolicy Bypass -File preparar.ps1
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

git submodule update --init --depth 1

$v = "1.0.3485.44"
$dest = "libs\Microsoft.Web.WebView2.$v"
if (-not (Test-Path $dest)) {
    $zip = Join-Path $env:TEMP "webview2-$v.zip"
    Invoke-WebRequest "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/$v" -OutFile $zip
    Expand-Archive $zip $dest -Force
}

cmake -S . -B build
cmake --build build --config Release --parallel
