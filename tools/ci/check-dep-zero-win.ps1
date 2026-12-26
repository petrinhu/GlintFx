# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# check-dep-zero-win.ps1 - Windows counterpart of tests/tools/check_dep_
# zero.sh sub-check (c) (the built artifact's own truth). Read
# check_dep_zero.sh's own header comment in full before touching this
# file - it is the specification this script ports, including the
# GODS_LAWS.md L-11 lesson ("no process per item scanned") it already
# paid for once.
#
# GAP THIS CLOSES (DEPZERO-PARITY-WIN, GODS_LAWS.md GL-04 reabertura por
# paridade, 03/09/2026): check_dep_zero.sh's sub-check (c) runs `readelf
# -d` on the Linux .so and never touches glintfx.dll - src/platform/
# win32/ (WIN-DISPLAY) links user32 (target_link_libraries(glintfx_
# library PRIVATE user32), src/platform/win32/CMakeLists.txt), and until
# that directory existed there was no Windows import table to inspect.
# There is one now, and it has never been read by anyone.
#
# TOOL: dumpbin.exe, part of the VC.Tools.x86.x64 MSVC component -
# MEASURED against actions/runner-images' own Windows2025-Readme.md
# (fetched 03/09/2026): "Microsoft.VisualStudio.Component.VC.Tools.x86.x64"
# 17.14.36510.44 is installed on windows-latest (= windows-2025). This is
# the EXACT component the workflow's own "Preparar ambiente do compilador
# (MSVC x64)" step already requires via `vswhere -requires
# Microsoft.VisualStudio.Component.VC.Tools.x86.x64` before it runs
# vcvarsall.bat x64 - dumpbin.exe lives in that same component's
# VC\Tools\MSVC\<ver>\bin\Hostx64\x64\ directory, which vcvarsall.bat
# prepends to PATH (exported to every later step via $env:GITHUB_ENV).
# No new environment preparation is added by this script - it relies
# entirely on the step that already runs earlier in the `windows` job.
#
# WHAT THIS PROVES: the DLL's import table (`dumpbin /imports`) names
# only DLLs on the closed IMPORT_ALLOWLIST below. An entry outside it
# means the binary links a third party - GODS_LAWS.md GL-07, dependency
# zero - and it does not matter whether check-dep-zero.sh's sibling
# scripts on the other four platforms would ever see it; this is the
# only place the Windows artifact's own truth is read.
#
# DECLARED LIMITATION (this fatia cannot close it - report to the
# orchestrator, not silently worked around): this script was written and
# reviewed for syntax without ever running dumpbin.exe, because this
# machine has no Windows and no MSVC. The parsing logic (Get-
# DumpbinImportedDlls below) is exercised by -SelfTest against SYNTHETIC
# text shaped exactly like documented `dumpbin /imports` output (docs.
# microsoft.com/cpp/build/reference/dumpbin-reference), never against a
# real dumpbin.exe run - that proves the PARSER, not the ALLOWLIST. The
# IMPORT_ALLOWLIST itself is derived from documentation (Microsoft's
# Universal CRT deployment article names the api-ms-win-crt-*.dll
# forwarder family; VCRUNTIME140.dll/VCRUNTIME140_1.dll/MSVCP140.dll are
# the default dynamic C++ runtime redistributables for this toolset) and
# from this tree's own win32/CMakeLists.txt (user32) and KERNEL32.dll
# (every PE image links it) - it has NEVER been measured against the
# real glintfx.dll the way NEEDED_ALLOWLIST in check_dep_zero.sh was
# measured live on 28/08/2026. THE FIRST REAL RED PROOF OF THIS GATE CAN
# ONLY HAPPEN ON THE SERVER: the first CI run of the `windows` job after
# this lands is the debut, and per GODS_LAWS.md D3 (no environment-
# variable escape hatch; the only legitimate fix is a conscious, reviewed
# edit of the allowlist below, cited in the commit) a legitimate CRT DLL
# this list does not yet name is expected to be the FIRST failure mode,
# not a design defect - exactly the same correction cycle
# SO_HEADER_ALLOWLIST in check_dep_zero.sh already went through twice
# (GODS_LAWS.md L-43) before it matched the real tree.
#
# Usage:
#   check-dep-zero-win.ps1 -Modo <compartilhado|estatico> -BuildDir <path>
#   check-dep-zero-win.ps1 -SelfTest
#
# Each function below does one thing (GODS_LAWS.md GL-17).

