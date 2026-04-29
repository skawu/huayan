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

# Detect headless/offscreen environment (no GUI display)
function Test-IsHeadless {
    $envVal = [Environment]::GetEnvironmentVariable("QT_QPA_PLATFORM", "Process")
    if ($envVal -and $envVal -eq "offscreen") {
        return $true
    }
    $sessionId = (Get-Process -Id $pid).SessionId
    if ($sessionId -eq 0) {
        return $true
    }
    return $false
}

$isHeadless = Test-IsHeadless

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

        # Deploy Qt dependencies using windeployqt
        $windeployqtPath = Join-Path $QtPrefixPath "bin/windeployqt.exe"
        if (Test-Path $windeployqtPath) {
            # Determine QML source directories for dependency scanning
            $designerQmlDir = Join-Path $repoRoot "designer\qml"
            $sharedQmlDir = Join-Path $repoRoot "shared\qml"
            $runtimeQmlDir = Join-Path $repoRoot "runtime\qml"
            $resolvedDesignerQml = Resolve-Path $designerQmlDir -ErrorAction SilentlyContinue
            $resolvedSharedQml = Resolve-Path $sharedQmlDir -ErrorAction SilentlyContinue
            $resolvedRuntimeQml = Resolve-Path $runtimeQmlDir -ErrorAction SilentlyContinue

            $qmldirArgs = @()
            if ($resolvedDesignerQml) {
                $qmldirArgs += "--qmldir"
                $qmldirArgs += $resolvedDesignerQml.Path
            }
            if ($resolvedSharedQml) {
                $qmldirArgs += "--qmldir"
                $qmldirArgs += $resolvedSharedQml.Path
            }
            if ($resolvedRuntimeQml) {
                $qmldirArgs += "--qmldir"
                $qmldirArgs += $resolvedRuntimeQml.Path
            }

            $commonArgs = @("--release", "--no-translations", "--no-system-d3d-compiler") + $qmldirArgs

            # Deploy for Designer
            & $windeployqtPath $commonArgs (Join-Path $resolvedInstallDir "bin/SCADADesigner.exe")

            # Deploy for Runtime
            & $windeployqtPath $commonArgs (Join-Path $resolvedInstallDir "bin/SCADARuntime.exe")
        }

        # Create qt.conf
        $qtConfPath = Join-Path $resolvedInstallDir "bin/qt.conf"
        $qtConfContent = "[Paths]`nPrefix = ..`nPlugins = bin`n"
        New-Item -ItemType File -Path $qtConfPath -Value $qtConfContent -Force | Out-Null
    } | Out-Null

    $deployCheck = [pscustomobject]@{
        Checked = $true
        HasDesignerExe = (Test-Path (Join-Path $resolvedInstallDir "bin/SCADADesigner.exe"))
        HasRuntimeExe = (Test-Path (Join-Path $resolvedInstallDir "bin/SCADARuntime.exe"))
        HasQtConf = (Test-Path (Join-Path $resolvedInstallDir "bin/qt.conf"))
        HasQmlRoot = (Test-Path (Join-Path $resolvedInstallDir "bin/qml"))
        HasPlatformPlugin = (Test-Path (Join-Path $resolvedInstallDir "bin/platforms/qwindows.dll"))
    }

    $designerResult = & (Join-Path $repoRoot "tools/validation/smoke/Invoke-DesignerSmoke.ps1") -InstallRoot $installArgument | ConvertFrom-Json
    $runtimeResult = & (Join-Path $repoRoot "tools/validation/smoke/Invoke-RuntimeSmoke.ps1") -InstallRoot $installArgument -ProjectPath $ProjectPath | ConvertFrom-Json
    $regressionResult = & (Join-Path $repoRoot "tools/validation/regression/Invoke-MvpRegression.ps1") -InstallRoot $installArgument -ProjectPath $ProjectPath | ConvertFrom-Json
    $v1SampleResult = & (Join-Path $repoRoot "tools/validation/regression/Invoke-V1SampleProjects.ps1") -InstallRoot $installArgument | ConvertFrom-Json
    $encodingCheckResult = & (Join-Path $repoRoot "tools/validation/Invoke-EncodingCheck.ps1") | ConvertFrom-Json

    Invoke-Step -Name "package" -ScriptBlock {
        # Use Compress-Archive from install directory (includes windeployqt deployed Qt DLLs)
        $packageDir = Join-Path $resolvedBuildDir "package"
        if (Test-Path $packageDir) {
            Remove-Item $packageDir -Recurse -Force
        }
        New-Item -ItemType Directory -Path $packageDir -Force | Out-Null

        # Copy install contents to package directory
        Copy-Item -Path "$resolvedInstallDir\*" -Destination $packageDir -Recurse -Force

        # Copy docs and examples
        $packageDocsDir = Join-Path $packageDir "docs"
        if (-not (Test-Path $packageDocsDir)) {
            New-Item -ItemType Directory -Path $packageDocsDir -Force | Out-Null
        }
        Copy-Item -Path (Join-Path $repoRoot "README_CN.md") -Destination $packageDir -Force -ErrorAction SilentlyContinue
        Copy-Item -Path (Join-Path $repoRoot "README.md") -Destination $packageDir -Force -ErrorAction SilentlyContinue
        Copy-Item -Path (Join-Path $repoRoot "docs/user") -Destination $packageDocsDir -Recurse -Force -ErrorAction SilentlyContinue
        Copy-Item -Path (Join-Path $repoRoot "examples") -Destination $packageDir -Recurse -Force -ErrorAction SilentlyContinue

        # Create ZIP
        $zipName = "HuayanSCADA-1.0.0.0-win64.zip"
        $zipPath = Join-Path $resolvedBuildDir $zipName
        Compress-Archive -Path "$packageDir\*" -DestinationPath $zipPath -Force

        # Cleanup temporary package directory
        if (Test-Path $packageDir) {
            Remove-Item $packageDir -Recurse -Force
        }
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

        # Determine package root: support two ZIP layouts:
        #   A) ZIP root contains a top-level product directory (e.g. HuayanSCADA-1.0.0.0/)
        #   B) ZIP root directly contains bin/docs/examples (from Compress-Archive -Path "$dir\*")
        $packageRoot = Get-ChildItem -Path $checkRoot -Directory | Select-Object -First 1
        if (-not $packageRoot -or -not (Test-Path (Join-Path $packageRoot.FullName "bin"))) {
            # Layout B: no top-level subdirectory, or subdirectory doesn't have bin/
            # Use checkRoot directly if it contains bin/
            if (Test-Path (Join-Path $checkRoot "bin")) {
                $packageRoot = Get-Item $checkRoot
            } else {
                $packageRoot = $null
            }
        }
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
            IsHeadless = $isHeadless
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
