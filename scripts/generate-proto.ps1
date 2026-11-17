$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Protoc = Join-Path $ProjectRoot "../third_party/protoc/bin/protoc.exe"
$ProtoRoot = Join-Path $ProjectRoot "proto"
$RpcHeaderProto = Join-Path $ProtoRoot "rpc_header.proto"
$UserProto = Join-Path $ProtoRoot "user.proto"
$GeneratedRoot = Join-Path $ProjectRoot "generated"

if (-not (Test-Path -LiteralPath $Protoc)) {
    throw "protoc not found: $Protoc"
}

$ProtocVersion = (& $Protoc --version 2>$null)
Write-Host "[INFO] $ProtocVersion"
Write-Host "[INFO] generated headers and libraries must come from the same Protobuf installation."
Write-Host "[INFO] include: $ProjectRoot\..\third_party\protoc\include"
Write-Host "[INFO] library: $ProjectRoot\..\third_party\protoc\bin\libprotobufd.lib"

if (-not (Test-Path -LiteralPath $RpcHeaderProto)) {
    throw "missing contract file: $RpcHeaderProto"
}

if (-not (Test-Path -LiteralPath $UserProto)) {
    throw "missing contract file: $UserProto"
}

New-Item -ItemType Directory -Force -Path "$GeneratedRoot/loom", "$GeneratedRoot/example" | Out-Null

& $Protoc "--proto_path=$ProtoRoot" "--cpp_out=$GeneratedRoot/loom" $RpcHeaderProto
if ($LASTEXITCODE -ne 0) {
    throw "failed to generate rpc_header.pb.cc/.h"
}

& $Protoc "--proto_path=$ProtoRoot" "--cpp_out=$GeneratedRoot/example" $UserProto
if ($LASTEXITCODE -ne 0) {
    throw "failed to generate user.pb.cc/.h"
}

Write-Host "[RESULT] PASS"
