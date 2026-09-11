# DBZ Budokai 1 HD Collection - release verification script
# Checks the staged release folder before publishing:
#   - dbz1.exe VERSIONINFO matches src/version.rc,
#   - the required runtime DLLs are present,
#   - the Model pipeline toolkit + tools are present,
#   - mods/ is empty (only README),
#   - no game assets (xex/afs) leaked into the stage,
#   - the ZIP does not contain game assets.
#
# Usage:
#   powershell -ExecutionPolicy Bypass -File tools\verify_release.ps1 [-Stage <path>]

param(
    [string]$Stage = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if ($Stage -eq "") { $Stage = Join-Path $root "release-stage" }

$errors = 0
function Fail($msg) { Write-Output "  [FAIL] $msg"; $script:errors++ }
function Ok($msg)   { Write-Output "  [ OK ] $msg" }

Write-Output "Verificando stage: $Stage"
if (-not (Test-Path -LiteralPath $Stage)) {
    Write-Output "  [FAIL] El stage no existe. Ejecuta make_release.ps1 primero."
    exit 1
}

# Version from src/version.rc
$rc = Get-Content -LiteralPath (Join-Path $root "src\version.rc")
$ver = ($rc | Select-String 'DBZ1_VERSION_STR\s+"([^"]+)"' | ForEach-Object { $_.Matches[0].Groups[1].Value } | Select-Object -First 1)
Write-Output "Version esperada: $ver"

# exe VERSIONINFO
$exe = Join-Path $Stage "dbz1.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    Fail "Falta dbz1.exe"
} else {
    $fi = (Get-Item -LiteralPath $exe).VersionInfo
    if ($fi.FileVersion -eq "$ver.0" -or $fi.FileVersion -eq $ver) {
        Ok "dbz1.exe FileVersion = $($fi.FileVersion)"
    } else {
        Fail "dbz1.exe FileVersion = '$($fi.FileVersion)' (esperado $ver)"
    }
}

# Runtime DLLs
foreach ($dll in @("rexruntime.dll", "rexgpu-xenos.dll", "amd_fidelityfx_dx12.dll", "TracyClient.dll")) {
    if (Test-Path -LiteralPath (Join-Path $Stage $dll)) { Ok "$dll" } else { Fail "Falta $dll" }
}

# Model pipeline toolkit
foreach ($f in @("mod center hd\launcher_mod_pipeline.py",
                 "mod center hd\paths.py",
                 "mod center hd\characters_db.py",
                 "mod center hd\skin_colors.py",
                 "mod center hd\swaps\swap_b1.py",
                 "mod center hd\conversores\install_b3_to_b1.py",
                 "mod center hd\conversores\port_b3_to_b1_v2.py",
                 "mod center hd\analizadores\extract_amb_awo.py",
                 "tools\xbcompress.exe", "tools\xbdecompress.exe",
                 "tools\MSVCP71.dll", "tools\MSVCR71.dll", "tools\xbdm.dll")) {
    if (Test-Path -LiteralPath (Join-Path $Stage $f)) { Ok $f } else { Fail "Falta $f" }
}

# Docs
foreach ($f in @("RELEASE_README.md", "README_PRIMER_ARRANQUE.txt", "MODDING_README.md", "baserom.md")) {
    if (Test-Path -LiteralPath (Join-Path $Stage $f)) { Ok $f } else { Fail "Falta $f" }
}

# mods/ empty (only README)
$mods = Join-Path $Stage "mods"
if (Test-Path -LiteralPath $mods) {
    $extra = Get-ChildItem -LiteralPath $mods -Recurse -File | Where-Object { $_.Name -ne "README.md" }
    if ($extra.Count -eq 0) { Ok "mods/ vacia" } else { Fail "mods/ contiene $($extra.Count) archivos" }
} else { Fail "Falta la carpeta mods/" }

# No game assets leaked (match by extension; -Include is unreliable here).
$leaks = Get-ChildItem -LiteralPath $Stage -Recurse -File |
    Where-Object { $_.Extension -in @(".xex", ".afs", ".iso") }
if ($leaks.Count -eq 0) { Ok "sin assets del juego (xex/afs/iso)" } else { Fail "assets del juego en el stage: $($leaks.Count)" }

# Zip clean
$zip = Join-Path $root "github\DBZ-Budokai-1-HD-Collection-v$ver.zip"
if (-not (Test-Path -LiteralPath $zip)) { $zip = Join-Path $root "DBZ-Budokai-1-HD-Collection-v$ver.zip" }
if (-not (Test-Path -LiteralPath $zip)) { $zip = Join-Path $root "github\DBZ-Budokai-1-HD-Collection-$ver.zip" }
if (Test-Path -LiteralPath $zip) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $z = [System.IO.Compression.ZipFile]::OpenRead($zip)
    $bad = $z.Entries | Where-Object { $_.Name -match '\.(xex|afs|iso|dmp)$' }
    $z.Dispose()
    if ($bad.Count -eq 0) { Ok "zip sin assets" } else { Fail "zip contiene $($bad.Count) assets" }
} else {
    Write-Output "  [skip] zip no encontrado ($zip)"
}

Write-Output ""
if ($errors -eq 0) {
    Write-Output "RESULTADO: OK (0 fallos)"
    exit 0
} else {
    Write-Output "RESULTADO: $errors fallo(s)"
    exit 1
}
