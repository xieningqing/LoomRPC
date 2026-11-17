$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$CMake = "C:\Program Files\CMake\bin\cmake.exe"
$BuildPreset = "msvc-debug"
$ProviderSource = Join-Path $ProjectRoot "src\LoomProvider.cc"
$RegistryTest = Join-Path $ProjectRoot "bin\Debug\service_registry_test.exe"

if (-not (Test-Path -LiteralPath $CMake -PathType Leaf)) {
    throw "CMake not found: $CMake"
}

if (-not (Test-Path -LiteralPath $ProviderSource -PathType Leaf)) {
    throw "Stage 3 core implementation is missing: $ProviderSource"
}

Write-Host "[1/3] Configuring MSVC preset..."
& $CMake --preset $BuildPreset
if ($LASTEXITCODE -ne 0) {
    throw "CMake configure failed"
}

Write-Host "[2/3] Building service registry test..."
& $CMake --build --preset $BuildPreset --target service_registry_test --parallel 2
if ($LASTEXITCODE -ne 0) {
    throw "Service registry build failed"
}

if (-not (Test-Path -LiteralPath $RegistryTest -PathType Leaf)) {
    throw "Service registry test executable not found: $RegistryTest"
}

Write-Host "[3/3] Running service registry test..."
& $RegistryTest
if ($LASTEXITCODE -ne 0) {
    throw "Service registry test failed"
}

Write-Host "[RESULT] Stage 3 checks passed"
