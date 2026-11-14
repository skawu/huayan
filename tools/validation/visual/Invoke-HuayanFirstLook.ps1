# #1177 first-look: real Qt-rendered pixels, never a screenshot of the Human desktop.
# Windows PowerShell 5.1. This is a visual-direction preview, NOT a GUI interaction PASS.
# Example:
#   powershell -NoProfile -File tools/validation/visual/Invoke-HuayanFirstLook.ps1 `
#     -InstallRoot install/Huayan-Gateway
# The output is a standalone, local index.html + genuine Qt PNGs + evidence.json.
[CmdletBinding()]
param(
    [string]$InstallRoot = "install/Huayan-Gateway",
    [string]$EvidenceDir = "build/validation/visual/first-look",
    [string]$ProjectPath = "examples/projects/pump-station-monitoring-canonical.hy",
    [string]$FormalPackageDir = "",
    [ValidateRange(200, 10000)][int]$ScreenshotDelayMs = 1200
)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "../../..")).Path
function Resolve-FromRepo([string]$path) {
    if ([IO.Path]::IsPathRooted($path)) {
        return [IO.Path]::GetFullPath($path)
    }
    return [IO.Path]::GetFullPath((Join-Path $repoRoot $path))
}
$install = Resolve-FromRepo $InstallRoot
$project = Resolve-FromRepo $ProjectPath
$evidence = Resolve-FromRepo $EvidenceDir
$designer = Join-Path $install "bin/HuayanDesigner.exe"
$runtime = Join-Path $install "bin/HuayanRuntime.exe"
foreach ($path in @($designer, $runtime, $project)) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Required installed product/example is missing: $path"
    }
}
if ($FormalPackageDir) {
    $formal = Resolve-FromRepo $FormalPackageDir
    if (-not (Test-Path -LiteralPath $formal -PathType Container)) {
        throw "Formal package directory is missing: $formal"
    }
} else {
    $formal = ""
}
$runStamp = [DateTime]::UtcNow.ToString("yyyyMMdd-HHmmss") + "-" + [guid]::NewGuid().ToString("N").Substring(0, 8)
$out = Join-Path $evidence $runStamp
[void][IO.Directory]::CreateDirectory($out)

