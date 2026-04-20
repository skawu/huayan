param(
    [string]$BuildDir = "build/pr-bd-check",
    [string]$ProjectPath = "examples/projects/mvp-configuration-loop.huayan.json",
    [string]$Generator = "Ninja",
    [string]$BuildType = "Debug",
    [string]$QtPrefixPath = "C:/Qt/6.8.3/mingw_64"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$resolvedBuildDir = Join-Path $repoRoot $BuildDir
$resolvedInstallDir = Join-Path $resolvedBuildDir "install"
$resolvedProjectPath = (Resolve-Path (Join-Path $repoRoot $ProjectPath)).Path
$installArgument = Join-Path $BuildDir "install"

$originalPath = $env:PATH
$originalCMakePrefixPath = $env:CMAKE_PREFIX_PATH
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;$originalPath"
$env:CMAKE_PREFIX_PATH = $QtPrefixPath

function Invoke-Step {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][scriptblock]$ScriptBlock
    )

    & $ScriptBlock
    return $Name
}

try {
    Invoke-Step -Name "configure" -ScriptBlock {
        $configureArgs = @(
            "-S", $repoRoot,
            "-B", $resolvedBuildDir,
            "-G", $Generator,
            "-DCMAKE_BUILD_TYPE=$BuildType",
            "-DCMAKE_PREFIX_PATH=$QtPrefixPath"
        )
        & cmake @configureArgs
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } | Out-Null

    Invoke-Step -Name "build" -ScriptBlock {
        cmake --build $resolvedBuildDir
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } | Out-Null

    Invoke-Step -Name "install" -ScriptBlock {
        if (Test-Path $resolvedInstallDir) {
            Remove-Item $resolvedInstallDir -Recurse -Force
        }
        cmake --install $resolvedBuildDir
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } | Out-Null

    $designerResult = & (Join-Path $repoRoot "tools/validation/smoke/Invoke-DesignerSmoke.ps1") -InstallRoot $installArgument | ConvertFrom-Json
    $runtimeResult = & (Join-Path $repoRoot "tools/validation/smoke/Invoke-RuntimeSmoke.ps1") -InstallRoot $installArgument -ProjectPath $ProjectPath | ConvertFrom-Json
    $regressionResult = & (Join-Path $repoRoot "tools/validation/Invoke-MvpRegression.ps1") -InstallRoot $installArgument -ProjectPath $ProjectPath | ConvertFrom-Json

    Invoke-Step -Name "package" -ScriptBlock {
        cpack --config (Join-Path $resolvedBuildDir "CPackConfig.cmake") -G ZIP -B $resolvedBuildDir
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } | Out-Null

    $packageFile = Get-ChildItem -Path $resolvedBuildDir -Filter "*.zip" | Sort-Object LastWriteTime -Descending | Select-Object -First 1

    [pscustomobject]@{
        BuildDir = $resolvedBuildDir
        InstallRoot = $resolvedInstallDir
        ProjectPath = $resolvedProjectPath
        DesignerSmoke = $designerResult
        RuntimeSmoke = $runtimeResult
        Regression = $regressionResult
        PackagePath = if ($packageFile) { $packageFile.FullName } else { "" }
        Summary = [pscustomobject]@{
            DesignerAlive = [bool]$designerResult.AliveAfterWait
            RuntimeAlive = [bool]$runtimeResult.AliveAfterWait
            RegressionDesignerCompleted = [bool]$regressionResult.Summary.RegressionDesignerCompleted
            RegressionRuntimeAlive = [bool]$regressionResult.Summary.RegressionRuntimeAlive
            PackageGenerated = ($null -ne $packageFile)
        }
    } | ConvertTo-Json -Depth 8
}
finally {
    $env:PATH = $originalPath
    $env:CMAKE_PREFIX_PATH = $originalCMakePrefixPath
}
