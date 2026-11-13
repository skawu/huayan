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
    if (-not (Test-Path $src)) { Write-Warning "missing $src"; return }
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
& "$QtBin\windeployqt.exe" --dir "$outFull" "$runtimeExe" "$designerExe" | Out-Null

Write-Host "==> Installed tree:"
Get-ChildItem $outFull -Recurse -File | Select-Object -First 40 | ForEach-Object { "   $($_.FullName.Replace($outFull,'<install>'))" }
Write-Host "==> Done. Binaries, Qt deps, schemas and projects are in $outFull"