param(
    [Parameter(ParameterSetName = "Real", Mandatory = $true)][string]$Modo,
    [Parameter(ParameterSetName = "Real", Mandatory = $true)][string]$BuildDir,
    [Parameter(ParameterSetName = "SelfTest", Mandatory = $true)][switch]$SelfTest
)

$ErrorActionPreference = "Stop"

# Exact names: KERNEL32.dll (every PE image; unconditional), USER32.dll
# (src/platform/win32/CMakeLists.txt's own comment: "carries
# RegisterClassExW/CreateWindowExW/DestroyWindow/UnregisterClassW/
# DefWindowProcW/GetModuleHandleW - Win32 counts as system API for the
# dependency-zero rule, GODS_LAWS.md GL-07, same category as
# libwayland-client on Linux"), and the default MSVC dynamic C++ runtime
# redistributable DLLs for this toolset (VCRUNTIME140.dll,
# VCRUNTIME140_1.dll for the x64 SEH thunk, MSVCP140.dll, ucrtbase.dll -
# the last one covers a build where the Universal CRT resolves directly
# instead of through the api-ms-win-crt-*.dll forwarder family below).
#
# DEBUG-CRT-NAMES (05/09/2026, GODS_LAWS.md GL-07 - decisao do lider):
# job `windows-debug` (GATE-DEBUG) reprovou aqui na estreia dele porque
# esta lista so tinha as quatro DLLs acima SEM sufixo - as variantes de
# ENTREGA (Release). `cmake/GlintfxLibrary.cmake` fixa
# `MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"`, que
# em config Debug expande para `MultiThreadedDebugDLL` = a flag /MDd -
# o CRT DEBUG dinamico, MEDIDO no proprio cmake do projeto, nao
# suposto. Fonte oficial (learn.microsoft.com/cpp/windows/preparing-a-
# test-machine-to-run-a-debug-executable, consultada 05/09/2026):
# "Typically, debug versions of Visual C++ library DLLs have names
# that end in 'd'. For example, the debug version of vcruntime140.dll
# is named vcruntime140d.dll" - e a lista de redistribuiveis debug do
# proprio Visual Studio (learn.microsoft.com/visualstudio/releases/
# 2019/redistribution) nomeia exatamente os quatro pares abaixo. Isto
# NAO e uma categoria nova de dependencia: e' o MESMO componente do
# sistema que a lista ja aceita (a variante Release), na variante de
# depuracao - GODS_LAWS.md GL-07 trata Win32/CRT como API do sistema, e
# uma letra no nome nao muda a categoria. O proprio cabecalho deste
# arquivo ja previa exatamente este cenario como "the FIRST failure
# mode, not a design defect" antes de o job `windows-debug` sequer
# existir.
#
# SHELL32.dll/OLE32.dll/PROPSYS.dll (WIN-WINDOW fatia X-2, docs/plano-
# w6a-janela.md fatia 9, D-W6a-21, 05/09/2026): src/platform/win32/
# app_user_model_id.cpp's own three system libraries, none third-party
# (GODS_LAWS.md GL-07 treats the Win32 shell/COM/property-system surface
# as system API for the SAME reason USER32.dll already is above) - each
# one is the ONE DLL that exports the ONE Microsoft API this project's
# own app_user_model_id.hpp cites: SHGetPropertyStoreForWindow
# (shellapi.h, "Library Shell32.lib", "DLL Shell32.dll" per learn.
# microsoft.com/windows/win32/api/shellapi/nf-shellapi-
# shgetpropertystoreforwindow); CoInitializeEx/CoUninitialize/
# PropVariantClear (objbase.h, ole32.lib/ole32.dll, the standard COM
# runtime every Windows install ships); InitPropVariantFromString and
# PKEY_AppUserModel_ID's own storage (propvarutil.h/propkey.h,
# propsys.lib/propsys.dll, the Shell Property System component).
#
# OPENGL32.dll/GDI32.dll added by X-WGL (docs/plano-w6b-placa-e-laco.md
# fatia 4, D-W6b-3's own rule applied to Windows, GODS_LAWS.md GL-07,
# 06/09/2026): src/platform/win32/CMakeLists.txt now links `opengl32
# gdi32` (wgl_context_adapter.cpp/wgl_extension_loader.cpp/wgl_proc_
# address.cpp, this fatia's own three atoms) - opengl32.dll carries
# wglCreateContext/wglMakeCurrent/wglDeleteContext/wglGetProcAddress
# plus the GL 1.0/1.1 functions this fatia links directly (glGetString/
# glGetIntegerv, wgl_context_adapter.cpp's own header comment);
# gdi32.dll carries ChoosePixelFormat/SetPixelFormat/DescribePixel
# Format/SwapBuffers. Both ship with every Windows install (the Win32
# GDI/OpenGL surface, same category USER32.dll already sits in above) -
# neither is a third-party library, same reasoning this file's own
# header already applies to every other DLL on this list.
# GL-GPU-KIND (docs/plano-w6b-fatias-5b-revisao.md sec. 3/4.1, D-W6b-
# 37, GODS_LAWS.md GL-07): dxcore_adapter_enumeration.cpp's own DXCore
# COM enumeration reaches dxcore.dll ONLY through LoadLibraryW() +
# GetProcAddress("DXCoreCreateAdapterFactory") - never a static import,
# never dxcore.lib linked - so `dxcore.dll` is deliberately ABSENT from
# the list below (the same promise this file's own header already
# makes for opengl32.dll's own extension functions, one section
# above): a static import would make dxcore.dll a hard runtime
# dependency on every glintfx.dll, including on Windows builds older
# than version 2004 where it does not exist at all (D-W6b-37's own
# regra (1), "unknown" when the module fails to load).
$IMPORT_ALLOWLIST_EXACT = @(
    "KERNEL32.dll", "USER32.dll",
    "VCRUNTIME140.dll", "VCRUNTIME140_1.dll", "MSVCP140.dll", "ucrtbase.dll",
    "VCRUNTIME140D.dll", "VCRUNTIME140_1D.dll", "MSVCP140D.dll", "ucrtbased.dll",
    "SHELL32.dll", "ole32.dll", "propsys.dll",
    "OPENGL32.dll", "GDI32.dll"
)

