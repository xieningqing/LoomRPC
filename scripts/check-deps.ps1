$ErrorActionPreference = "Continue"

$CondaRoot = "D:\soft\anaconda"
$Protoc = Join-Path $CondaRoot "Library\bin\protoc.exe"
$ProtobufInclude = Join-Path $CondaRoot "Library\include\google\protobuf"
$ProtobufImportLibrary = Join-Path $CondaRoot "Library\lib\libprotobuf.lib"
$ProtobufRuntime = Join-Path $CondaRoot "Library\bin\libprotobuf.dll"
$GlogInclude = Join-Path $CondaRoot "Library\include\glog"
$GlogImportLibrary = Join-Path $CondaRoot "Library\lib\glog.lib"
$GlogRuntime = Join-Path $CondaRoot "Library\bin\glog.dll"
$ZooKeeperHome = "D:\soft\apache-zookeeper-3.8.4-bin"
$ZooKeeperServer = Join-Path $ZooKeeperHome "bin\zkServer.cmd"
$ZooKeeperClient = Join-Path $ZooKeeperHome "bin\zkCli.cmd"
$ZooKeeperConfig = Join-Path $ZooKeeperHome "conf\zoo.cfg"
$VcVars = "D:\soft\visual studio\community\VC\Auxiliary\Build\vcvars64.bat"
$MsvcCompiler = "D:\soft\visual studio\community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\x64\cl.exe"

function Show-Check([string] $Name, [string] $Path) {
    if (Test-Path -LiteralPath $Path) {
        Write-Host "[PASS] $Name"
    } else {
        Write-Host "[MISSING] $Name -> $Path"
    }
}

Write-Host "LoomRPC dependency inventory"
Write-Host ""

Show-Check "CMake" (Get-Command cmake -ErrorAction SilentlyContinue).Source
Show-Check "Git" (Get-Command git -ErrorAction SilentlyContinue).Source
Show-Check "Protobuf compiler" $Protoc
Show-Check "Protobuf headers" $ProtobufInclude
Show-Check "Protobuf import library" $ProtobufImportLibrary
Show-Check "Protobuf runtime" $ProtobufRuntime
Show-Check "glog headers" $GlogInclude
Show-Check "glog import library" $GlogImportLibrary
Show-Check "glog runtime" $GlogRuntime
Show-Check "ZooKeeper server" $ZooKeeperServer
Show-Check "ZooKeeper client" $ZooKeeperClient
Show-Check "ZooKeeper config" $ZooKeeperConfig
Show-Check "MSVC environment script" $VcVars
Show-Check "MSVC compiler" $MsvcCompiler

Write-Host ""
Write-Host "[INFO] Muduo and ZooKeeper C client are Linux dependencies for the standard build."
Write-Host "[INFO] Windows stage 1 only requires Protobuf."
