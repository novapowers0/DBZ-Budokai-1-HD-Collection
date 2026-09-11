# DBZ Budokai 1 HD Collection - release packaging script
# Assembles the standalone release folder and its ZIP:
#   <stage>/
#     dbz1.exe                    <- recompiled game + launcher + mod system
#     rexruntime.dll, rexgpu-xenos.dll, amd_fidelityfx_dx12.dll, TracyClient.dll
#     mod center hd/              <- Model pipeline toolkit (runtime subset)
#     tools/                      <- xbcompress/xbdecompress + DLLs
#     mods/                       <- empty, with README
#     RELEASE_README.md, README_PRIMER_ARRANQUE.txt, MODDING_README.md, baserom.md
#   <version>.zip
#
# Usage:
#   powershell -ExecutionPolicy Bypass -File tools\make_release.ps1 [-Version v1.0.0] [-OutDir <path>]
#
# The version defaults to the one in src/version.rc (VERSION_MAJOR/MINOR/PATCH,
# the single source of truth); pass -Version to override.

param(
    [string]$Version = "",
    [string]$OutDir = ""
)

$ErrorActionPreference = "Stop"
# root = the project tree (parent of tools/). Works both at the project root and
# inside the published github/ mirror (if built there).
$root = Split-Path -Parent $PSScriptRoot

# --- version (single source of truth: src/version.rc) -------------------
if ($Version -eq "") {
    $rc = Get-Content -LiteralPath (Join-Path $root "src\version.rc")
    $maj = ($rc | Select-String 'VERSION_MAJOR\s+(\d+)' | ForEach-Object { $_.Matches[0].Groups[1].Value } | Select-Object -First 1)
    $min = ($rc | Select-String 'VERSION_MINOR\s+(\d+)' | ForEach-Object { $_.Matches[0].Groups[1].Value } | Select-Object -First 1)
    $pat = ($rc | Select-String 'VERSION_PATCH\s+(\d+)' | ForEach-Object { $_.Matches[0].Groups[1].Value } | Select-Object -First 1)
    if (-not $maj -or -not $min -or -not $pat) {
        throw "No se pudo leer la version de src\version.rc"
    }
    $Version = "v$maj.$min.$pat"
}
Write-Output "Version de release: $Version"

# --- locations ----------------------------------------------------------
$build     = Join-Path $root "out\build\win-amd64-release"
$modcenter = Join-Path $root "mod center hd"
$toolsDir  = Join-Path $root "tools"
if ($OutDir -eq "") { $OutDir = Join-Path $root "release-stage" }

# --- inputs -------------------------------------------------------------
$core = Join-Path $build "dbz1.exe"
if (-not (Test-Path -LiteralPath $core)) { throw "Falta $core (compila primero el proyecto)" }

$dlls = @("rexruntime.dll", "rexgpu-xenos.dll", "amd_fidelityfx_dx12.dll", "TracyClient.dll")

# Model pipeline runtime subset (mirrors the shipped bundle).
$mch_files = @(
    "launcher_mod_pipeline.py",
    "paths.py",
    "characters_db.py",
    "skin_colors.py"
)
$mch_subfiles = @(
    "swaps\swap_b1.py",
    "conversores\install_b3_to_b1.py",
    "conversores\port_b3_to_b1_v2.py",
    "analizadores\extract_amb_awo.py"
)
$mch_tools = @("xbcompress.exe", "xbdecompress.exe", "MSVCP71.dll", "MSVCR71.dll", "xbdm.dll")

# --- stage --------------------------------------------------------------
if (Test-Path -LiteralPath $OutDir) {
    Remove-Item -LiteralPath $OutDir -Recurse -Force
}
New-Item -ItemType Directory -Path $OutDir | Out-Null

Copy-Item -LiteralPath $core (Join-Path $OutDir "dbz1.exe")
foreach ($dll in $dlls) {
    $from = Join-Path $build $dll
    if (-not (Test-Path -LiteralPath $from)) {
        $from = Join-Path $root "rexglue\bin\$dll"
    }
    if (-not (Test-Path -LiteralPath $from)) {
        $from = Join-Path $root "github\$dll"
    }
    if (Test-Path -LiteralPath $from) {
        Copy-Item -LiteralPath $from (Join-Path $OutDir $dll)
    } else {
        Write-Warning "No se encontro '$dll' - omitido"
    }
}

# Model pipeline toolkit (runtime subset)
if (Test-Path -LiteralPath $modcenter) {
    $mcd = Join-Path $OutDir "mod center hd"
    New-Item -ItemType Directory -Path $mcd | Out-Null
    foreach ($f in $mch_files) {
        $from = Join-Path $modcenter $f
        if (Test-Path -LiteralPath $from) { Copy-Item -LiteralPath $from (Join-Path $mcd $f) }
    }
    foreach ($f in $mch_subfiles) {
        $from = Join-Path $modcenter $f
        if (Test-Path -LiteralPath $from) {
            $dest = Join-Path $mcd $f
            New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
            Copy-Item -LiteralPath $from $dest
        } else {
            Write-Warning "Falta el script del pipeline '$f'"
        }
    }
}

# XDK compression tools (the pipeline needs them next to the exe).
$toolkit_dir = Join-Path $OutDir "tools"
New-Item -ItemType Directory -Path $toolkit_dir -Force | Out-Null
foreach ($t in $mch_tools) {
    $from = Join-Path $toolsDir $t
    if (Test-Path -LiteralPath $from) {
        Copy-Item -LiteralPath $from (Join-Path $toolkit_dir $t)
    } else {
        Write-Warning "No se encontro 'tools\$t' - omitido"
    }
}

# Mods folder (empty, documented)
$mods_dir = Join-Path $OutDir "mods"
New-Item -ItemType Directory -Path $mods_dir | Out-Null
Set-Content -LiteralPath (Join-Path $mods_dir "README.md") -Value (
    "Coloca aqui tus mods. Cada mod en su carpeta: mods/<nombre>/ con manifest.txt.`n" +
    "Mas informacion en MODDING_README.md y en la pestana Mods del launcher.")

# Docs for the end user.
foreach ($f in @("RELEASE_README.md", "README_PRIMER_ARRANQUE.txt", "MODDING_README.md", "baserom.md")) {
    $from = Join-Path $root "github\$f"
    if (-not (Test-Path -LiteralPath $from)) { $from = Join-Path $root $f }
    if (Test-Path -LiteralPath $from) { Copy-Item -LiteralPath $from (Join-Path $OutDir $f) }
}

# --- zip ----------------------------------------------------------------
$zipDir = Join-Path $root "github"
if (-not (Test-Path -LiteralPath $zipDir)) { $zipDir = $root }
$zip = Join-Path $zipDir "DBZ-Budokai-1-HD-Collection-$Version.zip"
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
Compress-Archive -Path (Join-Path $OutDir "*") -DestinationPath $zip -CompressionLevel Optimal

Write-Output "Release '$Version' montada en:"
Write-Output "  $OutDir"
Write-Output "  $zip ($((Get-Item $zip).Length) B)"
