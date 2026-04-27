#
# 华颜 V1 产品流水线入口：
# 负责 configure / build / install / smoke / regression / encoding / package。
#
param(
    [string]$BuildDir = "build",
    [string]$ProjectPath = "examples/projects/v1/huayan-v1-baseline.hy",
    [string]$BuildType = "Release",
    [string]$QtPrefixPath = "C:/Qt/6.8.3/mingw_64",
    [switch]$EnableInstallerPackage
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
            "-G", "Ninja",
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

    $deployCheck = [pscustomobject]@{
        Checked = $true
        HasDesignerExe = (Test-Path (Join-Path $resolvedInstallDir "bin/SCADADesigner.exe"))
        HasRuntimeExe = (Test-Path (Join-Path $resolvedInstallDir "bin/SCADARuntime.exe"))
        HasQtConf = (Test-Path (Join-Path $resolvedInstallDir "bin/qt.conf"))
        HasQmlRoot = (Test-Path (Join-Path $resolvedInstallDir "bin/qml"))
        HasPlatformPlugin = (Test-Path (Join-Path $resolvedInstallDir "bin/platforms/qwindows.dll"))
        HasDxCompiler = (Test-Path (Join-Path $resolvedInstallDir "bin/dxcompiler.dll"))
        HasDxil = (Test-Path (Join-Path $resolvedInstallDir "bin/dxil.dll"))
    }

    $designerResult = & (Join-Path $repoRoot "tools/validation/smoke/Invoke-DesignerSmoke.ps1") -InstallRoot $installArgument | ConvertFrom-Json
    $runtimeResult = & (Join-Path $repoRoot "tools/validation/smoke/Invoke-RuntimeSmoke.ps1") -InstallRoot $installArgument -ProjectPath $ProjectPath | ConvertFrom-Json
    $regressionResult = & (Join-Path $repoRoot "tools/validation/regression/Invoke-MvpRegression.ps1") -InstallRoot $installArgument -ProjectPath $ProjectPath | ConvertFrom-Json
    $v1SampleResult = & (Join-Path $repoRoot "tools/validation/regression/Invoke-V1SampleProjects.ps1") -InstallRoot $installArgument | ConvertFrom-Json
    $encodingCheckResult = & (Join-Path $repoRoot "tools/validation/Invoke-EncodingCheck.ps1") | ConvertFrom-Json

    Invoke-Step -Name "package" -ScriptBlock {
        cpack --config (Join-Path $resolvedBuildDir "CPackConfig.cmake") -G ZIP -B $resolvedBuildDir
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } | Out-Null

    $packageFile = Get-ChildItem -Path $resolvedBuildDir -Filter "*.zip" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    $packageCheck = [pscustomobject]@{
        Checked = $false
        HasDesignerExe = $false
        HasRuntimeExe = $false
        HasQmlRoot = $false
        HasPlatformPlugin = $false
        HasV1BaselineProject = $false
        HasScenarioDirectory = $false
        ScenarioFileCount = 0
        HasSampleGuide = $false
        HasQuickStart = $false
        HasFirstHourGuide = $false
    }

    if ($packageFile) {
        $checkRoot = Join-Path $resolvedBuildDir "package-check"
        if (Test-Path $checkRoot) {
            Remove-Item $checkRoot -Recurse -Force
        }
        Expand-Archive -Path $packageFile.FullName -DestinationPath $checkRoot -Force
        $packageRoot = Get-ChildItem -Path $checkRoot -Directory | Select-Object -First 1
        if ($packageRoot) {
            $designerPath = Join-Path $packageRoot.FullName "bin/SCADADesigner.exe"
            $runtimePath = Join-Path $packageRoot.FullName "bin/SCADARuntime.exe"
            $qmlPath = Join-Path $packageRoot.FullName "bin/qml"
            $platformPath = Join-Path $packageRoot.FullName "bin/platforms/qwindows.dll"
            $packageCheck = [pscustomobject]@{
                Checked = $true
                HasDesignerExe = (Test-Path $designerPath)
                HasRuntimeExe = (Test-Path $runtimePath)
                HasQmlRoot = (Test-Path $qmlPath)
                HasPlatformPlugin = (Test-Path $platformPath)
                HasV1BaselineProject = (Test-Path (Join-Path $packageRoot.FullName "examples/projects/v1/huayan-v1-baseline.hy"))
                HasScenarioDirectory = (Test-Path (Join-Path $packageRoot.FullName "examples/projects/v1/scenarios"))
                ScenarioFileCount = @(Get-ChildItem -Path (Join-Path $packageRoot.FullName "examples/projects/v1/scenarios") -Filter "*.hy" -File -ErrorAction SilentlyContinue).Count
                HasSampleGuide = (Test-Path (Join-Path $packageRoot.FullName "docs/user/sample-projects-v1.md"))
                HasQuickStart = (Test-Path (Join-Path $packageRoot.FullName "README_CN.md")) -or (Test-Path (Join-Path $packageRoot.FullName "docs/user/quick-start-from-package-v1.md"))
                HasFirstHourGuide = (Test-Path (Join-Path $packageRoot.FullName "docs/user/first-hour-experience-v1.md"))
            }
        }
    }

    $installerResult = [pscustomobject]@{
        Attempted = [bool]$EnableInstallerPackage
        Generated = $false
        Generator = "NSIS"
        PackagePath = ""
        Error = ""
    }

    if ($EnableInstallerPackage) {
        $cpackConfigPath = (Join-Path $resolvedBuildDir "CPackConfig.cmake")
        $escapedConfigPath = $cpackConfigPath.Replace('\', '/')
        $escapedBuildDir = $resolvedBuildDir.Replace('\', '/')
        $installerCommand = "cpack --config `"$escapedConfigPath`" -G NSIS -B `"$escapedBuildDir`" 2>&1"
        $installerOutput = & cmd /c $installerCommand
        $installerExitCode = $LASTEXITCODE
        if ($installerExitCode -eq 0) {
            $installerFile = Get-ChildItem -Path $resolvedBuildDir -Filter "*.exe" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if ($installerFile) {
                $installerResult.Generated = $true
                $installerResult.PackagePath = $installerFile.FullName
            }
        } else {
            $installerResult.Error = (($installerOutput | Out-String).Trim())
        }
    }

    # 检查 git 状态
    $gitStatus = @(git status --short --branch)
    $gitStatus = @(git status --short --branch)
    $gitStatusOutput = $gitStatus -join "`n"
    $isGitClean = @($gitStatus | Where-Object { $_ -match '^\?\?' -or $_ -match '^[MADRCU]' }).Count -eq 0

    [pscustomobject]@{
        BuildDir = $resolvedBuildDir
        InstallRoot = $resolvedInstallDir
        ProjectPath = $resolvedProjectPath
        DeployCheck = $deployCheck
        DesignerSmoke = $designerResult
        RuntimeSmoke = $runtimeResult
        Regression = $regressionResult
        V1Samples = $v1SampleResult
        EncodingCheck = $encodingCheckResult
        PackagePath = if ($packageFile) { $packageFile.FullName } else { "" }
        PackageCheck = $packageCheck
        Installer = $installerResult
        GitStatus = [pscustomobject]@{
            Clean = $isGitClean
            StatusOutput = $gitStatusOutput
        }
        Summary = [pscustomobject]@{
            DesignerAlive = [bool]$designerResult.AliveAfterWait
            RuntimeAlive = [bool]$runtimeResult.AliveAfterWait
            RegressionDesignerCompleted = [bool]$regressionResult.Summary.RegressionDesignerCompleted
            RegressionRuntimeAlive = [bool]$regressionResult.Summary.RegressionRuntimeAlive
            V1SamplesPassed = [bool]$v1SampleResult.Summary.Passed
            V1ScenarioCount = [int]$v1SampleResult.Summary.ScenarioProjects
            EncodingCheckPassed = [bool]$encodingCheckResult.Summary.Passed
            DeployCheckPassed = ($deployCheck.HasDesignerExe -and $deployCheck.HasRuntimeExe -and $deployCheck.HasQmlRoot -and $deployCheck.HasPlatformPlugin)
            PackageGenerated = ($null -ne $packageFile)
            PackageCheckPassed = ($packageCheck.Checked -and $packageCheck.HasDesignerExe -and $packageCheck.HasRuntimeExe -and $packageCheck.HasQmlRoot -and $packageCheck.HasPlatformPlugin -and $packageCheck.HasV1BaselineProject -and $packageCheck.HasScenarioDirectory -and $packageCheck.ScenarioFileCount -ge 5 -and $packageCheck.HasSampleGuide -and $packageCheck.HasQuickStart -and $packageCheck.HasFirstHourGuide)
            InstallerGenerated = [bool]$installerResult.Generated
            GitStatusClean = $isGitClean
        }
    } | ConvertTo-Json -Depth 8
} finally {
    $env:PATH = $originalPath
    $env:CMAKE_PREFIX_PATH = $originalCMakePrefixPath
}
