$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$CMake = "C:\Program Files\CMake\bin\cmake.exe"
$BuildPreset = "msvc-debug"
$ConfigTest = Join-Path $ProjectRoot "bin\Debug\config_test.exe"
$ProtoContractTest = Join-Path $ProjectRoot "bin\Debug\proto_contract_test.exe"
$ConfigFile = Join-Path $ProjectRoot "bin\test.conf"
$MissingConfig = Join-Path $ProjectRoot "build\stage2-missing.conf"

if (-not (Test-Path -LiteralPath $CMake -PathType Leaf)) {
    throw "CMake not found: $CMake"
}

if (-not (Test-Path -LiteralPath $ConfigFile -PathType Leaf)) {
    throw "Stage 2 config file not found: $ConfigFile"
}

if (Test-Path -LiteralPath $MissingConfig -PathType Leaf) {
    throw "The missing-config test path already exists: $MissingConfig"
}

Write-Host "[1/5] Configuring MSVC preset..."
& $CMake --preset $BuildPreset
if ($LASTEXITCODE -ne 0) {
    throw "CMake configure failed"
}

Write-Host "[2/5] Building LoomRPC..."
& $CMake --build --preset $BuildPreset --parallel 2
if ($LASTEXITCODE -ne 0) {
    throw "CMake build failed"
}

if (-not (Test-Path -LiteralPath $ConfigTest -PathType Leaf)) {
    throw "config_test executable not found: $ConfigTest"
}

if (-not (Test-Path -LiteralPath $ProtoContractTest -PathType Leaf)) {
    throw "proto_contract_test executable not found: $ProtoContractTest"
}

Write-Host "[3/5] Running Stage 2 success test..."
& $ConfigTest -i $ConfigFile
if ($LASTEXITCODE -ne 0) {
    throw "Stage 2 success test failed"
}

Write-Host "[4/5] Running missing-config failure test..."
& $ConfigTest -i $MissingConfig
$MissingConfigExitCode = $LASTEXITCODE
if ($MissingConfigExitCode -eq 0) {
    throw "Missing-config test unexpectedly succeeded"
}
if ($MissingConfigExitCode -ne 2) {
    throw "Missing-config test returned unexpected exit code: $MissingConfigExitCode"
}

Write-Host "[5/5] Running Stage 1 regression test..."
& $ProtoContractTest
if ($LASTEXITCODE -ne 0) {
    throw "Stage 1 regression test failed"
}

Write-Host "[RESULT] Stage 2 checks passed"
