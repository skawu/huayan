#
# 华颜本地开发推荐入口：
# 负责 configure / build / install，可选附带 smoke。
#
param(
    [string]$BuildDir = "build/local-dev",
    [string]$BuildType = "Debug",
    [string]$Generator = "Ninja",
    [string]$QtPrefixPath = "C:/Qt/6.8.3/mingw_64",
    [int]$Parallel = 4,
    [switch]$Clean,
    [switch]$SkipInstall,
    [switch]$Smoke
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$resolvedBuildDir = Join-Path $repoRoot $BuildDir
$resolvedInstallDir = Join-Path $resolvedBuildDir "install"

if ($Clean -and (Test-Path $resolvedBuildDir)) {
    Remove-Item $resolvedBuildDir -Recurse -Force
}

if (!(Test-Path $resolvedBuildDir)) {
    New-Item -ItemType Directory -Path $resolvedBuildDir -Force | Out-Null
}

$originalPath = $env:PATH
$originalCMakePrefixPath = $env:CMAKE_PREFIX_PATH
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;$originalPath"
$env:CMAKE_PREFIX_PATH = $QtPrefixPath

try {
    cmake -S $repoRoot -B $resolvedBuildDir -G $Generator "-DCMAKE_BUILD_TYPE=$BuildType" "-DCMAKE_PREFIX_PATH=$QtPrefixPath"
    if ($LASTEXITCODE -ne 0) { throw "configure failed" }

    cmake --build $resolvedBuildDir --parallel $Parallel
    if ($LASTEXITCODE -ne 0) { throw "build failed" }

    if (-not $SkipInstall) {
        if (Test-Path $resolvedInstallDir) {
            Remove-Item $resolvedInstallDir -Recurse -Force
        }
        cmake --install $resolvedBuildDir
        if ($LASTEXITCODE -ne 0) { throw "install failed" }
    }

    if ($Smoke) {
        & (Join-Path $repoRoot "tools/validation/smoke/Invoke-DesignerSmoke.ps1") -InstallRoot (Join-Path $BuildDir "install") | Out-Null
        & (Join-Path $repoRoot "tools/validation/smoke/Invoke-RuntimeSmoke.ps1") -InstallRoot (Join-Path $BuildDir "install") -ProjectPath "examples/projects/regression/mvp-configuration-loop.huayan.json" | Out-Null
    }
}
finally {
    $env:PATH = $originalPath
    $env:CMAKE_PREFIX_PATH = $originalCMakePrefixPath
}

Write-Host "Local build completed: $resolvedBuildDir"