$sourceSha = "UNKNOWN"
try {
    $sha = (& git -C $repoRoot rev-parse HEAD 2>$null)
    if ($LASTEXITCODE -eq 0 -and $sha -match "^[0-9a-f]{40}$") {
        $sourceSha = [string]$sha
    }
} catch { }
$binaryDigests = [ordered]@{
    designer = (Get-FileHash -LiteralPath $designer -Algorithm SHA256).Hash.ToLowerInvariant()
    runtime = (Get-FileHash -LiteralPath $runtime -Algorithm SHA256).Hash.ToLowerInvariant()
}
$cases = @(
    [pscustomobject]@{ id = "designer-p01"; title = "Designer · 工程入口"; exe = $designer; extra = ""; mode = "prototype-navigation" }
    [pscustomobject]@{ id = "designer-p04"; title = "Designer · 项目驾驶舱"; exe = $designer; extra = ('--open "{0}" --open-page P04' -f $project); mode = "sample-project" }
    [pscustomobject]@{ id = "designer-p11"; title = "Designer · 工业画布与检查器"; exe = $designer; extra = ('--open "{0}" --open-page P11' -f $project); mode = "sample-project" }
    [pscustomobject]@{ id = "designer-p19"; title = "Designer · 校验问题中心"; exe = $designer; extra = ('--open "{0}" --open-page P19 --run-validation' -f $project); mode = "sample-project" }
    [pscustomobject]@{ id = "designer-p23"; title = "Designer · 发布界面"; exe = $designer; extra = ('--open "{0}" --open-page P23' -f $project); mode = "sample-project-not-published" }
)
if ($formal) {
    $runtimeArguments = '--package-dir "{0}"' -f $formal
    $runtimeMode = "formal-package-preview-offline; admission not inferred from image"
} else {
    $runtimeArguments = '--project "{0}"' -f $project
    $runtimeMode = "developer-project-preview; NOT formally admitted or site-connected"
}
$cases += [pscustomobject]@{
    id = "runtime-preview"; title = "Runtime · 运行画面"
    exe = $runtime; extra = $runtimeArguments; mode = $runtimeMode
}
$results = New-Object System.Collections.ArrayList
$previousQpa = [Environment]::GetEnvironmentVariable("QT_QPA_PLATFORM", "Process")
try {
    # Only the Qt offscreen platform is used here; no screen scraping,
    # foreground activation, synthetic keyboard, or live site connection.
    [Environment]::SetEnvironmentVariable("QT_QPA_PLATFORM", "offscreen", "Process")
    Add-Type -AssemblyName System.Drawing
    foreach ($case in $cases) {
        $png = Join-Path $out ($case.id + ".png")
        $stdoutPath = Join-Path $out ($case.id + ".stdout.log")
        $stderrPath = Join-Path $out ($case.id + ".stderr.log")
        $args = ('--screenshot-path "{0}" --screenshot-delay-ms {1} {2}' -f $png, $ScreenshotDelayMs, $case.extra)
        if ($case.id.StartsWith("designer-")) {
            $args += " --geometry 1920x1080"
        }
        $entry = [ordered]@{
            id = $case.id; title = $case.title; mode = $case.mode
            status = "NOT_VERIFIED"; file = $case.id + ".png"
            sha256 = ""; width = 0; height = 0; sampledUniqueColors = 0; error = ""
        }
        $process = $null
        try {
            $process = Start-Process -FilePath $case.exe -ArgumentList $args `
                -WorkingDirectory (Split-Path -Parent $case.exe) `
                -RedirectStandardOutput $stdoutPath -RedirectStandardError $stderrPath `
                -NoNewWindow -PassThru
            if (-not $process.WaitForExit(25000)) {
                throw "Screenshot process timeout; not a visual PASS"
            }
            if ($process.ExitCode -ne 0) {
                throw "Screenshot CLI failed with exit code $($process.ExitCode)"
            }
            if (-not (Test-Path -LiteralPath $png -PathType Leaf)) {
                throw "CLI exited zero without a PNG"
            }
            # Catch valid-size but uniformly blank/failed Qt framebuffer grabs.
            # The palette sampling is a technical sanity check, not UX approval.
            $img = [System.Drawing.Bitmap]::new($png)
            try {
                if ($img.Width -lt 640 -or $img.Height -lt 480) {
                    throw "Invalid image dimensions: $($img.Width)x$($img.Height)"
                }
                $entry.width = $img.Width
                $entry.height = $img.Height
                $colors = @{}
                $dx = [Math]::Max(1, [int][Math]::Floor($img.Width / 32))
                $dy = [Math]::Max(1, [int][Math]::Floor($img.Height / 24))
                for ($y = 0; $y -lt $img.Height; $y += $dy) {
                    for ($x = 0; $x -lt $img.Width; $x += $dx) {
                        $colors[$img.GetPixel($x, $y).ToArgb()] = $true
                    }
                }
                $entry.sampledUniqueColors = $colors.Count
                if ($colors.Count -lt 8) {
                    throw "Suspiciously blank Qt framebuffer: sampled unique colors=$($colors.Count)"
                }
            } finally {
                $img.Dispose()
            }
            $entry.sha256 = (Get-FileHash -LiteralPath $png -Algorithm SHA256).Hash.ToLowerInvariant()
            $entry.status = "QT_OFFSCREEN_CAPTURED_NOT_UX_ACCEPTED"
        } catch {
            $entry.status = "FAILED"
            $entry.error = $_.Exception.Message
            Write-Warning "$($case.id): $($entry.error)"
        } finally {
            if ($null -ne $process) {
                try {
                    if (-not $process.HasExited) {
                        Stop-Process -Id $process.Id -Force -ErrorAction SilentlyContinue
                    }
                } catch { }
                $process.Dispose()
            }
        }
        [void]$results.Add([pscustomobject]$entry)
    }
} finally {
    [Environment]::SetEnvironmentVariable("QT_QPA_PLATFORM", $previousQpa, "Process")
}

$passed = @($results | Where-Object { $_.status -eq "QT_OFFSCREEN_CAPTURED_NOT_UX_ACCEPTED" })
$failed = @($results | Where-Object { $_.status -eq "FAILED" })
$report = [ordered]@{
    contract = "huayan.first-look-evidence/1"
    generatedUtc = [DateTime]::UtcNow.ToString("o")
    sourceCheckoutSha = $sourceSha
    sourceShaIsBinaryProvenance = $false
    binarySha256 = $binaryDigests
    captureMethod = "Qt Quick internal framebuffer under QT_QPA_PLATFORM=offscreen"
    visualHumanAcceptance = "NOT_VERIFIED"
    guiMouseKeyboardInteraction = "NOT_VERIFIED"
    siteConnection = "NOT_VERIFIED"
    captured = $passed.Count
    failed = $failed.Count
    cases = @($results.ToArray())
}
$evidencePath = Join-Path $out "evidence.json"
[IO.File]::WriteAllText($evidencePath,
    ($report | ConvertTo-Json -Depth 8), [Text.UTF8Encoding]::new($false))

# A static local-only page for nontechnical first-impression review.
# Images are real product pixels; failed/absent cases are visibly reported.
$cards = New-Object System.Collections.ArrayList
foreach ($entry in $results) {
    $safeTitle = [System.Net.WebUtility]::HtmlEncode($entry.title)
    $safeMode = [System.Net.WebUtility]::HtmlEncode($entry.mode)
    $safeStatus = [System.Net.WebUtility]::HtmlEncode($entry.status)
    if ($entry.status -eq "QT_OFFSCREEN_CAPTURED_NOT_UX_ACCEPTED") {
        $body = '<a href="' + $entry.file + '"><img src="' + $entry.file + '" alt="' + $safeTitle + '"></a>'
    } else {
        $safeError = [System.Net.WebUtility]::HtmlEncode($entry.error)
        $body = '<div class="missing">未生成有效图片：' + $safeError + '</div>'
    }
    [void]$cards.Add('<article><h2>' + $safeTitle + '</h2>' + $body +
        '<p>' + $safeMode + '</p><small>' + $safeStatus + '</small></article>')
}
$joinedCards = $cards -join [Environment]::NewLine
$html = @"
<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>Huayan · 第一眼产品体验</title>
<style>
:root{font-family:"Microsoft YaHei",system-ui,sans-serif;color:#162334;background:#f2f5f8}
body{max-width:1560px;margin:auto;padding:32px}
h1{font-size:30px;margin:0 0 10px}.lead{color:#526274;line-height:1.75}
header{border-bottom:1px solid #cbd5df;margin-bottom:24px;padding-bottom:14px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,530px),1fr));gap:22px}
article{background:#fff;border:1px solid #d9e1e9;border-radius:12px;padding:18px;min-width:0}
article h2{font-size:19px;margin:0 0 14px}
img{display:block;width:100%;border:1px solid #d8e0e8;background:#e9edf2}
article p,small{color:#526274;line-height:1.6}.missing{padding:46px 14px;color:#a43d3d;background:#fff4f4}
</style></head><body>
<header><h1>Huayan · 第一眼产品体验</h1>
<p class="lead">这些图片采自真实 Qt 程序的离屏渲染，不是设计效果图。仅供视觉方向判断；并未验证真人点击、文件保存恢复、现场联网或正式发布。<br>
源码检出 SHA：$sourceSha（不自动视为二进制构建来源）；图片及两端 EXE 的 SHA256 见 evidence.json。</p></header>
<main class="grid">$joinedCards</main>
</body></html>
"@
[IO.File]::WriteAllText((Join-Path $out "index.html"),
    $html, [Text.UTF8Encoding]::new($false))
Write-Host "FIRST_LOOK_INDEX=$(Join-Path $out 'index.html')"
Write-Host "FIRST_LOOK_EVIDENCE=$evidencePath"
Write-Host "QT_OFFSCREEN_CAPTURED=$($passed.Count) FAILED=$($failed.Count)"
if ($failed.Count -ne 0 -or $passed.Count -ne $cases.Count) {
    Write-Warning "Partial gallery only. Do not distribute as a completed first look."
    exit 3
}
# Keep debug stdout/stderr on the local test machine. The share ZIP contains
# only the six product-only PNGs, local gallery and sanitized proof metadata;
# do not leak desktop screenshots, console paths or developer log contents.
$shareZip = Join-Path $evidence ($runStamp + "-first-look.zip")
$shareFiles = @((Join-Path $out "index.html"), $evidencePath) +
    @($results | ForEach-Object { Join-Path $out $_.file })
Compress-Archive -LiteralPath $shareFiles -DestinationPath $shareZip -CompressionLevel Optimal
Write-Host "FIRST_LOOK_SHARE_ZIP=$shareZip"
Write-Host "FIRST_LOOK_SHARE_SHA256=$((Get-FileHash -LiteralPath $shareZip -Algorithm SHA256).Hash.ToLowerInvariant())"
exit 0
