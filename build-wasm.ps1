$ErrorActionPreference = "Stop"

$EmsdkDir = Join-Path $PSScriptRoot "third_party\emsdk"
$UpstreamDir = Join-Path $EmsdkDir "upstream"

if (-not (Test-Path $UpstreamDir)) {
    Write-Host "Installing Emscripten toolchain locally..."
    & "$EmsdkDir\emsdk.bat" install latest
    & "$EmsdkDir\emsdk.bat" activate latest
}

& "$EmsdkDir\emsdk_env.ps1"

cmake --preset wasm -G "Ninja"
cmake --build --preset wasm

Write-Host "Done. Output files: build/wasm/cas_wasm.js and build/wasm/cas_wasm.wasm"
