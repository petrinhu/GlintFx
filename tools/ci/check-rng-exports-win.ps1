# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# check-rng-exports-win.ps1 - Windows counterpart of tests/tools/check_rng_exports.py (RNG-COMPILED-FN,
# GODS_LAWS.md GL-04, GL-20, GL-40). Three checks in one script, each registered as a ctest on Windows
# (rng_export_symbols_win_test, rng_mode_symbols_win_test) and paired with the Linux twin by alias
# (tests/parity_aliases.txt):
#
#   -Modo <compartilhado|estatico> -BuildDir <path>
#       compartilhado: glintfx.dll, dumpbin /exports - every generator symbol is exported, one by one.
#       estatico:      glintfx.lib, dumpbin /linkermember:1 - the same public symbols are defined.
#   -HeaderOnly -ObjList <file>
#       the header-only objects (one object path per line, written at generate time by file(GENERATE))
#       emit every copy under rng_header_only, and define no compiled name (dumpbin /symbols).
#   -SelfTest
#       positive, negative and empty-sweep controls, over synthetic dumpbin text, for every check.
#
# Every real run runs the selftest first, so a broken counter cannot pass a real artifact (GL-40).
#
# DECLARED LIMITATION (GL-04): written on a machine with no Windows, no MSVC and no pwsh. The selftest
# proves the counting mechanism on synthetic text only; the real artifacts are proven by the Windows
# CI legs (shared and static) of the same run.

param(
    [Parameter(ParameterSetName = "Exports", Mandatory = $true)][ValidateSet("compartilhado", "estatico")][string]$Modo,
    [Parameter(ParameterSetName = "Exports", Mandatory = $true)][string]$BuildDir,
    [Parameter(ParameterSetName = "HeaderOnly", Mandatory = $true)][switch]$HeaderOnly,
    [Parameter(ParameterSetName = "HeaderOnly", Mandatory = $true)][string]$ObjList,
    [Parameter(ParameterSetName = "SelfTest", Mandatory = $true)][switch]$SelfTest
)

$ErrorActionPreference = "Stop"

# Each entry is a name and the marks of its signature: a line counts for the entry only when it has
# the decorated name AND every mark, so one overload never stands in for another. The marks are the
# generator parameter and, for the weighted draw, the constness and element of the span
# ($$CBI = const unsigned int, $$CBM = const float).
$Pcg = 'Ugltfx_pcg32@'
$Xoshiro = 'Ugltfx_xoshiro256ss@'

function New-Entry([string]$Name, [string[]]$Marks) {
    return [pscustomobject]@{ Name = $Name; Marks = @($Marks) }
}

$PublicEntries = @()
foreach ($n in @(
        "gltfx_pcg32_next", "gltfx_pcg32_seeded", "gltfx_splitmix64_next", "gltfx_seed_derive",
        "gltfx_xoshiro256ss_seeded", "gltfx_xoshiro256ss_next", "gltfx_xoshiro256ss_jump",
        "gltfx_pcg32_to_bytes", "gltfx_pcg32_from_bytes", "gltfx_splitmix64_to_bytes",
        "gltfx_splitmix64_from_bytes", "gltfx_xoshiro256ss_to_bytes", "gltfx_xoshiro256ss_from_bytes")) {
    $PublicEntries += New-Entry $n @()
}
$UnguardedEntries = @()
$GuardEntries = @()
$TemplateEntries = @()
foreach ($generator in @($Pcg, $Xoshiro)) {
    foreach ($n in @("gltfx_rng_f32_unit", "gltfx_rng_f64_unit")) { $PublicEntries += New-Entry $n @($generator) }
    foreach ($span in @('$$CBI', '$$CBM')) {
        $PublicEntries += New-Entry "gltfx_rng_weighted_index" @($generator, $span)
    }
    foreach ($n in @("u32_below", "u64_below", "bernoulli", "i32_between", "i64_between")) {
        $UnguardedEntries += New-Entry "rng_${n}_unguarded" @($generator)
        $GuardEntries += New-Entry "gltfx_rng_$n" @($generator)
    }
    $TemplateEntries += New-Entry "gltfx_rng_shuffle" @($generator)
}
$Expected = $PublicEntries.Count + $UnguardedEntries.Count
$ExpectedHeaderOnly = $Expected + $GuardEntries.Count + $TemplateEntries.Count

# MSVC decoration of the compiled symbols: glintfx::name is ?name@glintfx@@..., glintfx::detail::name
# is ?name@detail@glintfx@@... The "@@" after the namespace keeps a name from matching a longer one.
function Get-CompiledEntries() {
    $entries = @()
    foreach ($e in $PublicEntries) { $entries += New-Entry "?$($e.Name)@glintfx@@" $e.Marks }
    foreach ($e in $UnguardedEntries) { $entries += New-Entry "?$($e.Name)@detail@glintfx@@" $e.Marks }
    return $entries
}

