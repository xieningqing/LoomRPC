$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ScaffoldDirectories = @(
    "bin",
    "cmake",
    "config",
    "docs",
    "example",
    "example/caller",
    "example/callee",
    "generated",
    "generated/example",
    "generated/loom",
    "lib",
    "lib/linux/x86_64/bin",
    "lib/linux/x86_64/include",
    "lib/linux/x86_64/lib",
    "lib/windows/x64/bin",
    "lib/windows/x64/include",
    "lib/windows/x64/lib",
    "logs",
    "proto",
    "scripts",
    "src",
    "src/include",
    "tests",
    "vendor",
    "vendor/muduo"
)
$ScaffoldFiles = @(
    "docs/README.md",
    "docs/requirements.md",
    "docs/architecture.md",
    "docs/roadmap.md",
    "docs/acceptance.md",
    "scripts/install-deps.sh",
    "scripts/check-stage0.sh"
)
$DeveloperFiles = @(
    "CMakeLists.txt",
    "src/CMakeLists.txt",
    "example/CMakeLists.txt",
    "example/caller/CMakeLists.txt",
    "example/callee/CMakeLists.txt",
    "bin/.gitkeep",
    "config/test.conf",
    "proto/rpc_header.proto",
    "proto/user.proto",
    "generated/loom/rpc_header.pb.h",
    "generated/loom/rpc_header.pb.cc",
    "generated/example/user.pb.h",
    "generated/example/user.pb.cc",
    "src/include/LoomConfig.h",
    "src/include/LoomApplication.h",
    "src/include/LoomController.h",
    "src/include/LoomChannel.h",
    "src/include/LoomProvider.h",
    "example/caller/LoomClient.cc",
    "example/callee/LoomServer.cc"
)

$Failed = $false
$DeveloperFilesComplete = $true

foreach ($RelativePath in $ScaffoldDirectories) {
    $FullPath = Join-Path $ProjectRoot $RelativePath
    if (Test-Path -LiteralPath $FullPath -PathType Container) {
        Write-Host "[PASS] directory: $RelativePath"
    } else {
        Write-Host "[MISSING] directory: $RelativePath"
        $script:Failed = $true
    }
}

foreach ($RelativePath in $ScaffoldFiles) {
    $FullPath = Join-Path $ProjectRoot $RelativePath
    if (Test-Path -LiteralPath $FullPath -PathType Leaf) {
        Write-Host "[PASS] file: $RelativePath"
    } else {
        Write-Host "[MISSING] file: $RelativePath"
        $script:Failed = $true
    }
}

if ($Failed) {
    Write-Host "[RESULT] MISSING"
    exit 1
}

Write-Host "[PASS] scaffold complete"
Write-Host ""
Write-Host "[INFO] developer-owned files"

foreach ($RelativePath in $DeveloperFiles) {
    $FullPath = Join-Path $ProjectRoot $RelativePath
    if (Test-Path -LiteralPath $FullPath -PathType Leaf) {
        Write-Host "[PRESENT] $RelativePath"
    } else {
        Write-Host "[TODO] $RelativePath"
        $DeveloperFilesComplete = $false
    }
}

Write-Host ""
if ($DeveloperFilesComplete) {
    Write-Host "[RESULT] COMPLETE"
    exit 0
}

Write-Host "[RESULT] SCAFFOLD PASS; DEVELOPMENT FILES PENDING"
exit 2
