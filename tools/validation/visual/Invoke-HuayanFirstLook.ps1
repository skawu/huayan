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
$baselineDir = Join-Path $repoRoot "docs/zh-CN/06-体验设计/ux-review/2026-11-11"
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
    [pscustomobject]@{ id = "designer-welcome"; title = "Designer · 工程入口"; exe = $designer; extra = ""; mode = "prototype-navigation"; baseline = "ux_welcome.png" }
    [pscustomobject]@{ id = "designer-projectOverview"; title = "Designer · 项目驾驶舱"; exe = $designer; extra = ('--open "{0}" --open-page projectOverview' -f $project); mode = "sample-project"; baseline = "ux_projectOverview.png" }
    [pscustomobject]@{ id = "designer-canvas"; title = "Designer · 工业画布与检查器"; exe = $designer; extra = ('--open "{0}" --open-page canvas --select-widget pump-01' -f $project); mode = "sample-project"; baseline = "ux_P11_selected.png" }
    [pscustomobject]@{ id = "designer-validation"; title = "Designer · 校验问题中心"; exe = $designer; extra = ('--open "{0}" --open-page validation --run-validation' -f $project); mode = "sample-project"; baseline = "ux_validation.png" }
    [pscustomobject]@{ id = "designer-publish"; title = "Designer · 发布界面"; exe = $designer; extra = ('--open "{0}" --open-page publish' -f $project); mode = "sample-project-not-published"; baseline = "ux_publish.png" }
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
    exe = $runtime; extra = $runtimeArguments; mode = $runtimeMode; baseline = "ux_runtime.png"
}
# The gallery ZIP is a review artifact. Raw local paths and process logs
# stay on the agent's machine, not in shareable evidence.json/index.html.
function Get-SafeCaptureError([string]$errorText) {
    $msg = [string]$errorText
    foreach ($sensitive in @($repoRoot, $install, $project, $evidence)) {
        if (-not [string]::IsNullOrWhiteSpace($sensitive)) {
            $msg = $msg.Replace($sensitive, "<local-path>")
        }
    }
    $msg = [regex]::Replace($msg, '(?i)[A-Z]:[\\/](?:[^\s\"<>]+[\\/])*[^\s\"<>]*', '<local-path>')
    return $msg
}