# The header-only copies live in the inline namespace rng_header_only: ?name@rng_header_only@...
# A template instance is ??$name@<arguments>@rng_header_only@glintfx@@...
function Get-HeaderOnlyEntries() {
    $entries = @()
    foreach ($e in ($PublicEntries + $UnguardedEntries + $GuardEntries)) {
        $entries += New-Entry "?$($e.Name)@rng_header_only@" $e.Marks
    }
    foreach ($e in $TemplateEntries) {
        $entries += New-Entry ('??$' + $e.Name + '@') (@($e.Marks) + '@rng_header_only@glintfx@@')
    }
    return $entries
}

# A defined symbol in dumpbin /symbols is External in a real section (SECTx). UNDEF is a reference.
function Test-DefinedLine([string]$Line) {
    return ($Line -match '\bSECT[0-9A-Fa-f]+\b') -and ($Line -match '\bExternal\b')
}

function Test-Entry([string]$Line, $Entry) {
    if (-not $Line.Contains($Entry.Name)) { return $false }
    foreach ($mark in $Entry.Marks) { if (-not $Line.Contains($mark)) { return $false } }
    return $true
}

# A compiled name by any signature, or a shuffle instance outside the header-only namespace.
function Test-Leak([string]$Line) {
    foreach ($e in (Get-CompiledEntries)) { if ($Line.Contains($e.Name)) { return $true } }
    return $Line.Contains('??$gltfx_rng_shuffle@') -and (-not $Line.Contains('@rng_header_only@glintfx@@'))
}

# The entries that no line satisfies. A duplicated match still counts one entry.
function Get-MissingEntries([string[]]$Lines, $Entries) {
    $missing = @()
    foreach ($entry in $Entries) {
        if (@($Lines | Where-Object { Test-Entry $_ $entry }).Count -eq 0) { $missing += $entry }
    }
    return $missing
}

# What a failed run prints: each missing entry and the lines that carry its name, so the next commit
# can fix the marks from the log alone.
function Write-Missing([string[]]$Lines, $Entries) {
    foreach ($entry in (Get-MissingEntries $Lines $Entries)) {
        Write-Host "check-rng-exports-win.ps1: falta $($entry.Name) [$($entry.Marks -join ', ')]"
        foreach ($line in @($Lines | Where-Object { $_.Contains($entry.Name) })) { Write-Host "  candidata: $line" }
    }
}

# Returns a message when the count is wrong, $null when it is right (GL-40: zero and fewer fail).
function Get-CountError([int]$Found, [int]$Count, [string]$What) {
    if ($Found -eq 0) { return "0 de $Count simbolos do sorteio ($What): a funcao nao esta compilada/exportada" }
    if ($Found -ne $Count) { return "achou $Found de $Count simbolos do sorteio ($What)" }
    return $null
}

function Get-ExportsError([string[]]$Lines, [string]$What) {
    $found = $Expected - @(Get-MissingEntries $Lines (Get-CompiledEntries)).Count
    return Get-CountError $found $Expected $What
}

function Get-HeaderOnlyError([string[]]$Lines) {
    $defined = @($Lines | Where-Object { Test-DefinedLine $_ })
    $leaks = @($defined | Where-Object { Test-Leak $_ })
    if ($leaks.Count -gt 0) {
        return "os objetos so-cabecalho definem nomes compilados: " + ($leaks -join "; ")
    }
    $found = $ExpectedHeaderOnly - @(Get-MissingEntries $defined (Get-HeaderOnlyEntries)).Count
    return Get-CountError $found $ExpectedHeaderOnly "copias so-cabecalho sob rng_header_only"
}

# A synthetic line of one entry: its name followed by its marks.
function Get-SyntheticText($Entry) {
    return $Entry.Name + ($Entry.Marks -join '')
}