# Prefix, case-insensitive: the Universal CRT API-set forwarder family
# (api-ms-win-crt-runtime-l1-1-0.dll, api-ms-win-crt-stdio-l1-1-0.dll,
# api-ms-win-crt-heap-l1-1-0.dll, ...) - documented at
# learn.microsoft.com/cpp/windows/universal-crt-deployment, the standard
# shape a dynamically-linked UCRT program imports on a default MSVC
# toolset instead of (or alongside) ucrtbase.dll directly.
$IMPORT_ALLOWLIST_PREFIX = "api-ms-win-crt-"

$IMPORT_ADVICE = "The DLL imports this library. Find the link flag or the source that pulled it in and REMOVE it. There is no allowlist fix for third-party linkage without the leader's order (GODS_LAWS.md GL-07) - if it is a legitimate CRT/OS DLL missing from this script's allowlist, that is a conscious, reviewed edit of tools/ci/check-dep-zero-win.ps1, cited in the commit, never an environment-variable escape hatch."

function Test-ImportedDllAllowed([string]$dllName) {
    foreach ($known in $IMPORT_ALLOWLIST_EXACT) {
        if ($dllName -ieq $known) { return $true }
    }
    return $dllName.ToLowerInvariant().StartsWith($IMPORT_ALLOWLIST_PREFIX)
}

