$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$BuildRoot = Join-Path $ProjectRoot "build/stage1"
$ProtobufRoot = "E:\project\cpp\third_party\protoc"
$VcVars = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"

$RequiredFileList = @(
    "CMakeLists.txt",
    "src/CMakeLists.txt",
    "tests/CMakeLists.txt",
    "tests/proto_contract_test.cc",
    "proto/rpc_header.proto",
    "proto/user.proto",
    "generated/loom/rpc_header.pb.h",
    "generated/loom/rpc_header.pb.cc",
    "generated/example/user.pb.h",
    "generated/example/user.pb.cc",
    "config/test.conf"
)

foreach ($RelativePath in $RequiredFileList) {
    $FullPath = Join-Path $ProjectRoot $RelativePath
    if (-not (Test-Path -LiteralPath $FullPath -PathType Leaf)) {
        throw "missing stage 1 file: $RelativePath"
    }
}

& $VcVars

& cmake `
    -S $ProjectRoot `
    -B $BuildRoot `
    -G "Visual Studio 17 2022" `
    -A x64 `
    -DCMAKE_BUILD_TYPE=Debug

if ($LASTEXITCODE -ne 0) {
    throw "CMake configure failed"
}

& cmake --build $BuildRoot --config Debug
if ($LASTEXITCODE -ne 0) {
    throw "CMake build failed"
}

$TestExecutable = Join-Path $ProjectRoot "bin/Debug/proto_contract_test.exe"
if (-not (Test-Path -LiteralPath $TestExecutable)) {
    $TestExecutable = Join-Path $ProjectRoot "bin/proto_contract_test.exe"
}

if (-not (Test-Path -LiteralPath $TestExecutable)) {
    throw "proto_contract_test executable not found"
}

$OriginalPath = $env:PATH
$env:PATH = "$ProtobufRoot\bin;$env:PATH"

try {
    & $TestExecutable
    if ($LASTEXITCODE -ne 0) {
        throw "proto contract test failed"
    }
}
finally {
    $env:PATH = $OriginalPath
}

Write-Host "[RESULT] PASS"
