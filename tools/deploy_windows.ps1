# Portable dual-app staging for #1177 / #3097.
# CMake install rules are the packaging authority; this script does not copy a
# hand-picked subset of product DLLs or implement a second dependency manifest.
# This produces a candidate tree, NOT a verified installer or an acceptance PASS.
[CmdletBinding()]
param(
    [string]$RuntimeBuildDir = "build/win-msvc-debug-runtime-minimal",
    [string]$DesignerBuildDir = "build/win-msvc-debug-designer",
    [string]$OutDir = "install/Huayan-Gateway",
    [string]$Configuration = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

function Resolve-BuildDir([string]$relative) {
    $path = Join-Path $repo $relative
    if (-not (Test-Path -LiteralPath (Join-Path $path "CMakeCache.txt"))) {
        throw "CMake build directory missing configuration: $path"
    }
    return (Resolve-Path -LiteralPath $path).Path
}

function Get-CacheValue([string]$buildDir, [string]$key) {
    $cache = Join-Path $buildDir "CMakeCache.txt"
    $line = Get-Content -LiteralPath $cache | Where-Object { $_ -match ("^" + [regex]::Escape($key) + ":[^=]*=") } | Select-Object -First 1
    if (-not $line) { return "" }
    return ($line -split "=", 2)[1]
}

$runtimeBuild = Resolve-BuildDir $RuntimeBuildDir
$designerBuild = Resolve-BuildDir $DesignerBuildDir
$outFull = [System.IO.Path]::GetFullPath((Join-Path $repo $OutDir))
if ((Test-Path -LiteralPath $outFull) -and
    @(Get-ChildItem -LiteralPath $outFull -Force -ErrorAction Stop).Count -ne 0) {
    throw "Refusing to mix stale build artifacts: output must be empty: $outFull"
}
if (-not (Test-Path -LiteralPath $outFull)) {
    New-Item -ItemType Directory -Path $outFull -Force | Out-Null
}

$runtimeKit = Get-CacheValue $runtimeBuild "Qt6_DIR"
$designerKit = Get-CacheValue $designerBuild "Qt6_DIR"
if (-not $runtimeKit -or -not $designerKit -or $runtimeKit -ne $designerKit) {
    throw "Both executables must be built with the same known Qt6_DIR kit"
}
$runtimeType = Get-CacheValue $runtimeBuild "CMAKE_BUILD_TYPE"
$designerType = Get-CacheValue $designerBuild "CMAKE_BUILD_TYPE"
if ($runtimeType -and $designerType -and $runtimeType -ne $designerType) {
    throw "Mixed CMake build configurations: Runtime=$runtimeType Designer=$designerType"
}

# Both installs write into the SAME <prefix>/bin, and shared libraries are built
# once per scope. The `designer` scope forces HUAYAN_BUILD_MQTT=OFF, so its
# hy_adapters.dll is compiled with HUAYAN_MQTT_ADAPTER=0. Installing the Designer
# after the Runtime therefore silently replaced the real paho-backed adapter with
# a no-op one: the shipped Runtime logged "connecting via adapter" and never
# opened a socket (0 TCP accepts observed against a live broker).
#
# Two protections, both evidence-based rather than flag-based:
#   1) install the Designer FIRST so the Runtime's shared libraries win;
#   2) after staging, prove the staged shared libraries are byte-identical to the
#      Runtime build's own copies (see below).
$runtimeMqtt = Get-CacheValue $runtimeBuild "HUAYAN_BUILD_MQTT"
if (-not $Configuration -and $runtimeType) { $Configuration = $runtimeType }
if (-not $Configuration -and $designerType) { $Configuration = $designerType }
if (-not $Configuration) {
    throw "Specify -Configuration for multi-config CMake builds"
}

# All artifacts in one D1 tree MUST use the same release authority keys.
# CMake already configures the trust-root header; deployment must not mix a
# production Runtime with a DEV-key Designer or silently ship a DEV Release.
$runtimeTrust = (Get-CacheValue $runtimeBuild "HUAYAN_RELEASE_TRUST_DOMAIN").ToUpperInvariant()
$designerTrust = (Get-CacheValue $designerBuild "HUAYAN_RELEASE_TRUST_DOMAIN").ToUpperInvariant()
if ($runtimeTrust -notin @("DEV", "PRODUCTION") -or $designerTrust -ne $runtimeTrust) {
    throw "Mixed or unknown release trust domains: Runtime=$runtimeTrust Designer=$designerTrust"
}
if ($Configuration -in @("Release", "RelWithDebInfo", "MinSizeRel") -and
    $runtimeTrust -ne "PRODUCTION") {
    throw "Refusing to stage a shipping configuration with DEV test signing keys"
}
Write-Host "==> Release trust domain: $runtimeTrust"

$cmake = (Get-Command cmake -ErrorAction Stop).Source
# Designer FIRST, Runtime LAST: the Runtime owns the runtime-facing shared
# libraries (hy_adapters carries the paho session boundary) and must win the
# shared bin/ namespace. See the HUAYAN_BUILD_MQTT note above.
foreach ($build in @($designerBuild, $runtimeBuild)) {
    Write-Host "==> CMake install: $build ($Configuration)"
    & $cmake --install $build --prefix $outFull --config $Configuration
    if ($LASTEXITCODE -ne 0) {
        throw "CMake install failed (exit=$LASTEXITCODE): $build"
    }
}

# Prove the Runtime's shared libraries survived the second install instead of
# trusting install order alone: every DLL present in both the Runtime build's bin
# and the staged bin must be byte-identical.
$runtimeBin = Join-Path $runtimeBuild "bin"
if (Test-Path -LiteralPath $runtimeBin) {
    foreach ($dll in Get-ChildItem -LiteralPath $runtimeBin -Filter *.dll -File) {
        $staged = Join-Path $outFull ("bin/" + $dll.Name)
        if (-not (Test-Path -LiteralPath $staged)) { continue }
        $a = (Get-FileHash -LiteralPath $dll.FullName -Algorithm SHA256).Hash
        $b = (Get-FileHash -LiteralPath $staged -Algorithm SHA256).Hash
        if ($a -ne $b) {
            throw "Staged shared library does not match the Runtime build: $($dll.Name). A different scope overwrote it (check install order and HUAYAN_BUILD_MQTT)."
        }
    }
}

# The canonical install rules own the product DLLs, Qt plugins, QML and assets.
# Do not search or copy DLLs from the developer PATH as a fallback.
$required = @(
    "bin/HuayanDesigner.exe",
    "bin/HuayanRuntime.exe",
    "examples/projects/pump-station-monitoring-canonical.hy",
    "examples/projects/tank-level-monitoring-canonical.hy"
)
foreach ($relative in $required) {
    if (-not (Test-Path -LiteralPath (Join-Path $outFull $relative) -PathType Leaf)) {
        throw "Dual-app staging incomplete; required installed artifact missing: $relative"
    }
}
# The Designer resolves <install>/schemas from <install>/bin. Checking only
# that *some* schema exists could incorrectly pass without the canonical one.
$canonicalSchema = Join-Path $outFull "schemas/project-document.schema.json"
if (-not (Test-Path -LiteralPath $canonicalSchema -PathType Leaf)) {
    throw "Dual-app staging incomplete: canonical project-document schema is missing: $canonicalSchema"
}

# Independent final-stage secret guard. The install-time CMake guard
# remains in force, but the final combined staging tree is the delivery object:
# scan it AFTER both CMake install operations, including text assets that may
# have been introduced by either target. PEM private keys, encrypted key stores,
# or private key material in a textual sidecar must never enter a D1 archive.
$secretExtensions = @(".key", ".p12", ".pfx", ".jks", ".keystore")
$textExtensions = @(".pem", ".txt", ".json", ".yaml", ".yml", ".cfg", ".ini", ".conf", ".env", ".md")
$secretMarker = "-----BEGIN (?:EC |RSA |DSA |OPENSSH |ENCRYPTED )?PRIVATE KEY-----"
$stagedFiles = @(Get-ChildItem -LiteralPath $outFull -File -Recurse)
foreach ($file in $stagedFiles) {
    $extension = $file.Extension.ToLowerInvariant()
    if ($extension -in $secretExtensions) {
        throw "Refusing to stage a potential private-key container: $($file.FullName)"
    }
    if ($extension -in $textExtensions) {
        if ($file.Length -gt 2000000) {
            throw "Text-like delivery asset exceeds security scan limit: $($file.FullName)"
        }
        $content = [System.IO.File]::ReadAllText($file.FullName)
        if ($content -match $secretMarker) {
            throw "Refusing to stage embedded private-key material: $($file.FullName)"
        }
    }
}

# Deterministic evidence manifest after install; does not imply the apps run.
$manifestPath = Join-Path $outFull "PORTABLE_FILE_MANIFEST.sha256.txt"
$files = @(Get-ChildItem -LiteralPath $outFull -File -Recurse |
    Where-Object { $_.FullName -ne $manifestPath } |
    Sort-Object FullName)
$manifest = foreach ($f in $files) {
    $relative = $f.FullName.Substring($outFull.Length).TrimStart([char[]]"\/").Replace("\", "/")
    $sha = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$sha  $relative"
}
[System.IO.File]::WriteAllLines($manifestPath, [string[]]$manifest,
    [System.Text.UTF8Encoding]::new($false))
Write-Host "==> Staged $($files.Count) files at $outFull"
Write-Host "==> SHA256 manifest: $manifestPath"
Write-Host "==> CANDIDATE ONLY: clean-machine Windows startup, publish, Runtime and user trial NOT VERIFIED"