# Parses `dumpbin /imports` text. Documented shape (learn.microsoft.com/
# cpp/build/reference/dumpbin-reference and every real sample this
# project's author has seen): each imported DLL introduces a line
# indented by exactly four spaces, holding ONLY the DLL name, followed by
# further-indented detail lines (hex addresses, ordinal/name entries) and
# a blank line before the next DLL block. A four-space-indented line
# ending in ".dll" (case-insensitive) and containing no other token IS a
# DLL-name header line under this shape; nothing else in the dump matches
# that exact indentation with that exact trailing token, because every
# deeper line carries additional content (a hex address, an ordinal, a
# name) after its own indent.
function Get-DumpbinImportedDlls([string[]]$dumpbinOutput) {
    $names = @()
    foreach ($line in $dumpbinOutput) {
        if ($line -match '^ {4}(\S+\.[Dd][Ll][Ll])\s*$') {
            $names += $matches[1]
        }
    }
    return $names
}

function Invoke-CheckDepZeroWin([string]$libraryPath) {
    if (-not (Test-Path $libraryPath)) {
        Write-Error "check-dep-zero-win.ps1: DLL not found: $libraryPath"
        exit 1
    }
    Write-Host "check-dep-zero-win.ps1: dumpbin /imports $libraryPath"
    $output = & dumpbin /imports $libraryPath
    if ($LASTEXITCODE -ne 0) {
        Write-Error "check-dep-zero-win.ps1: dumpbin /imports failed with code $LASTEXITCODE"
        exit 1
    }

    $imported = Get-DumpbinImportedDlls $output
    if ($imported.Count -eq 0) {
        # GODS_LAWS.md GL-40 (piso de varredura nao-vazia): every real PE
        # image imports at least KERNEL32.dll - zero parsed here means
        # the parser broke or dumpbin's output shape changed, never "a
        # clean binary".
        Write-Error "check-dep-zero-win.ps1: varredura vazia (0 imported DLLs parsed from $libraryPath) - GODS_LAWS.md GL-40. Either dumpbin's output shape changed or the parser in this file is broken; this is never a legitimate pass."
        exit 1
    }

    # PORTAO-MUDO (05/09/2026, GODS_LAWS.md L-36 "ferramenta que morre
    # no meio esconde cobertura perdida"): a versao anterior chamava
    # `Write-Error` dentro deste `foreach`, com `$ErrorActionPreference
    # = "Stop"` fixado no topo do arquivo - `Write-Error` deixa de ser
    # nao-terminante sob essa preferencia, entao a PRIMEIRA chamada (a
    # linha "PROHIBITED...") ja lancava excecao e abortava o script
    # ANTES do `foreach` rodar - MEDIDO ao vivo, GHA run 33986752839,
    # job "Windows - Debug": o log mostrava "PROHIBITED..." e nada mais,
    # nunca QUAL dll violou. Pior ainda nao medido mas certo pela mesma
    # causa: com mais de uma DLL proibida, so a primeira apareceria -
    # as demais ficariam invisiveis ate alguem consertar aquela e rodar
    # de novo, a MESMA familia do defeito que esta casa ja cataloga
    # (ferramenta que processa em lote e morre no meio esconde
    # cobertura perdida). `Write-Host` no lugar de `Write-Error` no
    # laco evita a terminacao prematura (nao le
    # $ErrorActionPreference); o `exit 1` no fim, fora do laco, ainda
    # reprova o `ctest` normalmente. Conta impressa SEMPRE, mesmo
    # quando zero violam (GODS_LAWS.md GL-40) - "encontrados" e o total
    # de DLLs importadas, "violaram" e' quantas delas, pra confirmar
    # que o laco andou ate' o fim e nao morreu no meio.
    $violations = @($imported | Where-Object { -not (Test-ImportedDllAllowed $_) })
    Write-Host "check-dep-zero-win.ps1: ${libraryPath}: $($imported.Count) DLL(s) importada(s) encontrada(s), $($violations.Count) violaram o allowlist"
    if ($violations.Count -gt 0) {
        Write-Host "check-dep-zero-win.ps1: PROHIBITED (GODS_LAWS.md GL-07 zero dependency):"
        foreach ($v in $violations) {
            Write-Host "  ${libraryPath}: $v"
            Write-Host "    -> $IMPORT_ADVICE"
        }
        exit 1
    }
    Write-Host "check-dep-zero-win.ps1: $($imported.Count) imported DLL(s) scanned in $libraryPath, all allowed: $($imported -join ', ')"
}

