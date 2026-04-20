param(
    [string]$BuildDir = "build/local-dev",
    [string]$Generator = "Ninja",
    [string]$BuildType = "Debug",
    [string]$QtPrefixPath = "C:/Qt/6.8.3/mingw_64",
    [switch]$SkipInstall
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$resolvedBuildDir = Join-Path $repoRoot $BuildDir

$originalPath = $env:PATH
$originalCMakePrefixPath = $env:CMAKE_PREFIX_PATH
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;$originalPath"
$env:CMAKE_PREFIX_PATH = $QtPrefixPath

try {
    cmake -S $repoRoot -B $resolvedBuildDir -G $Generator "-DCMAKE_BUILD_TYPE=$BuildType" "-DCMAKE_PREFIX_PATH=$QtPrefixPath"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    cmake --build $resolvedBuildDir
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if (-not $SkipInstall) {
        cmake --install $resolvedBuildDir
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    [pscustomobject]@{
        BuildDir = $resolvedBuildDir
        InstallExecuted = (-not $SkipInstall)
        Succeeded = $true
    } | ConvertTo-Json -Depth 4
}
finally {
    $env:PATH = $originalPath
    $env:CMAKE_PREFIX_PATH = $originalCMakePrefixPath
}