function Invoke-SelfTest() {
    $failures = @()

    # Exports and linkermember share the counter: a DLL export line and an archive member line.
    $compiled = @(Get-CompiledEntries)
    $exportPos = @($compiled | ForEach-Object { "      1    0 00012345 $(Get-SyntheticText $_)x" })
    $memberPos = @($compiled | ForEach-Object { "    $(Get-SyntheticText $_)YAXXZ" })
    $exportNeg = @($exportPos | Select-Object -First ($compiled.Count - 1))
    if ($null -ne (Get-ExportsError $exportPos "controle positivo, exports")) { $failures += "exports positivo reprovou" }
    if ($null -ne (Get-ExportsError $memberPos "controle positivo, linkermember")) { $failures += "linkermember positivo reprovou" }
    if ($null -eq (Get-ExportsError $exportNeg "controle negativo, exports")) { $failures += "exports com um a menos aprovou" }
    if ($null -eq (Get-ExportsError @() "varredura vazia, exports")) { $failures += "exports varredura vazia aprovou" }
    # The overload control: the float-span overload of one generator is missing, the name stays.
    $overload = @($compiled | Where-Object {
            -not (($_.Marks -contains $Xoshiro) -and ($_.Marks -contains '$$CBM'))
        } | ForEach-Object { "    $(Get-SyntheticText $_)YAXXZ" })
    if ($null -eq (Get-ExportsError $overload "controle de sobrecarga")) { $failures += "sobrecarga ausente aprovou" }

    # Header-only: defined copies, one per entry; UNDEF references must not count.
    $header = @(Get-HeaderOnlyEntries)
    $defPos = @($header | ForEach-Object { "003 00000000 SECT4  notype ()    External     | $(Get-SyntheticText $_)YAXXZ" })
    $defNeg = @($defPos | Select-Object -First ($header.Count - 1))
    $templateLeak = '006 00000000 SECT6  notype ()    External     | ??$gltfx_rng_shuffle@V?$span@H@std@@@glintfx@@YAXXZ'
    if ($null -eq (Get-HeaderOnlyError (@($defPos) + $templateLeak))) { $failures += "so-cabecalho com template compilado passou (vazamento)" }
    $leakLine = "004 00000000 SECT5  notype ()    External     | ?gltfx_pcg32_next@glintfx@@YAXXZ"
    $undefLine = "005 00000000 UNDEF  notype ()    External     | ?gltfx_pcg32_next@glintfx@@YAXXZ"
    if ($null -ne (Get-HeaderOnlyError $defPos)) { $failures += "so-cabecalho positivo reprovou" }
    if ($null -eq (Get-HeaderOnlyError $defNeg)) { $failures += "so-cabecalho com um a menos aprovou" }
    if ($null -eq (Get-HeaderOnlyError (@($defPos) + $leakLine))) { $failures += "so-cabecalho com nome compilado definido passou (vazamento)" }
    if ($null -ne (Get-HeaderOnlyError (@($defPos) + $undefLine))) { $failures += "so-cabecalho contou referencia UNDEF como vazamento" }
    if ($null -eq (Get-HeaderOnlyError @())) { $failures += "so-cabecalho varredura vazia aprovou" }

    if ($failures.Count -gt 0) {
        foreach ($f in $failures) { Write-Error "check-rng-exports-win.ps1 selftest: $f" }
        return 1
    }
    Write-Host "check-rng-exports-win.ps1 selftest: controles ok (exports, linkermember e so-cabecalho: positivo, negativo, varredura vazia; sobrecarga ausente; vazamentos e UNDEF)"
    return 0
}

if ($SelfTest) { exit (Invoke-SelfTest) }

# The real run proves the mechanism first, so a broken counter cannot pass a real artifact.
if ((Invoke-SelfTest) -ne 0) { exit 1 }

$dumpbin = (Get-Command dumpbin.exe -ErrorAction Stop).Source

if ($HeaderOnly) {
    $objs = @(Get-Content -LiteralPath $ObjList | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne "" })
    if ($objs.Count -eq 0) {
        Write-Error "check-rng-exports-win.ps1: lista de objetos vazia em $ObjList (GL-40: nada para ler e reprova)"
        exit 1
    }
    $lines = @()
    foreach ($obj in $objs) {
        if (-not (Test-Path -LiteralPath $obj -PathType Leaf)) {
            Write-Error "check-rng-exports-win.ps1: objeto nao existe: $obj"
            exit 1
        }
        $out = @(& $dumpbin /symbols $obj 2>&1 | ForEach-Object { "$_" })
        if ($LASTEXITCODE -ne 0) {
            Write-Error "check-rng-exports-win.ps1: dumpbin /symbols falhou ($LASTEXITCODE) sobre $obj"
            exit 1
        }
        $lines += $out
    }
    $err = Get-HeaderOnlyError $lines
    if ($err) {
        Write-Missing @($lines | Where-Object { Test-DefinedLine $_ }) (Get-HeaderOnlyEntries)
        Write-Error "check-rng-exports-win.ps1: $err"
        exit 1
    }
    Write-Host "check-rng-exports-win.ps1: $ExpectedHeaderOnly de $ExpectedHeaderOnly copias so-cabecalho sob rng_header_only, sem nome compilado ($($objs.Count) objetos)"
    exit 0
}

if ($Modo -eq "compartilhado") {
    $artifact = Get-ChildItem -LiteralPath $BuildDir -Recurse -Filter "glintfx.dll" | Select-Object -First 1
    $flag = "/exports"
} else {
    $artifact = Get-ChildItem -LiteralPath $BuildDir -Recurse -Filter "glintfx.lib" | Select-Object -First 1
    $flag = "/linkermember:1"
}
if (-not $artifact) {
    Write-Error "check-rng-exports-win.ps1: nao achei o artefato do modo $Modo sob $BuildDir"
    exit 1
}
$lines = @(& $dumpbin $flag $artifact.FullName 2>&1 | ForEach-Object { "$_" })
if ($LASTEXITCODE -ne 0) {
    Write-Error "check-rng-exports-win.ps1: dumpbin $flag falhou ($LASTEXITCODE) sobre $($artifact.FullName)"
    exit 1
}
$err = Get-ExportsError $lines "modo $Modo"
if ($err) {
    Write-Missing $lines (Get-CompiledEntries)
    Write-Error "check-rng-exports-win.ps1: $err"
    exit 1
}
Write-Host "check-rng-exports-win.ps1: $Expected de $Expected simbolos do sorteio definidos ($Modo, dumpbin $flag)"
exit 0