$results = New-Object System.Collections.ArrayList
$previousQpa = [Environment]::GetEnvironmentVariable("QT_QPA_PLATFORM", "Process")
try {
    # Only the Qt offscreen platform is used here; no screen scraping,
    # foreground activation, synthetic keyboard, or live site connection.
    [Environment]::SetEnvironmentVariable("QT_QPA_PLATFORM", "offscreen", "Process")
    # The offscreen platform only finds fonts via QT_QPA_FONTDIR. Without it the
    # Qt font database is empty and every glyph is rendered as a tofu box
    # ("Cannot find font directory .../lib/fonts"), which is a valid-size,
    # correctly-laid-out but completely unreadable screenshot.
    $previousFontDir = [Environment]::GetEnvironmentVariable("QT_QPA_FONTDIR", "Process")
    if ([string]::IsNullOrWhiteSpace($previousFontDir) -and $env:WINDIR) {
        $systemFonts = Join-Path $env:WINDIR "Fonts"
        if (Test-Path -LiteralPath $systemFonts) {
            [Environment]::SetEnvironmentVariable("QT_QPA_FONTDIR", $systemFonts, "Process")
        }
    }
    Add-Type -AssemblyName System.Drawing
    foreach ($case in $cases) {
        $png = Join-Path $out ($case.id + ".png")
        $stdoutPath = Join-Path $out ($case.id + ".stdout.log")
        $stderrPath = Join-Path $out ($case.id + ".stderr.log")
        # The Designer screenshot timer starts on launch, but canvas widget
        # selection begins at 1.5 s and validation runs at 2.0 s.
        # Taking every page after the default 1.2 s would produce convincing
        # yet semantically WRONG evidence (empty Inspector / no validation).
        $caseDelayMs = $ScreenshotDelayMs
        switch ($case.id) {
            "designer-canvas" { $caseDelayMs = [Math]::Max($caseDelayMs, 4500) }
            "designer-validation" { $caseDelayMs = [Math]::Max($caseDelayMs, 3500) }
            { $_ -in @("designer-projectOverview", "designer-publish") } {
                $caseDelayMs = [Math]::Max($caseDelayMs, 2500)
            }
        }
        $args = ('--screenshot-path "{0}" --screenshot-delay-ms {1} {2}' -f $png, $caseDelayMs, $case.extra)
        if ($case.id.StartsWith("designer-")) {
            $args += " --geometry 1920x1080"
        }
        $entry = [ordered]@{
            id = $case.id; title = $case.title; mode = $case.mode
            status = "NOT_VERIFIED"; file = $case.id + ".png"
            sha256 = ""; width = 0; height = 0; sampledUniqueColors = 0; error = ""
            baselineFile = ""; baselineSha256 = ""
            captureDelayMs = $caseDelayMs
        }
        $process = $null
        try {
            # Start-Process -PassThru can return an object whose ExitCode is $null
            # (the handle is not always retained), which produced the useless
            # message "Screenshot CLI failed with exit code " while a perfectly
            # valid PNG had in fact been written. Use ProcessStartInfo so the exit
            # code is always observable.
            $psi = New-Object System.Diagnostics.ProcessStartInfo
            $psi.FileName = $case.exe
            $psi.Arguments = $args
            $psi.WorkingDirectory = (Split-Path -Parent $case.exe)
            $psi.UseShellExecute = $false
            $psi.RedirectStandardOutput = $true
            $psi.RedirectStandardError = $true
            $psi.CreateNoWindow = $true
            $process = [System.Diagnostics.Process]::Start($psi)
            $stdoutTask = $process.StandardOutput.ReadToEndAsync()
            $stderrTask = $process.StandardError.ReadToEndAsync()
            if (-not $process.WaitForExit(25000)) {
                throw "Screenshot process timeout; not a visual PASS"
            }
            $process.WaitForExit()
            [IO.File]::WriteAllText($stdoutPath, $stdoutTask.Result)
            [IO.File]::WriteAllText($stderrPath, $stderrTask.Result)
            $captureExitCode = $process.ExitCode
            if ($captureExitCode -ne 0) {
                throw "Screenshot CLI failed with exit code $captureExitCode"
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
                # A genuinely blank framebuffer is a single dominant colour across
                # (essentially) the whole surface. Counting only distinct colours
                # misjudged legitimately sparse pages: the validation problem centre is a
                # real, correct screen whose content area is almost all white, and
                # it was rejected with "sampled unique colors=6". Measure the
                # dominant-colour coverage instead, which is what "blank" means.
                $colors = @{}
                $total = 0
                $dx = [Math]::Max(1, [int][Math]::Floor($img.Width / 96))
                $dy = [Math]::Max(1, [int][Math]::Floor($img.Height / 54))
                $best = 0
                for ($y = 0; $y -lt $img.Height; $y += $dy) {
                    for ($x = 0; $x -lt $img.Width; $x += $dx) {
                        $argb = $img.GetPixel($x, $y).ToArgb()
                        $total++
                        if ($colors.ContainsKey($argb)) {
                            $colors[$argb] = $colors[$argb] + 1
                        } else {
                            $colors[$argb] = 1
                        }
                        if ($colors[$argb] -gt $best) { $best = $colors[$argb] }
                    }
                }
                $entry.sampledUniqueColors = $colors.Count
                $coverage = if ($total -gt 0) { [double]$best / [double]$total } else { 1.0 }
                $entry.sampledDominantCoverage = [Math]::Round($coverage, 4)
                if ($coverage -gt 0.995) {
                    throw ("Suspiciously blank Qt framebuffer: dominant colour covers {0:P2} of {1} sampled pixels" -f $coverage, $total)
                }
            } finally {
                $img.Dispose()
            }
            $entry.sha256 = (Get-FileHash -LiteralPath $png -Algorithm SHA256).Hash.ToLowerInvariant()
            $entry.status = "QT_OFFSCREEN_CAPTURED_NOT_UX_ACCEPTED"
        } catch {
            $entry.status = "FAILED"
            $entry.error = Get-SafeCaptureError $_.Exception.Message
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
        # The 2026-11-11 files are genuine older Windows Qt screenshots.
        # The old comparison is best-effort; missing history must not fabricate
        # a baseline or invalidate a genuine new screenshot.
        $historicalPath = Join-Path $baselineDir $case.baseline
        if (Test-Path -LiteralPath $historicalPath -PathType Leaf) {
            try {
                $oldFile = "old-" + $case.id + ".png"
                $oldPath = Join-Path $out $oldFile
                Copy-Item -LiteralPath $historicalPath -Destination $oldPath -ErrorAction Stop
                $entry.baselineFile = $oldFile
                $entry.baselineSha256 = (Get-FileHash -LiteralPath $oldPath -Algorithm SHA256).Hash.ToLowerInvariant()
            } catch {
                Write-Warning "$($case.id): historical comparison unavailable: $_"
            }
        }
        [void]$results.Add([pscustomobject]$entry)
    }
} finally {
    [Environment]::SetEnvironmentVariable("QT_QPA_PLATFORM", $previousQpa, "Process")
    [Environment]::SetEnvironmentVariable("QT_QPA_FONTDIR", $previousFontDir, "Process")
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
    baselineSource = "docs/zh-CN/06-体验设计/ux-review/2026-11-11 (old Windows screenshots, NOT current)"
    visualHumanAcceptance = "NOT_VERIFIED"
    guiMouseKeyboardInteraction = "NOT_VERIFIED"
    siteConnection = "NOT_VERIFIED"
    captured = $passed.Count
    failed = $failed.Count
    galleryCompleteness = if ($failed.Count -gt 0) { "PARTIAL" } else { "ALL_REQUESTED_SCENES_CAPTURED" }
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
    if ($entry.baselineFile) {
        $oldPane = '<figure><figcaption>历史版 · 2026-11-11 真机截图</figcaption><a href="' +
            $entry.baselineFile + '"><img src="' + $entry.baselineFile +
            '" alt="旧版 ' + $safeTitle + '"></a></figure>'
    } else {
        $oldPane = '<figure><figcaption>历史版 · 未找到可核验截图</figcaption></figure>'
    }
    if ($entry.status -eq "QT_OFFSCREEN_CAPTURED_NOT_UX_ACCEPTED") {
        $currentPane = '<figure><figcaption>当前候选 · Qt 离屏渲染</figcaption><a href="' +
            $entry.file + '"><img src="' + $entry.file +
            '" alt="当前候选 ' + $safeTitle + '"></a></figure>'
    } else {
        $safeError = [System.Net.WebUtility]::HtmlEncode($entry.error)
        $currentPane = '<figure><figcaption>当前候选 · 失败</figcaption>' +
            '<div class="missing">未生成有效图片：' + $safeError + '</div></figure>'
    }
    $body = '<div class="pair">' + $oldPane + $currentPane + '</div>'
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
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,750px),1fr));gap:22px}
.pair{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}
figure{margin:0;min-width:0}figcaption{font-size:13px;color:#526274;margin-bottom:9px}
article{background:#fff;border:1px solid #d9e1e9;border-radius:12px;padding:18px;min-width:0}
article h2{font-size:19px;margin:0 0 14px}
img{display:block;width:100%;border:1px solid #d8e0e8;background:#e9edf2}
article p,small{color:#526274;line-height:1.6}.missing{padding:46px 14px;color:#a43d3d;background:#fff4f4}
</style></head><body>
<header><h1>Huayan · 第一眼产品体验</h1>
<p class="lead">左侧为 2026-11-11 旧版真实 Windows 程序截图，右侧为当前候选真实 Qt 离屏渲染。不是设计效果图。仅供视觉方向对比；两版工程场景和数据模式可能不同，不能据此证明真人点击、文件保存恢复、现场联网或正式发布。<br>
源码检出 SHA：$sourceSha（不自动视为二进制构建来源）；图片及两端 EXE 的 SHA256 见 evidence.json。</p></header>
<p class="lead">本次实际可见：$($passed.Count)/$($cases.Count) 个场景。未能采集的场景会保留红色失败说明，其他真实图片仍可提前评审；不等于全部场景验收通过。</p>
<main class="grid">$joinedCards</main>
</body></html>
"@
[IO.File]::WriteAllText((Join-Path $out "index.html"),
    $html, [Text.UTF8Encoding]::new($false))
Write-Host "FIRST_LOOK_INDEX=$(Join-Path $out 'index.html')"
Write-Host "FIRST_LOOK_EVIDENCE=$evidencePath"
Write-Host "QT_OFFSCREEN_CAPTURED=$($passed.Count) FAILED=$($failed.Count)"
if ($passed.Count -eq 0) {
    Write-Warning "All Qt captures failed; no reviewable product imagery exists."
    exit 3
}
# Keep debug stdout/stderr on the local test machine. A partially successful
# run is still a useful *visual preview*, but never a complete capture PASS.
# Only images verified as captured are added to the share ZIP.
$shareZip = Join-Path $evidence ($runStamp + "-first-look.zip")
$shareFiles = @((Join-Path $out "index.html"), $evidencePath) +
    @($passed | ForEach-Object { Join-Path $out $_.file }) +
    @($results | Where-Object { $_.baselineFile } | ForEach-Object {
        Join-Path $out $_.baselineFile
    })
Compress-Archive -LiteralPath $shareFiles -DestinationPath $shareZip -CompressionLevel Optimal
Write-Host "FIRST_LOOK_SHARE_ZIP=$shareZip"
Write-Host "FIRST_LOOK_SHARE_SHA256=$((Get-FileHash -LiteralPath $shareZip -Algorithm SHA256).Hash.ToLowerInvariant())"
if ($failed.Count -gt 0) {
    Write-Warning "PARTIAL first-look only: $($passed.Count)/$($cases.Count) valid Qt images. Missing frames explicitly identified in index.html."
    exit 2
}
exit 0