function Invoke-RealMode([string]$modo, [string]$buildDir) {
    if ($modo -eq "estatico") {
        # Same declared skip shape as check_dep_zero.sh's own sub-check
        # (c) under BUILD_SHARED_LIBS=OFF: a static .lib has no import
        # table to inspect - never a silent skip, always a printed
        # reason (GODS_LAWS.md GL-40).
        Write-Host "check-dep-zero-win.ps1: skipped - modo 'estatico' produces a static .lib, which has no dumpbin /imports table to inspect"
        return
    }
    $dll = Get-ChildItem -Recurse -Filter "glintfx.dll" -Path $buildDir -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $dll) {
        Write-Error "check-dep-zero-win.ps1: glintfx.dll not found under $buildDir (modo '$modo' should have built one)"
        exit 1
    }
    Invoke-CheckDepZeroWin $dll.FullName
}

# --- -SelfTest: proves the PARSER and the ALLOWLIST LOGIC against
# synthetic, documented-shape dumpbin text - never against a real
# dumpbin.exe run (this machine has none). Same declared downgrade this
# whole file's header names: this is the only red proof possible off the
# real Windows CI server. ---

function Get-SyntheticCleanDumpbinOutput() {
    return @(
        "Dump of file glintfx.dll",
        "",
        "File Type: DLL",
        "",
        "  Section contains the following imports:",
        "",
        "    KERNEL32.dll",
        "              140003000 Import Address Table",
        "              140005000 Import Name Table",
        "                      0 time date stamp",
        "                      0 Index of first forwarder reference",
        "",
        "                       89 GetModuleHandleW",
        "",
        "    USER32.dll",
        "              140004000 Import Address Table",
        "                      142 CreateWindowExW",
        "",
        "    api-ms-win-crt-runtime-l1-1-0.dll",
        "              140006000 Import Address Table",
        "                       12 exit",
        "",
        "    VCRUNTIME140.dll",
        "              140007000 Import Address Table",
        "                        7 memset",
        "",
        "  Summary"
    )
}

function Invoke-SelfTestPositiveControl() {
    $imported = Get-DumpbinImportedDlls (Get-SyntheticCleanDumpbinOutput)
    $expected = @("KERNEL32.dll", "USER32.dll", "api-ms-win-crt-runtime-l1-1-0.dll", "VCRUNTIME140.dll")
    if (@(Compare-Object $imported $expected).Count -ne 0) {
        Write-Error "selftest: controle POSITIVO FALHOU (parser nao extraiu exatamente as 4 DLLs sinteticas) - obtido: $($imported -join ', ')"
        return $false
    }
    $violations = @($imported | Where-Object { -not (Test-ImportedDllAllowed $_) })
    if ($violations.Count -ne 0) {
        Write-Error "selftest: controle POSITIVO FALHOU (fixture limpa reprovada): $($violations -join ', ')"
        return $false
    }
    Write-Host "selftest: controle POSITIVO OK (4 DLLs sinteticas, todas permitidas)"
    return $true
}

