# G3: Windows installable bundle for the #1177 Runtime/Designer vertical.
# Reuses the standard Qt deployment tool (windeployqt) — no third packaging fork.
# Copies the two product executables, their native deps (paho), the shipped canonical
# schemas, and the two reference projects into a portable install tree.
param(
    [string]$RuntimeExe = "build/win-msvc-debug-runtime-minimal/bin/HuayanRuntime.exe",
    [string]$DesignerExe = "build/win-msvc-debug-designer/bin/HuayanDesigner.exe",
    [string]$OutDir = "install/Huayan-Gateway",
    [string]$QtBin = "C:\Qt\6.8.3\msvc2022_64\bin",
    [string]$Schemas = "schemas",
    [string]$Projects = "examples/projects"
)

$ErrorActionPreference = "Stop"
$repo = $PSScriptRoot + "\.."
$runtimeExe = Resolve-Path (Join-Path $repo $RuntimeExe)
$designerExe = Resolve-Path (Join-Path $repo $DesignerExe)
$outFull = Join-Path $repo $OutDir
if (-not (Test-Path $outFull)) { New-Item -ItemType Directory -Path $outFull | Out-Null }

function Copy-Tree($rel) {
    $src = Join-Path $repo $rel
    if (-not (Test-Path $src)) { throw "required deployment source missing: $src" }
    $dst = Join-Path $outFull $rel
    New-Item -ItemType Directory -Force -Path $dst | Out-Null
    Copy-Item -Recurse -Force "$src\*" $dst
}

Write-Host "==> Deploying Huayan Gateway to $outFull"
Copy-Item -Force $runtimeExe $outFull
Copy-Item -Force $designerExe $outFull

# Native deps not resolved by windeployqt (paho MQTT).
$runtimeBin = Split-Path $runtimeExe
foreach ($dll in @("paho-mqtt3a.dll","paho-mqtt3c.dll","paho-mqtt3as.dll","paho-mqtt3cs.dll")) {
    $p = Join-Path $runtimeBin $dll
    if (Test-Path $p) { Copy-Item -Force $p $outFull }
}

# Shipped canonical schemas + reference projects (so a normal user publishes without env).
Copy-Tree $Schemas
Copy-Tree $Projects

# Qt runtime + QML deps for both products.
$deployTool = Join-Path $QtBin "windeployqt.exe"
if (-not (Test-Path $deployTool)) { throw "missing windeployqt: $deployTool" }
& $deployTool --dir "$outFull" "$runtimeExe" "$designerExe" | Out-Null
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed (exit=$LASTEXITCODE); bundle is invalid" }
foreach ($rel in @("HuayanRuntime.exe", "HuayanDesigner.exe", "schemas/project-document.schema.json")) {
    if (-not (Test-Path (Join-Path $outFull $rel))) {
        throw "incomplete bundle: missing $rel"
    }
}
$projectDir = Join-Path $outFull $Projects
if (-not (Get-ChildItem -LiteralPath $projectDir -Filter "*.hy" -File -ErrorAction SilentlyContinue | Select-Object -First 1)) {
    throw "incomplete bundle: no canonical .hy projects in $projectDir"
}

Write-Host "==> Installed tree:"
Get-ChildItem $outFull -Recurse -File | Select-Object -First 40 | ForEach-Object { "   $($_.FullName.Replace($outFull,'<install>'))" }
Write-Host "==> Portable directory prepared: $outFull (not yet a verified D1 installer)"
