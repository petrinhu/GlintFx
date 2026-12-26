# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# check-rng-exports-win.ps1 - Windows counterpart of tests/tools/check_rng_exports.py (RNG-COMPILED-FN,
# GODS_LAWS.md GL-20, GL-40). The DLL must export the 18 generator symbols: the 15 public functions
# under glintfx:: and the 3 internal *_unguarded bodies under glintfx::detail::.
#
# DECLARED LIMITATION (same shape as check-exports-win.ps1): written without running dumpbin.exe on
# this machine (no Windows, no MSVC, and no pwsh here). -SelfTest proves the counting mechanism on
# synthetic dumpbin text only; the real glintfx.dll is proven by the Windows CI server, shared leg.
#
# Usage:
#   check-rng-exports-win.ps1 -BuildDir <path>
#   check-rng-exports-win.ps1 -SelfTest

param(
    [Parameter(ParameterSetName = "Real", Mandatory = $true)][string]$BuildDir,
    [Parameter(ParameterSetName = "SelfTest", Mandatory = $true)][switch]$SelfTest
)

$ErrorActionPreference = "Stop"

$PublicNames = @(
    "gltfx_pcg32_next", "gltfx_pcg32_seeded", "gltfx_splitmix64_next", "gltfx_seed_derive",
    "gltfx_xoshiro256ss_seeded", "gltfx_xoshiro256ss_next", "gltfx_xoshiro256ss_jump",
    "gltfx_rng_f32_unit", "gltfx_rng_f64_unit", "gltfx_pcg32_to_bytes", "gltfx_pcg32_from_bytes",
    "gltfx_splitmix64_to_bytes", "gltfx_splitmix64_from_bytes", "gltfx_xoshiro256ss_to_bytes",
    "gltfx_xoshiro256ss_from_bytes"
)
$UnguardedNames = @(
    "rng_u32_below_unguarded", "rng_u64_below_unguarded", "rng_bernoulli_unguarded"
)
$Expected = $PublicNames.Count + $UnguardedNames.Count

# MSVC decoration: a free function in glintfx:: is ?name@glintfx@@..., one in glintfx::detail:: is
# ?name@detail@glintfx@@... The "@@" after the namespace keeps a name from matching a longer one.
function Get-ExportPatterns() {
    $patterns = @()
    foreach ($n in $PublicNames) { $patterns += "?$n@glintfx@@" }
    foreach ($n in $UnguardedNames) { $patterns += "?$n@detail@glintfx@@" }
    return $patterns
}

# Counts how many of the 18 patterns appear in dumpbin /exports text. A missing or duplicated
# match is still one name found; the verdict compares the count with 18 (GL-40: zero and fewer fail).
function Get-FoundCount([string[]]$Lines) {
    $found = 0
    foreach ($pattern in (Get-ExportPatterns)) {
        if (@($Lines | Where-Object { $_.Contains($pattern) }).Count -gt 0) { $found++ }
    }
    return $found
}

function Invoke-SelfTest() {
    $patterns = Get-ExportPatterns
    $positive = @($patterns | ForEach-Object { "      1    0 00012345 $($_)x" })
    $negative = @($patterns | Select-Object -First ($patterns.Count - 1) | ForEach-Object { "      1    0 00012345 $($_)x" })
    $empty = @()
    $failures = @()
    if ((Get-FoundCount $positive) -ne $Expected) { $failures += "controle positivo: 18 nomes nao contados" }
    if ((Get-FoundCount $negative) -ne ($Expected - 1)) { $failures += "controle negativo: 17 nao contados" }
    if ((Get-FoundCount $empty) -ne 0) { $failures += "varredura vazia: contou simbolo do nada" }
    if ($failures.Count -gt 0) {
        foreach ($f in $failures) { Write-Error "check-rng-exports-win.ps1 selftest: $f" }
        return 1
    }
    Write-Host "check-rng-exports-win.ps1 selftest: 3 controles ok (positivo, negativo, varredura vazia)"
    return 0
}

if ($SelfTest) { exit (Invoke-SelfTest) }

# The real run proves the mechanism first, so a broken counter cannot pass a real DLL.
if ((Invoke-SelfTest) -ne 0) { exit 1 }

$dll = Get-ChildItem -LiteralPath $BuildDir -Recurse -Filter "glintfx.dll" | Select-Object -First 1
if (-not $dll) {
    Write-Error "check-rng-exports-win.ps1: nao achei glintfx.dll sob $BuildDir"
    exit 1
}

$dumpbin = (Get-Command dumpbin.exe -ErrorAction Stop).Source
$lines = @(& $dumpbin /exports $dll.FullName 2>&1 | ForEach-Object { "$_" })
if ($LASTEXITCODE -ne 0) {
    Write-Error "check-rng-exports-win.ps1: dumpbin falhou ($LASTEXITCODE) sobre $($dll.FullName)"
    exit 1
}

$found = Get-FoundCount $lines
if ($found -eq 0) {
    Write-Error "check-rng-exports-win.ps1: 0 de $Expected simbolos do sorteio na DLL: a funcao nao esta exportada"
    exit 1
}
if ($found -ne $Expected) {
    Write-Error "check-rng-exports-win.ps1: achou $found de $Expected simbolos do sorteio na DLL"
    exit 1
}
Write-Host "check-rng-exports-win.ps1: $found de $Expected simbolos do sorteio exportados pela DLL"
exit 0