function Invoke-SelfTestNegativeControl() {
    $poisoned = Get-SyntheticCleanDumpbinOutput
    $poisoned += "    evil3rdparty.dll"
    $poisoned += "              140008000 Import Address Table"
    $poisoned += "                        1 do_evil"
    $poisoned += ""
    $imported = Get-DumpbinImportedDlls $poisoned
    $violations = @($imported | Where-Object { -not (Test-ImportedDllAllowed $_) })
    if ($violations.Count -ne 1 -or $violations[0] -ne "evil3rdparty.dll") {
        Write-Error "selftest: controle NEGATIVO FALHOU (evil3rdparty.dll deveria ter sido a UNICA violacao) - obtido: $($violations -join ', ')"
        return $false
    }
    Write-Host "selftest: controle NEGATIVO OK (evil3rdparty.dll pego e citado)"
    return $true
}

# PORTAO-MUDO (05/09/2026): duas violacoes plantadas, nao uma - o
# defeito real (GHA run 33986752839) era o LACO de Invoke-
# CheckDepZeroWin morrer na primeira `Write-Error` sob
# `$ErrorActionPreference = "Stop"`, nunca alcancando a segunda. Este
# controle prova a METADE que da' pra provar sem dumpbin.exe/pwsh
# nesta maquina (DECLARED LIMITATION, ja no cabecalho deste arquivo,
# GODS_LAWS.md GL-40 nao esconde o que nao faz): que o FILTRO
# (`Where-Object`) devolve as DUAS, nao so a primeira. Nao prova que o
# `Write-Host` dentro do `foreach` de Invoke-CheckDepZeroWin de fato
# imprime as duas sem abortar - essa metade so o servidor Windows
# real pode provar, porque esta maquina nao tem pwsh instalado (nem
# para rodar este arquivo, nem para isolar so o comportamento de
# Write-Host sob $ErrorActionPreference).
function Invoke-SelfTestMultipleViolationsControl() {
    $poisoned = Get-SyntheticCleanDumpbinOutput
    $poisoned += "    evil3rdparty.dll"
    $poisoned += "              140008000 Import Address Table"
    $poisoned += "                        1 do_evil"
    $poisoned += ""
    $poisoned += "    anotherbad.dll"
    $poisoned += "              140009000 Import Address Table"
    $poisoned += "                        1 also_evil"
    $poisoned += ""
    $imported = Get-DumpbinImportedDlls $poisoned
    $violations = @($imported | Where-Object { -not (Test-ImportedDllAllowed $_) })
    $expected = @("evil3rdparty.dll", "anotherbad.dll")
    if (@(Compare-Object $violations $expected).Count -ne 0) {
        Write-Error "selftest: controle DUAS-VIOLACOES FALHOU (esperava evil3rdparty.dll E anotherbad.dll, as DUAS) - obtido: $($violations -join ', ')"
        return $false
    }
    Write-Host "selftest: controle DUAS-VIOLACOES OK (filtro devolve as duas violacoes, nao so a primeira)"
    return $true
}

function Invoke-SelfTestEmptyScanControl() {
    $imported = Get-DumpbinImportedDlls @("this text has no dll import table at all")
    if ($imported.Count -ne 0) {
        Write-Error "selftest: controle de VARREDURA VAZIA FALHOU (parser deveria ter extraido 0 nomes de um texto sem DLLs)"
        return $false
    }
    Write-Host "selftest: controle de VARREDURA VAZIA OK (0 DLLs extraidas de texto sem tabela de importacao - a chamada real trataria isto como reprovacao, GODS_LAWS.md GL-40)"
    return $true
}

function Invoke-SelfTest() {
    $ok = $true
    if (-not (Invoke-SelfTestPositiveControl)) { $ok = $false }
    if (-not (Invoke-SelfTestNegativeControl)) { $ok = $false }
    if (-not (Invoke-SelfTestMultipleViolationsControl)) { $ok = $false }
    if (-not (Invoke-SelfTestEmptyScanControl)) { $ok = $false }
    if (-not $ok) {
        Write-Error "check-dep-zero-win.ps1 -SelfTest: FALHOU (ver acima)"
        exit 1
    }
    Write-Host "check-dep-zero-win.ps1 -SelfTest: os quatro controles OK"
}

if ($SelfTest) {
    Invoke-SelfTest
} else {
    Invoke-RealMode $Modo $BuildDir
}
