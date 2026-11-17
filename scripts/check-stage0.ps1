$ErrorActionPreference = "Continue"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ReferenceRoot = $ProjectRoot + "\Krpc-reference"
$ReferenceCommit = "1f1df522083f525025ad3c886c5d9a49d93a5b7e"
$ExpectedReferenceUrl = "https://github.com/youngyangyang04/Krpc.git"
$Failed = $false

function Show-Pass([string] $Message) {
    Write-Host "[PASS] $Message"
}

function Show-Fail([string] $Message) {
    Write-Host "[FAIL] $Message"
    $script:Failed = $true
}

Write-Host "LoomRPC stage 0 Windows preflight"
Write-Host "project: $ProjectRoot"
Write-Host "reference: $ReferenceRoot"
Write-Host ""
Write-Host "[INFO] This preflight is not Linux stage 0 acceptance."
Write-Host ""
Write-Host "[INFO] installed dependency inventory"
Write-Host "  Protobuf: D:\soft\anaconda"
Write-Host "  glog:     D:\soft\anaconda"
Write-Host "  ZooKeeper server/client: D:\soft\apache-zookeeper-3.8.4-bin"
Write-Host "  Muduo:    Linux dependency; not present on Windows"
Write-Host "  ZooKeeper C client: Linux dependency; not present on Windows"

$Commands = @("cmake", "g++", "gcc", "protoc", "git", "bash")
foreach ($Name in $Commands) {
    $Command = Get-Command $Name -ErrorAction SilentlyContinue
    if ($Command) {
        Show-Pass "command found: $Name"
    } else {
        Show-Fail "command missing: $Name"
    }
}

Write-Host ""
Write-Host "[INFO] command versions"
$CmakeVersion = (cmake --version 2>$null | Select-Object -First 1)
$GxxVersion = (g++ --version 2>$null | Select-Object -First 1)
$ProtocVersion = (protoc --version 2>$null)
$GitVersion = (git --version 2>$null)
Write-Host "  $CmakeVersion"
Write-Host "  $GxxVersion"
Write-Host "  $ProtocVersion"
Write-Host "  $GitVersion"

if (Test-Path -LiteralPath ($ReferenceRoot + "\.git")) {
    $ActualReferenceUrl = (
        git -C $ReferenceRoot remote get-url origin 2>$null
    )
    $ActualCommit = (
        git -C $ReferenceRoot rev-parse HEAD 2>$null
    )
    $InspectExitCode = $LASTEXITCODE

    if ($InspectExitCode -ne 0) {
        Show-Fail "reference checkout is not readable by Git"
    } elseif ($ActualReferenceUrl -eq $ExpectedReferenceUrl) {
        Show-Pass "reference origin matches $ExpectedReferenceUrl"
    } else {
        Show-Fail "reference origin mismatch (got: $ActualReferenceUrl)"
    }

    if ($InspectExitCode -eq 0 -and $ActualCommit -eq $ReferenceCommit) {
        Show-Pass "reference commit matches $ReferenceCommit"
    } else {
        Show-Fail "reference commit mismatch (expected: $ReferenceCommit, got: $ActualCommit)"
    }
} else {
    Show-Fail "reference checkout missing: $ReferenceRoot"
}

Write-Host ""
if (-not $Failed) {
    Write-Host "[RESULT] PASS"
    exit 0
}

Write-Host "[RESULT] FAIL"
exit 1
