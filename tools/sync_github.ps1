# DBZ Budokai 1 HD Collection - sync project tree into the github/ repo mirror.
# Copies the source, build files, docs and tooling from the working project
# root into github/ (the published repository). Git-managed metadata (.git,
# LICENSE, README*.md, patches/, etc.) is left untouched.
#
# Usage:
#   powershell -ExecutionPolicy Bypass -File tools\sync_github.ps1 [-WhatIfOnly]

param(
    [switch]$WhatIfOnly
)

$ErrorActionPreference = "Stop"
$root  = Split-Path -Parent $PSScriptRoot
$dest  = Join-Path $root "github"
if (-not (Test-Path -LiteralPath $dest)) { throw "No existe $dest" }

$robocopy = @()
# /E  recurse incl. empty, /NFL /NDL quiet, /NJH /NJS no headers, /XF excludes
$flags = @("/E", "/NFL", "/NDL", "/NJH", "/NJS", "/R:1", "/W:1", "/XD", "__pycache__", ".git")

function Sync($rel) {
    $src = Join-Path $root $rel
    if (-not (Test-Path -LiteralPath $src)) { Write-Output "  [skip] $rel (no existe)"; return }
    $dst = Join-Path $dest $rel
    Write-Output "  sync $rel"
    if (-not $WhatIfOnly) {
        & robocopy $src $dst @flags | Out-Null
        if ($LASTEXITCODE -ge 8) { throw "robocopy fallo en $rel ($LASTEXITCODE)" }
    }
}

Write-Output "Sincronizando proyecto -> github/"

# Source + build files
Sync "src"
Sync "CMakeLists.txt"
Sync "CMakePresets.json"
Sync "dbz1_config.toml"
Sync "dbz1_manifest.toml"

# Tooling + pipeline
Sync "tools"
# mod center hd: only the runtime subset used by the Model pipeline (the working
# project carries ~1.7 GB of analysis tooling that must NOT go into the repo).
$mch_rel = @(
    "launcher_mod_pipeline.py", "paths.py", "characters_db.py", "skin_colors.py",
    "swaps\swap_b1.py",
    "conversores\install_b3_to_b1.py", "conversores\port_b3_to_b1_v2.py",
    "analizadores\extract_amb_awo.py"
)
foreach ($f in $mch_rel) {
    $src = Join-Path $root "mod center hd\$f"
    if (Test-Path -LiteralPath $src) {
        $dst = Join-Path $dest "mod center hd\$f"
        New-Item -ItemType Directory -Path (Split-Path -Parent $dst) -Force | Out-Null
        Write-Output "  copy mod center hd\$f"
        if (-not $WhatIfOnly) { Copy-Item -LiteralPath $src $dst -Force }
    }
}

# Docs + agent notes
Sync "docs"
Sync "AGENTS.md"

# Release docs (curated in github/, but keep in sync from root when present)
foreach ($f in @("RELEASE_README.md", "README.md", "README_EN.md", "README_PRIMER_ARRANQUE.txt", "MODDING_README.md", "baserom.md")) {
    $src = Join-Path $root $f
    if (Test-Path -LiteralPath $src) {
        Write-Output "  copy $f"
        if (-not $WhatIfOnly) { Copy-Item -LiteralPath $src (Join-Path $dest $f) -Force }
    }
}

Write-Output "Hecho."
