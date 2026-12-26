#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_noexcept_alloc.py - TODO.md item NOEXCEPT-ALLOC-B8 fatia F6
# (GODS_LAWS.md GL-22 do projeto: "nenhuma excecao cruza a API publica";
# docs/api-conventions.md R3; ESCOPO.md Decisao 8/9/13: "Devolve erro; o
# aplicativo decide", nunca std::terminate() no processo do consumidor).
#
# O DEFEITO ESTE PORTAO EXISTE PARA IMPEDIR DE VOLTAR: alocar dentro de
# uma funcao `noexcept` sem `try` eficaz ao redor. Sob falta de memoria,
# `std::bad_alloc` escapa da funcao e `[except.terminate]` MATA O
# PROCESSO DE QUEM USA A BIBLIOTECA - nao um erro que o consumidor pode
# tratar. As fatias F1 a F5 (17-18/09/2026) consertaram os oito pontos
# reais que essa familia produzia hoje (B1 a B8, ver a auditoria em
# /var/tmp/builds/claude-1000/varredura-noexcept/RELATORIO.md); este
# arquivo e o portao que garante que um nono ponto nao entra amanha sem
# ninguem notar.
#
# DUAS FAMILIAS, NOMENCLATURA DOS ARTEFATOS (troca de letra aqui inverte
# o escopo inteiro - ver /var/tmp/glintfx-f6-plano/plano-f6-portao.md
# sec. 0): familia A = construtor padrao/de movimento de contentor da
# STL (`std::vector`/`std::string`...), que a linguagem OBRIGA a ser
# `noexcept` mas que a STL da Microsoft aloca por dentro quando o modo
# de depuracao de iterador esta ligado (`_ITERATOR_DEBUG_LEVEL != 0`,
# padrao em build Debug) - so mata no Windows em depuracao, `try` nao
# salva porque a fronteira e o proprio construtor chamado, nao a funcao
# que envolve; ~140 sitios medidos, CATRACA (nao conserto) nesta fatia,
# por ordem do lider (ESCOPO.md Decisao 13, 18/09/2026). Familia B =
# overload que ALOCA e NAO e `noexcept` (`push_back`, `reserve`,
# `std::string(view)`, `new`...) dentro de uma funcao `noexcept`, direta
# ou por chamada a funcao do projeto que aloca sem `try` eficaz - mata
# nos CINCO sistemas, Release incluido; BLOQUEANTE nesta fatia, sem
# tolerancia (a promessa do lider nao tem faixa aceitavel).
#
# POR QUE O `clang-tidy` (bugprone-exception-escape, JA LIGADO neste
# projeto) NAO PEGA ISTO (pesquisa obrigatoria ANTES do desenho, L-22
# global/GL-43 do projeto - texto completo da pesquisa no plano desta
# fatia): a analise so prova lancamento ANDANDO POR CORPOS DE FUNCAO
# VISIVEIS. Na `libstdc++` (o compilador deste repositorio no Linux) o
# lancador de `std::bad_alloc` mora FORA dos cabecalhos
# (`__throw_bad_alloc()` sem corpo visivel) - "chamada sem corpo" e
# tratada como "desconhecida", nunca reportada, entao `push_back()`
# dentro de `noexcept` produz ZERO avisos (medido, `clang-tidy 22.1.8`
# contra este `.clang-tidy`). O `bugprone-exception-escape` (ligado pelo
# `bugprone-*` deste `.clang-tidy`) so enxerga lancamento visivel no corpo
# analisado. Na STL da Microsoft o lancador seria INLINE
# (`xmemory:107 _Throw_bad_array_new_length()`), e por isso ficaria visivel;
# um `bad_alloc` vindo de dentro de `operator new`, cujo corpo nao entra na
# unidade analisada, nao ficaria. NADA DISSO FOI MEDIDO AQUI: nao ha
# clang-tidy nem STL da Microsoft nesta maquina. O caso `WIN-NOEXCEPT-ESCAPE`
# (TODO.md, consertado em 07/09/2026) e' classificado como desta familia POR
# INFERENCIA. O run 34492002532 do job `Windows - Lint` prova so que o job
# ficou verde com `bugprone-*` ligado; NAO prova que o caso foi pego por ele.
# Naquela data esse job so varria
# `src/platform/win32/`; hoje varre `src/*.cpp` (ci.yml, job
# `Windows - Lint (clang-tidy sobre src/)`). Nao foi medido aqui se
# B7/B8 (codigo Wayland) passam por ele. Familia A e invisivel ao check POR DESENHO: `vector()` e
# `noexcept` por assinatura, entao "nada escapa" da NOSSA funcao aos
# olhos do analisador - o processo morre dentro do construtor chamado,
# nao na nossa fronteira. `-Wterminate`/cppcheck's own
# `throwInNoexceptFunction` tambem descartados pela mesma pesquisa: os
# dois so veem um `throw` ESCRITO no texto - esta familia inteira nao
# tem um `throw` escrito, tem um `push_back`.
#
# ESTE SCRIPT NAO E UM PARSER DE C++ - e analise de texto com casamento
# de chaves, herdada e promovida de
# /var/tmp/builds/claude-1000/varredura-noexcept/varre_noexcept.py (a
# regua ja calibrada contra `c08d0ed`/`603db6f`, 17/09/2026). O QUE ESTE
# METODO NAO VE, declarado aqui e reimpresso em TODA execucao real
# (nunca so em rodape, GODS_LAWS.md L-43 - "zero de varredura estreita
# falando sozinho" e o defeito nomeado que isto evita): concatenacao de
# string com `+`/`+=` fora do padrao reconhecido; `std::optional<contentor>
# ::emplace`; construcao de `std::variant` fora da forma
# `::ok(std::move(...))`; sobrecargas de mesmo NOME colapsadas na
# propagacao transitiva (o fecho e por nome, nao por assinatura); corpo
# de lambda anonima cuja alocacao mora fora do texto analisado por esta
# chamada.
#
# O SCRIPT TAMBEM NAO DETECTA LANCAMENTO NENHUM: nao procura `throw` nem
# lancamento de `bad_alloc`; so acha sitios de alocacao dentro de funcoes
# `noexcept`. Por isso nao substitui `bugprone-exception-escape`, e o
# clang-tidy tambem nao substitui este script.
#
# COPIA DE CONTENTOR POR ATRIBUICAO (`destino = origem;`) E INVISIVEL
# INTEIRA, NAS DUAS FAMILIAS - NAO SO NA FAMILIA A (achado do time-lead,
# 18/09/2026, medido contra `src/platform/gl/gl_context_facade.cpp:329`
# ANTES do conserto do commit `7a34bb2`): nem a copia de uma struct
# inteira que carrega vetor (`dest = other;`), nem a ATRIBUICAO direta
# de um `std::vector` comum para dentro de um MEMBRO ja existente -
# inclusive para dentro de um `std::optional<std::vector<...>>`
# (`holder->campo = valor;`) - produz qualquer token
# `std::vector`/`std::optional` no texto da propria atribuicao, entao
# `container_hits()` nunca casa ali. Plantado de volta e rodado contra a
# arvore real: `familia_B_achados=0`, veredito APROVADO, com o defeito
# no lugar. **ESTE CASO E FAMILIA B: MATA O PROCESSO DO CONSUMIDOR EM
# QUALQUER UM DOS CINCO SISTEMAS, EM RELEASE - NAO SO no modo de
# depuracao da Microsoft que o proximo paragrafo descreve.** Fixture
# que documenta esta lacuna especifica (nao consertada, so registrada):
# `tests/tools/fixtures/noexcept_alloc/gap_optional_vector_assignment.cpp`,
# ligada a `--selftest` como marcador de lacuna, nunca como controle de
# acerto.
#
# SO PARA A FAMILIA A AUTOMATICA (a que DEPENDE do modo de depuracao de
# iterador da Microsoft, `_ITERATOR_DEBUG_LEVEL != 0`): apenas
# construcao DIRETA de `std::vector`/`std::string` e contada - um tipo
# do PROJETO que carrega um `std::vector`/`std::string` por MEMBRO
# (COMPOSICAO, nao construcao direta) nao e rastreado sitio a sitio por
# este motor automatico; a baseline da familia A cobre so os sitios que
# o motor efetivamente enxerga.
#
# ESTA LACUNA FOI POSTA DIANTE DO LIDER E ACEITA POR ELE, NAO E
# OMISSAO HERDADA (decisao dele, 18/09/2026, por `AskUserQuestion`,
# medido e registrado em `ESCOPO.md`): o universo real de familia A e
# de ordem de ~140 sitios (RELATORIO.md secao 3 - "40 sitios diretos"
# mais "26 tipos do projeto que carregam vector/string, com 33
# declaracoes, 70 temporarios e 38 return{...}"); esta baseline
# automatica cobre 60/61 - o SUBCONJUNTO de construcao direta que o
# motor de texto enxerga, nunca uma remedicao mais precisa do mesmo
# conjunto. O lider recusou explicitamente a alternativa de parar
# esta fatia para ensinar o motor a rastrear composicao de tipos
# (exigiria um motor com noção de TIPO, nao so texto, com volume de
# falso positivo nao medido) - ele congelou os 60 e aceitou por
# escrito que os ~80 sitios restantes podem crescer SEM QUE PORTAO
# NENHUM PERCEBA; so leitura humana os pegaria. Ver ESCOPO.md, Decisao
# 13, para o texto completo da decisao. **A COPIA POR ATRIBUICAO,
# acima, e uma lacuna DIFERENTE e MAIS AMPLA que esta - cobre familia B
# tambem, mata em qualquer sistema, e ainda nao tem numero de sitios
# medido; corrigido o que o portao DECLARA nesta fatia, o motor em si
# continua sem alargar, por decisao do lider, fatia propria futura.**
#
# TERCEIRA CEGUEIRA, FECHADA NESTA FATIA (F3 da onda W-ERRCOPY,
# TODO.md ERR-COPY-GATE; ESCOPO.md Decisao 16/17; plano em
# /var/tmp/glintfx-errcopia/plano.md secao 6) - FAMILIA C: copia de
# `gltfx_err` dentro de `noexcept` sem `try` eficaz. Nem A nem B
# pegavam isto: `gltfx_rslt<T>::err(gltfx_err failure)` recebe o
# parametro POR VALOR (err.hpp:299/:391); `with_path()`/
# `with_rejected_value()`/`with_byte_offset()`/`with_position()`/
# `with_os_error_code()` devolvem `gltfx_err&` (err.hpp:254-258) - uma
# REFERENCIA de lvalue, nao um prvalue. Ligar um lvalue a um parametro
# por valor chama o construtor de copia (err.hpp:194), que NAO e'
# `noexcept` e aloca (`new err_context(*other.m_context)`,
# err.cpp:34). Medido contra a arvore real em 18/09/2026 (oracle
# congelado, /var/tmp/glintfx-errcopia/sitios_classificados.json):
# 179 sitios `::err(` com argumento, 129 defeitos reais em 27
# arquivos.
#
# A PERGUNTA QUE ESTE DETECTOR FAZ, e por que NAO e' "isto e'
# '::err('?": desde ERR-COPY-FIX (F4, commit f0dbea6, ESCOPO.md
# Decisao 17 - contexto compartilhado por contagem intrusiva,
# copia-na-escrita), a copia de `gltfx_err` E' `noexcept` de verdade -
# um detector que perguntasse so' "isto e' '::err('?" continuaria
# acusando codigo hoje correto para sempre. A pergunta completa e'
# DUPLA e as duas metades sao INDEPENDENTES: (1) "esta e' uma FORMA de
# copia de `gltfx_err`?" - textualmente ancorado ao NOME `gltfx_err` e
# a' chamada `::err(` (a mesma familia de ancoragem por nome que
# CONTAINERS/ALLOC_METHODS ja' usam acima; nao e' inferencia de tipo
# real), classify_err_copy_arg() classifica o ARGUMENTO em cinco
# formas (lista abaixo) - esta metade NUNCA muda, "gltfx_err(codigo).
# with_*(v)" sempre CONSTROI uma copia, noexcept ou nao; e (2) "essa
# copia AINDA MATA o processo?" - parse_err_copy_ctor_noexcept() le' o
# TEXTO de `include/glintfx/core/err.hpp` de verdade (real_main(), a
# cada execucao real - nunca cacheado, nunca assumido) e decide se a
# declaracao do construtor de copia carrega `noexcept`; so' quando as
# DUAS metades dizem "sim, e' copia" E "nao, ainda lanca" e' que o
# sitio vira achado (analyze_source(), "FAMILIA C"). Hoje (1) continua
# achando os mesmos padroes de sempre e (2) mede `noexcept=True` no
# header real - por isso `copia_de_err_achados=0`: absolvicao por
# MEDICAO do estado real do tipo, nunca por remocao do detector.
#
# As cinco formas de argumento que classify_err_copy_arg() distingue:
# `gltfx_err(codigo).with_*(v)` (cadeia, SEMPRE copia - 108 sitios
# reais, 102 defeitos), `X.err()` (acessor de `const&`, copia
# CONDICIONAL - 28 sitios, 27 defeitos), identificador nomeado isolado
# (copia, mas as duas ocorrencias reais ja' estao protegidas por
# `try`, idioma FIX-OOM-B9), `gltfx_err(codigo)` puro sem cadeia
# (PRVALUE, elisao garantida, NUNCA copia - o controle que impede este
# detector de acusar TODO `::err(`) e `std::move(...)` (nunca copia).
# Chamada que devolve `gltfx_err` POR VALOR de uma funcao auxiliar
# (`build_connection_failure(display)`, 15 sitios reais) tambem e'
# prvalue e cai no mesmo balde de "nao copia" - absolvida.
#
# CALIBRACAO DEDICADA, DOIS DEGRAUS, OS MESMOS DOIS ARQUIVOS DE
# FIXTURE USADOS NO --selftest EM AMBOS (nunca fixture sintetica so'
# para o teste), rodando em TODA execucao real (GODS_LAWS.md L-43 -
# calibracao que nao roda sempre nao vale): DEGRAU 4b prova o lado
# "(1) acha o padrao de copia", assumindo err_copy_is_noexcept=False -
# `bad_err_copy_accessor.cpp` mimetiza a forma REAL de
# src/platform/wayland/seat_adapter.cpp:88 (`seat_proxy.err()` dentro
# de `open() noexcept`, sem `try`) e TEM de ser ACUSADA;
# `good_err_copy_in_try.cpp` mimetiza a forma REAL, ja' consertada, de
# src/platform/gl/gpu_enumeration_facade.cpp:92 e :154 (idioma
# FIX-OOM-B9) e TEM de ser ABSOLVIDA mesmo nesse cenario (esta' dentro
# de `try`). DEGRAU 4c prova o lado "(2) a medicao do header decide" -
# roda os MESMOS DOIS arquivos de novo com err_copy_is_noexcept=True e
# exige que os DOIS sejam absolvidos, inclusive o desprotegido (a
# copia deixou de alocar; "desprotegido" deixou de importar); mais uma
# calibracao independente de parse_err_copy_ctor_noexcept() contra
# DUAS formas sinteticas da declaracao do construtor de copia (com e
# sem `noexcept` na assinatura), provando que o PARSER do header
# tambem funciona nos dois sentidos - nunca so' contra o err.hpp real,
# que so' tem um estado de cada vez.
#
# O QUE ESTE DETECTOR NAO VE (declarado aqui, reimpresso em BLIND_
# SPOTS_TEXT em toda execucao real, GODS_LAWS.md L-43): ancorado ao
# NOME `gltfx_err` e a' chamada literal `::err(` - uma copia de
# `gltfx_err` por OUTRA via (atribuicao direta, passagem por
# referencia que so' e' copiada varias chamadas depois, uma funcao
# auxiliar do projeto que devolve `gltfx_err&` e NAO se chama
# `with_*`) fica invisivel; sobrecarga de `err()` colapsada por nome,
# como toda a propagacao transitiva deste motor; e
# parse_err_copy_ctor_noexcept() so' le' a declaracao do construtor de
# COPIA - se algum dia `gltfx_err` ganhar UM SEGUNDO caminho de copia
# implicita (ex.: um construtor de conversao que aceita `const
# gltfx_err&` por outra assinatura), esse caminho fica fora do texto
# buscado. A garantia REAL, que nao depende de nenhum destes dois
# motores de texto, e'
# `static_assert(std::is_nothrow_copy_constructible_v<gltfx_err>)` em
# `err.hpp` (portao de TIPO, conferido em todo build, infinitamente
# mais forte que portao de texto - GUARDIAO IRMAO deste script, nunca
# duplicado aqui). ERR-COPY-FIX (F4, commit f0dbea6) tornou a copia de
# `gltfx_err` `noexcept` de verdade (ESCOPO.md Decisao 17); a base
# congelada em `tests/noexcept_alloc_err_copy_baseline.txt`, que ate'
# esta fatia guardava os 129 sitios como catraca temporaria entre F3 e
# F4, esta' ESVAZIADA - qualquer sitio de familia C que reaparecer
# (regressao no `noexcept` do construtor de copia) reprova na hora,
# sem tolerancia nenhuma.
#
# USO:
#   check_noexcept_alloc.py <raiz-do-repo> [--json <arquivo>]
#   check_noexcept_alloc.py --selftest
#
# Identificadores e comentarios em ingles, snake_case (GODS_LAWS.md
# GL-21 do projeto); mensagens impressas em pt-br, como os demais
# checadores desta casa (check_test_parity.py, check_spdx.py). Apenas
# biblioteca padrao do Python 3 (GODS_LAWS.md GL-07 do projeto -
# dependencia zero: nenhum `pip install`).

import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

# GATE-ENV-SWEEP (mesmo remedio de check_test_parity.py/
# check_measured_parity.py, GODS_LAWS.md GL-40): TODO.md's own status
# column and this script's own veredito line print non-Latin-1
# characters ("✅", "⏳") - a Windows console's default legacy code page
# has no slot for either, medido em outros portoes desta casa contra o
# mesmo runner.
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

SCRIPT_NAME = "check_noexcept_alloc.py"
SEM_PENDENCIA = "SEM-PENDENCIA"
FIXTURES_DIR_NAME = "fixtures/noexcept_alloc"


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


# ============================================================
# MOTOR DE ANALISE DE TEXTO (portado de varre_noexcept.py, calibrado
# contra c08d0ed/603db6f em 17/09/2026 - ver RELATORIO.md secao 1).
# Cada funcao aqui responde exatamente a UMA pergunta do motor
# (GODS_LAWS.md GL-17).
# ============================================================

KEYWORDS = {
    "if", "for", "while", "switch", "catch", "return", "sizeof", "decltype",
    "alignof", "static_assert", "noexcept", "requires", "__attribute__",
    "else", "do", "try", "co_return", "co_await", "throw", "new", "delete",
    "case", "default", "typeid", "static_cast", "reinterpret_cast",
    "const_cast", "dynamic_cast", "constexpr", "explicit", "and", "or", "not",
    "defined", "__has_include", "assert",
}

# Contentores cujo construtor PADRAO e de MOVIMENTO sao noexcept e
# alocam proxy sob IDL != 0 (medido em /opt/msvc/.../include: vector:
# 672,761; xstring:758,1077 - RELATORIO.md secao 1).
PROXY_NOEXCEPT = {"vector", "string", "wstring", "basic_string", "u8string", "u16string", "u32string"}
# Contentores cujo construtor padrao ALOCA (sentinela/proxy) na STL da
# Microsoft mas NAO e noexcept (xtree:915, list:812, deque:643,
# unordered_map:98): capturavel por try comum, porem diverge da
# libstdc++ (que nao aloca ali).
ALLOC_NOT_NOEXCEPT_DEFAULT = {"map", "multimap", "set", "multiset", "list", "deque",
                              "unordered_map", "unordered_set", "unordered_multimap",
                              "unordered_multiset"}
CONTAINERS = PROXY_NOEXCEPT | ALLOC_NOT_NOEXCEPT_DEFAULT | {"function"}

ALLOC_METHODS = {
    "push_back", "emplace_back", "emplace", "insert", "resize", "reserve",
    "append", "assign", "substr", "replace", "push_front", "emplace_front",
    "try_emplace", "insert_or_assign", "emplace_hint", "shrink_to_fit",
}
ALLOC_FREE = {"std::to_string", "std::format", "std::vformat", "std::make_unique",
              "std::make_shared", "std::to_wstring"}

# Nomes que colidem com metodos comuns da STL (size(), value(), ...) e
# NUNCA propagam alocacao pela cadeia transitiva por nome - a regua e
# por NOME, e esses nomes aparecem em toda chamada de contentor.
STL_LIKE = {"size", "empty", "data", "begin", "end", "at", "count", "find", "insert", "erase",
            "clear", "swap", "get", "value", "reset", "release", "open", "close", "index",
            "front", "back", "length", "capacity", "max_size", "has_value", "error", "emplace"}


def strip_comments_and_literals(text):
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif c == '"':
            j = i + 1
            while j < n and text[j] != '"':
                if text[j] == "\\":
                    j += 1
                if text[j] == "\n":
                    break
                j += 1
            j += 1
            out.append('"' + " " * max(0, j - i - 2) + '"')
            i = j
        elif c == "'":
            j = i + 1
            while j < n and text[j] != "'":
                if text[j] == "\\":
                    j += 1
                if text[j] == "\n":
                    break
                j += 1
            j += 1
            out.append("'" + " " * max(0, j - i - 2) + "'")
            i = j
        else:
            out.append(c)
            i += 1
    joined = "".join(out)
    return re.sub(r"(?m)^[ \t]*#[^\n]*", lambda m: " " * len(m.group(0)), joined)


def match_forward(s, i, open_c, close_c):
    depth = 0
    n = len(s)
    while i < n:
        if s[i] == open_c:
            depth += 1
        elif s[i] == close_c:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def match_backward(s, i, open_c, close_c):
    depth = 0
    while i >= 0:
        if s[i] == close_c:
            depth += 1
        elif s[i] == open_c:
            depth -= 1
            if depth == 0:
                return i
        i -= 1
    return -1


def skip_ws(s, i):
    n = len(s)
    while i < n and s[i].isspace():
        i += 1
    return i


def skip_template_args(s, i):
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c == "<":
            depth += 1
        elif c == ">":
            depth -= 1
            if depth == 0:
                return i + 1
        elif c in ";{}":
            return -1
        i += 1
    return -1


def line_of(s, i):
    return s.count("\n", 0, i) + 1


IDENT_BEFORE = re.compile(r"(operator\s*\(\s*\)|operator\s*[^\s\w(]{1,3}|[A-Za-z_][\w:]*)\s*$")


def find_functions(s, path):
    """Localiza definicoes de funcao (com corpo). Devolve lista de dicts."""
    funcs = []
    n = len(s)
    i = 0
    while i < n:
        j = s.find("{", i)
        if j < 0:
            break
        k = j - 1
        while k >= 0 and s[k].isspace():
            k -= 1
        is_try_block = False
        if s[max(0, k - 2):k + 1] == "try" and (k - 3 < 0 or not (s[k - 3].isalnum() or s[k - 3] == "_")):
            is_try_block = True
            k -= 3
            while k >= 0 and s[k].isspace():
                k -= 1
        head_end = k + 1
        pos = k
        found_params = -1
        scan = pos
        safety = 0
        seen_comma = False
        seen_init_colon = False
        while scan >= 0 and safety < 4000:
            safety += 1
            c = s[scan]
            if c.isspace():
                scan -= 1
                continue
            if c == ",":
                seen_comma = True
                scan -= 1
                continue
            if c == ":" and not (scan > 0 and s[scan - 1] == ":") and not (scan + 1 < n and s[scan + 1] == ":"):
                seen_init_colon = True
                scan -= 1
                continue
            if c in ")":
                op = match_backward(s, scan, "(", ")")
                if op < 0:
                    break
                if seen_comma and not seen_init_colon:
                    break
                pre = s[max(0, op - 64):op]
                m = IDENT_BEFORE.search(pre)
                name = m.group(1) if m else ""
                pre_stripped = pre.rstrip()
                prev_char = pre_stripped[-1] if pre_stripped else ""
                if name == "noexcept":
                    scan = op - 1
                    continue
                if prev_char == "]":
                    found_params = op
                    # CONSERTO SOBRE O MOTOR ORIGINAL (achado real,
                    # medido contra a arvore inteira do projeto): o
                    # nome literal "<lambda>" era IDENTICO para toda
                    # lambda anonima do repositorio inteiro - allocs_B/
                    # inherited sao indexados por NOME, entao QUALQUER
                    # lambda noexcept do projeto colidia com QUALQUER
                    # OUTRA lambda que aloca, em qualquer arquivo,
                    # medido: 4 lambdas sem relacao nenhuma (anb_parse.
                    # cpp, color_parse.cpp, egl_context_adapter.cpp,
                    # wgl_context_adapter.cpp) todas "acusadas" pelo
                    # mesmo achado de declaration_value_check.cpp:316.
                    # Chave unica por arquivo:linha - a MESMA garantia
                    # que ja vale para toda funcao nomeada (duas
                    # funcoes nomeadas iguais em arquivos diferentes ja
                    # tem essa mesma fraqueza de colisao por nome,
                    # documentada no cabecalho deste script; lambda e o
                    # unico caso onde o proprio motor original ja
                    # tinha ZERO unicidade por desenho, entao o
                    # conserto aqui e local a essa forma).
                    lname = f"<lambda:{path}:{line_of(s, op)}>"
                    break
                if name and name.split("::")[-1] not in KEYWORDS and name not in ("decltype",):
                    found_params = op
                    lname = name
                    break
                if name in ("decltype",):
                    scan = op - 1
                    continue
                break
            if c in "}":
                op = match_backward(s, scan, "{", "}")
                if op < 0:
                    break
                scan = op - 1
                continue
            if c == ">" and scan > 0 and s[scan - 1] == "-":
                # CONSERTO SOBRE O MOTOR ORIGINAL (achado real, medido
                # contra src/gfss/declaration_value_check.cpp: uma
                # lambda com trailing-return-type, "[&](args) -> T {",
                # tinha a seta "->" confundida com fechamento de
                # template ">" pelo ramo logo abaixo - match_backward()
                # entao procurava um "<" casado que nao existia ali,
                # atravessava o arquivo inteiro e prendia a busca a um
                # "(" de OUTRA chamada qualquer, produzindo uma "funcao
                # fantasma" com o nome errado (aqui, colidiu com
                # "size()" de duas funcoes noexcept reais e nao
                # relacionadas em outros arquivos, via allocs_B
                # indexado por nome). Trata a seta como DOIS
                # caracteres de tipo de retorno, nunca como fechamento
                # de generico - o "isalnum() or c in '_:&*[]-'" logo
                # abaixo ja cobre o resto do tipo de retorno (nome,
                # espaco, '*', '&', '::').
                scan -= 2
                continue
            if c == ">":
                op = match_backward(s, scan, "<", ">")
                if op < 0:
                    scan -= 1
                    continue
                scan = op - 1
                continue
            if c.isalnum() or c in "_:&*[]-":
                scan -= 1
                continue
            if c == ";" or c == "{":
                break
            scan -= 1
        if found_params < 0:
            i = j + 1
            continue
        close = match_forward(s, found_params, "(", ")")
        if close < 0 or close > j:
            i = j + 1
            continue
        head = s[close + 1:head_end]
        body_end = match_forward(s, j, "{", "}")
        if body_end < 0:
            i = j + 1
            continue
        noexcept_m = re.search(r"\bnoexcept\b(\s*\(([^()]*(\([^()]*\))*[^()]*)\))?", head)
        is_noexcept = False
        noexcept_kind = ""
        if noexcept_m:
            arg = noexcept_m.group(2)
            if arg is None:
                is_noexcept, noexcept_kind = True, "noexcept"
            elif arg.strip() == "false":
                is_noexcept, noexcept_kind = False, "noexcept(false)"
            elif arg.strip() == "true":
                is_noexcept, noexcept_kind = True, "noexcept(true)"
            else:
                is_noexcept, noexcept_kind = True, "noexcept(" + arg.strip()[:40] + ")"
        pre_start = max(s.rfind(";", 0, found_params), s.rfind("}", 0, found_params), s.rfind("{", 0, found_params))
        ret_text = s[pre_start + 1:found_params].strip()
        funcs.append({
            "file": path,
            "name": lname,
            "line": line_of(s, found_params),
            "head": head.strip(),
            "ret": ret_text[-160:],
            "noexcept": is_noexcept,
            "noexcept_kind": noexcept_kind,
            "start": j,
            "end": body_end,
            "init_start": close + 1,
            "try_block": is_try_block,
        })
        i = j + 1
    return funcs


def try_ranges(s, start, end):
    out = []
    for m in re.finditer(r"\btry\s*\{", s[start:end]):
        o = start + m.end() - 1
        c = match_forward(s, o, "{", "}")
        if c < 0:
            continue
        types = []
        k = skip_ws(s, c + 1)
        while s.startswith("catch", k):
            p = s.find("(", k)
            q = match_forward(s, p, "(", ")")
            types.append(s[p + 1:q].strip())
            b = s.find("{", q)
            bc = match_forward(s, b, "{", "}")
            k = skip_ws(s, bc + 1)
        out.append((o, c, types))
    return out


def effective_catch(types):
    for t in types:
        t2 = t.replace(" ", "")
        if t2 == "..." or "bad_alloc" in t2 or "std::exception" in t2:
            return True
    return False


def container_hits(s, start, end):
    hits = []
    for m in re.finditer(r"\bstd::(" + "|".join(sorted(CONTAINERS)) + r")\b", s[start:end]):
        typ = m.group(1)
        pos = start + m.start()
        k = start + m.end()
        k = skip_ws(s, k)
        if k < end and s[k] == "<":
            k2 = skip_template_args(s, k)
            if k2 < 0:
                continue
            k = skip_ws(s, k2)
        if k >= end:
            continue
        c = s[k]
        if c in "&*" or s.startswith("::", k):
            continue
        kind = None
        if c == "{":
            cl = match_forward(s, k, "{", "}")
            inner = s[k + 1:cl].strip()
            kind = "default-temp" if inner == "" else ("move-temp" if inner.startswith("std::move(") else "args-temp")
        elif c == "(":
            cl = match_forward(s, k, "(", ")")
            inner = s[k + 1:cl].strip()
            kind = "default-temp" if inner == "" else ("move-temp" if inner.startswith("std::move(") else "args-temp")
        elif c.isalpha() or c == "_":
            mm = re.match(r"[A-Za-z_]\w*", s[k:])
            name = mm.group(0)
            k3 = skip_ws(s, k + len(name))
            if k3 >= end:
                continue
            c3 = s[k3]
            if c3 == ";":
                kind = "default-decl"
            elif c3 == "{":
                cl = match_forward(s, k3, "{", "}")
                inner = s[k3 + 1:cl].strip()
                kind = "default-decl" if inner == "" else ("move-decl" if inner.startswith("std::move(") else "args-decl")
            elif c3 == "(":
                cl = match_forward(s, k3, "(", ")")
                inner = s[k3 + 1:cl].strip()
                kind = "default-decl" if inner == "" else ("move-decl" if inner.startswith("std::move(") else "args-decl")
            elif c3 == "=":
                rest = s[k3 + 1:s.find(";", k3)].strip()
                if rest in ("{}", "{ }"):
                    kind = "default-decl"
                elif rest.startswith("std::move("):
                    kind = "move-decl"
                else:
                    kind = "args-decl"
            elif c3 in ",)":
                continue
            else:
                continue
        else:
            continue
        hits.append({"pos": pos, "line": line_of(s, pos), "type": typ, "kind": kind,
                     "text": re.sub(r"\s+", " ", s[pos:min(end, pos + 90)]).strip()})
    return hits


def return_hits(s, f):
    out = []
    ret = f["ret"]
    rt = None
    for t in PROXY_NOEXCEPT:
        if re.search(r"\bstd::" + t + r"\b", ret):
            rt = t
    if rt is None:
        return out
    for m in re.finditer(r"\breturn\b\s*([^;]*);", s[f["start"]:f["end"]]):
        expr = m.group(1).strip()
        pos = f["start"] + m.start()
        if expr in ("{}", "{ }"):
            kind = "return-default"
        elif expr.startswith("std::move("):
            kind = "return-move"
        elif expr.startswith('"'):
            kind = "return-literal(args)"
        elif re.fullmatch(r"[A-Za-z_]\w*", expr):
            kind = "return-local(move-se-sem-NRVO)"
        elif expr.startswith("{"):
            kind = "return-braced(args)"
        elif expr.startswith("std::nullopt") or expr.startswith("std::unexpected"):
            continue
        elif "::err(" in expr:
            continue
        elif "::ok(std::move(" in expr or "::ok(" in expr:
            kind = "return-move"
        else:
            kind = "return-expr"
        out.append({"pos": pos, "line": line_of(s, pos), "type": rt, "kind": kind,
                    "text": "return " + expr[:80]})
    return out


def method_hits(s, start, end):
    out = []
    for m in re.finditer(r"(?:\.|->)\s*(" + "|".join(sorted(ALLOC_METHODS)) + r")\s*\(", s[start:end]):
        pos = start + m.start()
        rm = re.search(r"([A-Za-z_]\w*)\s*(?:\(\s*\))?\s*$", s[max(start, pos - 80):pos])
        out.append({"pos": pos, "line": line_of(s, pos), "type": "metodo", "kind": m.group(1),
                    "recv": rm.group(1) if rm else "",
                    "text": re.sub(r"\s+", " ", s[max(start, pos - 40):min(end, pos + 50)]).strip()})
    # NOTHROW-NEW (conserto sobre o motor original, GODS_LAWS.md L-43:
    # varre_noexcept.py/RELATORIO.md secao 4 registrava "new (std::
    # nothrow) T" como falso positivo DESCARTADO POR LEITURA (err.cpp:
    # 43, display_facade.cpp:67, window_facade.cpp:162, gl_context_
    # facade.cpp:257, gfx_open_only_fixation.cpp:79 ja usam essa forma
    # em producao, precisamente porque ela NAO lanca - allocation-form
    # nothrow), nunca filtrado pela regra automatica - um portao que
    # reprova codigo ja correto por essa lacuna e o mesmo defeito que
    # este arquivo existe para fechar (GODS_LAWS.md GL-40). Casada
    # ANTES da regra geral de "new", pela MESMA posicao inicial (as
    # duas regex casam a partir do "new" literal), para a regra geral
    # nunca ver esse sitio.
    nothrow_new_positions = {m.start() for m in re.finditer(r"\bnew\s*\(\s*std::nothrow\s*\)", s[start:end])}
    for m in re.finditer(r"\b(std::to_string|std::format|std::vformat|std::make_unique|std::make_shared|std::to_wstring)\b|\bnew\s+[A-Za-z_(]", s[start:end]):
        if m.start() in nothrow_new_positions:
            continue
        pos = start + m.start()
        out.append({"pos": pos, "line": line_of(s, pos), "type": "livre", "kind": m.group(0).strip(),
                    "text": re.sub(r"\s+", " ", s[max(start, pos - 30):min(end, pos + 60)]).strip()})
    for m in re.finditer(r"\+=", s[start:end]):
        pos = start + m.start()
        seg = s[max(start, pos - 60):pos]
        if re.search(r"(str|text|name|out|buf|msg|path|line|result|json|src|source)\w*\s*$", seg, re.I):
            out.append({"pos": pos, "line": line_of(s, pos), "type": "string?", "kind": "+=",
                        "text": re.sub(r"\s+", " ", s[max(start, pos - 40):min(end, pos + 40)]).strip()})
    return out


# ============================================================
# FAMILIA C: copia de `gltfx_err` (TODO.md ERR-COPY-GATE, ESCOPO.md
# Decisao 16/17 - ver o paragrafo dedicado no cabecalho deste
# arquivo). Ancorado por NOME (`gltfx_err`) e por chamada literal
# (`::err(`), na mesma familia de ancoragem que CONTAINERS/
# ALLOC_METHODS ja usam acima - nao e' inferencia de tipo real.
# ============================================================

ERR_COPY_CALL_RE = re.compile(r"::err\s*\(")
ERR_COPY_ACCESSOR_RE = re.compile(r"^[A-Za-z_]\w*\s*\.\s*err\s*\(\s*\)$")


def classify_err_copy_arg(arg_text):
    """Classifica o ARGUMENTO de uma chamada `::err(...)` numa das
    seis formas medidas contra a arvore real (plano.md secao 3.1).
    Devolve o par (kind, is_copy) - is_copy=True e' exatamente a
    familia C ("achado" quando desprotegido e noexcept)."""
    a = re.sub(r"\s+", " ", arg_text).strip()
    if a.startswith("std::move("):
        return "moved", False
    if ERR_COPY_ACCESSOR_RE.match(a):
        return "copy-accessor", True
    if a.startswith("gltfx_err") and re.search(r"\.\s*with_", a):
        return "copy-chain", True
    if a.startswith("gltfx_err"):
        return "prvalue", False
    if re.fullmatch(r"[A-Za-z_]\w*", a):
        return "copy-named", True
    return "outro", False


def err_copy_hits(s, start, end):
    """Encontra todo sitio `::err(` no intervalo [start,end) do texto
    JA' sem comentario/literal, e classifica o argumento. Devolve uma
    lista no MESMO formato que container_hits()/method_hits() -
    cada item ganha "func"/"protected"/"family" pelo mesmo loop
    generico de analyze_source(), sem mecanismo novo."""
    hits = []
    for m in ERR_COPY_CALL_RE.finditer(s[start:end]):
        open_paren = start + m.end() - 1
        close = match_forward(s, open_paren, "(", ")")
        if close < 0 or close > end:
            continue
        arg = s[open_paren + 1:close]
        pos = start + m.start()
        kind, _is_copy = classify_err_copy_arg(arg)
        hits.append({"pos": pos, "line": line_of(s, pos), "type": "errcopy", "kind": kind,
                     "text": re.sub(r"\s+", " ", s[pos:min(end, pos + 90)]).strip()})
    return hits


# ============================================================
# FAMILIA C, DEGRAU DE MEDICAO REAL (ERR-COPY-FIX, F4 - TODO.md
# ERR-COPY-GATE): a diferenca entre "e' copia" (classify_err_copy_arg,
# acima - ANCORADO POR FORMA/TEXTO da CHAMADA) e "essa copia ainda
# mata o processo" (esta funcao - ANCORADO POR FORMA/TEXTO da
# DECLARACAO do construtor de copia em include/glintfx/core/err.hpp).
# As duas perguntas sao independentes: a primeira nunca muda (a forma
# `gltfx_err(codigo).with_*(v)` sempre CONSTROI uma copia, seja ela
# noexcept ou nao); a segunda muda exatamente uma vez na vida deste
# projeto, no commit que fecha ERR-COPY-FIX - e' essa mudanca que este
# degrau existe para DETECTAR, nao para assumir.
# ============================================================

ERR_COPY_CTOR_DECL_RE = re.compile(
    r"gltfx_err\s*\(\s*const\s+gltfx_err\s*&\s*\w*\s*\)\s*(noexcept)?\s*[;{]"
)


def parse_err_copy_ctor_noexcept(err_hpp_text):
    """Le' o TEXTO de um cabecalho e devolve True se a declaracao do
    CONSTRUTOR DE COPIA de `gltfx_err` (a forma exata
    `gltfx_err(const gltfx_err &...)`) carrega `noexcept` na
    assinatura, False se a mesma declaracao existe SEM `noexcept`, e
    None se a declaracao nao foi encontrada (cabecalho mudou de forma
    - o chamador decide se isso e' fatal; real_main() trata None como
    varredura quebrada e recusa, GODS_LAWS.md GL-40, nunca presume nada
    no lugar do numero que faltou).

    Ancorado por FORMA, na mesma familia de ancoragem por texto que
    classify_err_copy_arg()/CONTAINERS/ALLOC_METHODS ja usam neste
    arquivo - nao e' inferencia de tipo real, e' texto de novo. A
    forma buscada exige o token `gltfx_err` IMEDIATAMENTE seguido de
    `(`, o que distingue esta busca de:
      - `explicit gltfx_err(gltfx_err_code code) noexcept` (construtor
        DE CODIGO, tipo do parametro e' `gltfx_err_code`, nao
        `const gltfx_err &`);
      - `gltfx_err(gltfx_err &&other) noexcept` (construtor DE
        MOVIMENTO - falta o `const` e usa `&&`, nao `&`);
      - `gltfx_err &operator=(const gltfx_err &other) noexcept`
        (OPERADOR de copia, nao construtor - o texto `gltfx_err(` so'
        aparece dentro dos parenteses como NOME DE TIPO do parametro,
        nunca imediatamente antes do `(` que abre a lista - o proprio
        `(` que abre pertence a `operator=`)."""
    s = strip_comments_and_literals(err_hpp_text)
    m = ERR_COPY_CTOR_DECL_RE.search(s)
    if m is None:
        return None
    return m.group(1) is not None


CALL_RE = re.compile(r"(?<![\w.>])([A-Za-z_][\w:]*)\s*\(")


def called_names(s, start, end):
    names = set()
    for m in CALL_RE.finditer(s[start:end]):
        nm = m.group(1)
        base = nm.split("::")[-1]
        if base in KEYWORDS or nm.startswith("std::") or nm.startswith("GLINTFX_"):
            continue
        names.add(base)
    for m in re.finditer(r"(?:\.|->)\s*([A-Za-z_]\w*)\s*\(", s[start:end]):
        names.add(m.group(1))
    return names


def analyze_source(text, rel_path, err_copy_is_noexcept=False):
    """Roda o motor inteiro contra UM texto de fonte ja lido. Devolve
    (funcs, hits) - a mesma forma que analyze_tree() agrega por
    arquivo, exposta a parte para a calibracao poder rodar contra um
    unico arquivo de fixture sem tocar disco duas vezes.

    err_copy_is_noexcept: True quando a copia de `gltfx_err` JA' e'
    `noexcept` (ERR-COPY-FIX, ESCOPO.md Decisao 17) - nesse caso
    NENHUM sitio de familia C e' achado, seja qual for a forma
    textual. Default False preserva o comportamento de TODO chamador
    que nao passa o parametro (todo --selftest existente antes desta
    fatia, que testa "a regua acha o padrao de copia assumindo que o
    tipo ainda lanca") - so' real_main() passa True, e so' depois de
    MEDIR o header real (GODS_LAWS.md L-43: nunca assumido)."""
    s = strip_comments_and_literals(text)
    funcs = find_functions(s, rel_path)
    class_spans = class_bodies(s)
    for f in funcs:
        f["tries"] = try_ranges(s, f["start"], f["end"])
        f["calls"] = called_names(s, f["init_start"], f["end"])
        f["owner"] = owner_of_function(f, class_spans)
    hits = container_hits(s, 0, len(s)) + method_hits(s, 0, len(s)) + err_copy_hits(s, 0, len(s))
    for f in funcs:
        hits += return_hits(s, f)
    for h in hits:
        h["file"] = rel_path
        inner = None
        for f in funcs:
            if f["init_start"] <= h["pos"] <= f["end"]:
                if inner is None or f["start"] > inner["start"]:
                    inner = f
        h["func"] = inner["name"] if inner else "<fora de funcao>"
        h["func_line"] = inner["line"] if inner else 0
        h["func_noexcept"] = inner["noexcept"] if inner else False
        h["owner"] = inner["owner"] if inner else None
        prot = False
        if inner:
            for (o, c, types) in inner["tries"]:
                if o <= h["pos"] <= c and effective_catch(types):
                    prot = True
        h["protected"] = prot
        k = h["kind"]
        t = h["type"]
        if t == "errcopy":
            # FAMILIA C (copia de gltfx_err) - "C" so' para as tres
            # formas que SAO copia (copy-chain/copy-accessor/
            # copy-named) E so' quando err_copy_is_noexcept e' False -
            # prvalue/moved/outro nao copiam e caem em "-" de qualquer
            # jeito (nunca contam como familia B por acidente do else
            # generico logo abaixo).
            #
            # ERR-COPY-FIX (F4): a pergunta que decide o "achado" NAO
            # e' mais so' "que FORMA textual e' esta chamada?" - e'
            # "esta FORMA e' copia, E a copia de gltfx_err ainda NAO e'
            # noexcept?" (plano.md secao 6). err_copy_is_noexcept vem
            # de fora (real_main() le' include/glintfx/core/err.hpp de
            # verdade; --selftest passa True/False explicito por
            # fixture, nunca le' o header real - GODS_LAWS.md L-43:
            # a calibracao prova os dois sentidos, nunca um so').
            # Quando o tipo E' noexcept (ESCOPO.md Decisao 17, estado
            # real desde o commit f0dbea6), TODA copia de gltfx_err
            # vira "-" aqui, mesmo desprotegida - ela nao mata mais o
            # processo, absolvicao por MEDICAO (static_assert em
            # err.hpp e' o guardiao irmao de TIPO; este e' o de TEXTO).
            is_pattern_copy = k in ("copy-chain", "copy-accessor", "copy-named")
            fam = "C" if (is_pattern_copy and not err_copy_is_noexcept) else "-"
        elif t in PROXY_NOEXCEPT and k in ("default-decl", "default-temp", "move-decl", "move-temp",
                                          "return-default", "return-move"):
            fam = "A"
        elif t in PROXY_NOEXCEPT and k == "return-local(move-se-sem-NRVO)":
            fam = "A?"
        elif t in ALLOC_NOT_NOEXCEPT_DEFAULT and k.startswith("default"):
            fam = "B-msvc-only"
        elif t == "function":
            fam = "B?" if k.startswith("args") else "-"
        elif k == "substr":
            fam = "B-ambiguo-substr"
        else:
            fam = "B"
        h["family"] = fam
        h["site"] = (h["file"], h["func"], f"{t}:{k}")
    return funcs, hits


def resolve_string_view_substr(all_files_text):
    """Segunda passada (a mesma que varre_noexcept.py faz): separa
    substr() de std::string_view (nao aloca) de substr() de
    std::string (aloca), por NOME declarado - texto, nao tipo (ver o
    cabecalho deste script, 'o que esta regua NAO ve')."""
    sv_names, str_names = set(), set()
    for t in all_files_text.values():
        for m in re.finditer(r"std::(?:w)?string_view\s+(?:const\s+)?&?\s*([A-Za-z_]\w*)", t):
            sv_names.add(m.group(1))
        for m in re.finditer(r"std::(?:w)?string\s+(?:const\s+)?&?\s*([A-Za-z_]\w*)", t):
            str_names.add(m.group(1))
    return sv_names, str_names


# Palavras que aparecem antes de um identificador sem serem TIPO (`return x`, `delete p`, ...).
NOT_A_TYPE = {"return", "delete", "new", "else", "case", "goto", "throw", "using", "typename",
              "co_return", "co_yield", "sizeof", "namespace", "operator", "if", "while", "for",
              "do", "switch", "auto", "decltype", "typedef", "friend", "explicit", "noexcept"}


# Tipos escalares: um nome declarado com eles (um parametro `std::size_t pieces`) nao pode ser
# receptor de metodo nenhum, entao nao conta como "tambem declarado com tipo da STL".
SCALAR_TYPE = re.compile(
    r"^(?:std::)?(?:u?int(?:8|16|32|64)?_t|size_t|ptrdiff_t|intptr_t|uintptr_t|int|unsigned|long|"
    r"short|char|bool|float|double|void)$")


def _last_component(type_text):
    """`draw2d::triangle_batch<...>` -> `triangle_batch` (o nome curto da classe)."""
    base = re.sub(r"<.*", "", type_text).strip()
    return base.split("::")[-1]


def build_declaration_index(names, all_files_text):
    """D-B4-4 (errata sec. 22): {nome: {tipos}} para TODOS os `names`, numa passada por arquivo
    (uma regex por arquivo sobre a alternancia dos nomes) em vez de uma varredura da arvore por
    nome. Um nome vira tipo de uma declaracao (`Tipo nome`, `Tipo &nome`, `const Tipo *nome`:
    variavel, membro ou parametro); declarado com `auto`, com `decltype(...)`, em structured
    binding, em range-for ou em init-capture (`[nome = ...]`) o tipo e' DESCONHECIDO e entra
    como UNKNOWN_TYPE (quem chama trata como acusado, fail-closed). Texto, nao tipo - a mesma
    regua de nomes de resolve_string_view_substr()."""
    index = {name: set() for name in names}
    if not index:
        return index
    alt = "|".join(re.escape(n) for n in sorted(index, key=len, reverse=True))
    typed = re.compile(
        r"(?<![\w:])((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*(?:<[^;(){}=]*?>)?)(?=[\s&*])\s*(?:const\b\s*)?[&*]*\s*"
        r"(" + alt + r")\b(?=\s*[;=,){(\[])")
    auto_tail = re.compile(r"\bauto\b([^;(){}=]*)")
    decltype_tail = re.compile(r"\bdecltype\s*\([^)]*\)([^;(){}=]*)")
    capture = re.compile(r"(?<=[\[,])\s*&?\s*(" + alt + r")\s*=(?!=)")
    ident = re.compile(r"[A-Za-z_]\w*")
    for t in all_files_text.values():
        for m in typed.finditer(t):
            first = m.group(1).split("::")[0]
            if first in NOT_A_TYPE or _last_component(m.group(1)) in NOT_A_TYPE:
                continue
            index[m.group(2)].add(m.group(1))
        for tail in (auto_tail, decltype_tail):
            for m in tail.finditer(t):
                for word in ident.findall(m.group(1)):
                    if word in index:
                        index[word].add(UNKNOWN_TYPE)
        for m in capture.finditer(t):
            index[m.group(1)].add(UNKNOWN_TYPE)
    return index


def declared_types_of(name, all_files_text):
    """Um nome so': o mesmo indice, uma implementacao so' (nenhuma segunda copia que possa divergir)."""
    return build_declaration_index({name}, all_files_text)[name]


UNKNOWN_TYPE = "<tipo-desconhecido>"


def _match_paren(t, open_pos):
    """Indice logo apos o `)` que casa com o `(` em `open_pos` (ou len(t))."""
    depth, i = 0, open_pos
    while i < len(t):
        if t[i] == "(":
            depth += 1
        elif t[i] == ")":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return len(t)


def class_method_is_noexcept(type_text, method, all_files_text):
    """TODAS as declaracoes de `method(...)` no corpo de TODA `class|struct Nome {...}` de mesmo
    nome curto, em qualquer arquivo da arvore, sao noexcept (e ha pelo menos uma). Uma sobrecarga
    sem noexcept, uma classe que nao acha, ou nenhuma declaracao: False (fail-closed). Declaracao
    = a chamada precedida de um tipo de retorno (identificador, `>`, `*` ou `&`, que nao seja
    `return`/`else`/...), nunca de `.`, `->`, `(` ou `=`."""
    short = _last_component(type_text)
    head = re.compile(r"\b(?:class|struct)\s+" + re.escape(short) + r"\b[^;{]*\{")
    call = re.compile(r"(?<![\w.>])" + re.escape(method) + r"\s*\(")
    not_ret = {"return", "else", "co_return", "throw", "new", "delete", "case", "goto", "do"}
    classes = 0
    declared = 0
    for t in all_files_text.values():
        for m in head.finditer(t):
            classes += 1
            depth, i = 1, m.end()
            while i < len(t) and depth:
                depth += 1 if t[i] == "{" else -1 if t[i] == "}" else 0
                i += 1
            body = t[m.end():i]
            for c in call.finditer(body):
                before = body[:c.start()].rstrip()
                if not before or not (before[-1].isalnum() or before[-1] in "_>*&"):
                    continue
                prev_word = re.search(r"([A-Za-z_]\w*)$", before)
                if prev_word and prev_word.group(1) in not_ret:
                    continue
                after = body[_match_paren(body, c.end() - 1):]
                stop = min([k for k in (after.find("{"), after.find(";"), after.find("=")) if k >= 0]
                           or [len(after)])
                declared += 1
                if not re.search(r"\bnoexcept\b", after[:stop]):
                    return False
    return classes > 0 and declared > 0


# RECEPTOR RESOLVIDO PELO MEMBRO DA CLASSE DONA (conserto do falso positivo de renderer_2d_impl::create,
# 15/12/2026). Antes o receptor era resolvido SO' pelo nome em toda a arvore: um membro `pieces` de outra
# classe (app_pieces, app_impl.hpp) fazia o nome ter um tipo sem `reserve`, e a regra, fechada por
# padrao, acusava o `pieces.reserve` do create, que e' piece_list::reserve, noexcept. Agora a funcao
# acha a classe dona (a do cabecalho `Classe::funcao`, ou a que a contem no corpo) e resolve o membro
# SO' na declaracao dessa classe. Sem classe dona ou sem o membro la', cai na regra por nome, igual antes.
CLASS_HEAD_RE = re.compile(r"\b(?:class|struct)\s+([A-Za-z_]\w*)\b[^;{()]*\{")


def class_bodies(s):
    """(nome, indice da '{', indice da '}') de cada class/struct com corpo em s."""
    out = []
    for m in CLASS_HEAD_RE.finditer(s):
        o = m.end() - 1
        c = match_forward(s, o, "{", "}")
        if c > o:
            out.append((m.group(1), o, c))
    return out


def owner_of_function(f, class_spans):
    """Classe dona de uma funcao: `Classe::funcao(` no cabecalho (definicao fora do corpo da classe);
    senao, a classe mais interna que contem a funcao (definicao dentro do corpo)."""
    # O nome da funcao ja vem qualificado quando e' definida fora da classe ("first::fill").
    parts = f["name"].split("::")
    if len(parts) >= 2:
        return parts[-2]
    best = None
    for name, o, c in class_spans:
        if o < f["start"] <= c and (best is None or o > best[1]):
            best = (name, o)
    return best[0] if best else None


def build_class_index(all_files_text):
    """{nome curto da classe: [(texto do corpo, ...)]} de todas as class/struct da arvore, numa passada."""
    index = {}
    for text in all_files_text.values():
        for name, o, c in class_bodies(text):
            index.setdefault(name, []).append(text[o + 1:c])
    return index


MEMBER_DECL_RE = r"([A-Za-z_][\w:]*(?:<[^;{{}}()]*>)?)\s*(?:[*&]\s*)?\b{member}\b\s*(?:=[^;{{}}]*|\{{[^;{{}}]*\}})?;"


def class_member_types(owner, member, class_index):
    """Tipos declarados do membro `member` DENTRO da classe `owner` (vazio se a classe ou o membro nao
    aparecem). Texto, nao tipo: a mesma aproximacao do resto do portao."""
    types = set()
    for body in class_index.get(owner, []):
        for m in re.finditer(MEMBER_DECL_RE.format(member=re.escape(member)), body):
            types.add(m.group(1))
    return types


def receiver_is_project_noexcept(recv, method, all_files_text, index=None, class_cache=None,
                                 owner=None, class_index=None):
    """D-B4-3 (errata sec. 20): o receptor e' resolvido pelo TIPO DECLARADO. Absolvido so' quando
    o nome e' declarado APENAS com tipos do projeto (nada de `std::`, nada de contentor da STL) e
    o metodo de mesmo nome e' noexcept em CADA um deles. Nome declarado tambem com tipo da STL,
    sem declaracao achada, ou com um metodo sem noexcept: continua acusado."""
    if not recv:
        return False
    scoped = class_member_types(owner, recv, class_index) if owner and class_index is not None else set()
    if scoped:
        declared = scoped
    else:
        declared = index[recv] if index is not None and recv in index else declared_types_of(recv, all_files_text)
    types = {ty for ty in declared if not SCALAR_TYPE.match(ty)}
    if not types:
        return False
    for ty in types:
        if ty == UNKNOWN_TYPE or ty.startswith("std::") or _last_component(ty) in CONTAINERS:
            return False
        key = (_last_component(ty), method)
        if class_cache is not None and key in class_cache:
            noexcept_here = class_cache[key]
        else:
            noexcept_here = class_method_is_noexcept(ty, method, all_files_text)
            if class_cache is not None:
                class_cache[key] = noexcept_here
        if not noexcept_here:
            return False
    return True


def analyze_tree(files, err_copy_is_noexcept=False):
    """files: lista de (rel_path, texto_bruto). Devolve dict com
    all_funcs, all_hits, allocs_B (funcoes com alocacao B direta e
    desprotegida) e inherited (propagacao transitiva por nome).

    err_copy_is_noexcept: repassado a analyze_source() para cada
    arquivo - ver o docstring de analyze_source() para o que este
    parametro decide (familia C)."""
    all_files_text = {rel: strip_comments_and_literals(text) for rel, text in files}
    sv_names, str_names = resolve_string_view_substr(all_files_text)

    all_funcs, all_hits = [], []
    per_file = [(rel, analyze_source(text, rel, err_copy_is_noexcept=err_copy_is_noexcept)) for rel, text in files]
    # D-B4-4: the receivers whose declared type has to be resolved (one index for the whole run, one pass
    # per file), and a cache of "does class X declare method Y noexcept" by (short class name, method).
    receivers = {h.get("recv") for _rel, (_funcs, hits) in per_file for h in hits
                 if h["family"] == "B" and h["type"] == "metodo" and h.get("recv")}
    receiver_index = build_declaration_index(receivers, all_files_text)
    class_cache = {}
    class_index = build_class_index(all_files_text)
    for rel, (funcs, hits) in per_file:
        for h in hits:
            if h["family"] == "B-ambiguo-substr":
                if h.get("recv") in sv_names and h.get("recv") not in str_names:
                    h["family"] = "-"
                elif h.get("recv") in sv_names and h.get("recv") in str_names:
                    h["family"] = "B-ambiguo"
                else:
                    h["family"] = "B"
            elif (h["family"] == "B" and h["type"] == "metodo"
                  and receiver_is_project_noexcept(h.get("recv"), h["kind"], all_files_text,
                                                   receiver_index, class_cache, h.get("owner"),
                                                   class_index)):
                h["family"] = "-"
        all_funcs.extend(funcs)
        all_hits.extend(hits)

    by_name = {}
    for f in all_funcs:
        by_name.setdefault(f["name"], []).append(f)

    allocs_B = {}
    for h in all_hits:
        if h["family"] in ("B", "B-msvc-only") and not h["protected"] and h["func"] != "<fora de funcao>":
            allocs_B.setdefault(h["func"], set()).add(f"{h['file']}:{h['line']}:{h['kind']}")

    src_cache = all_files_text
    changed = True
    inherited = {}
    rounds = 0
    while changed and rounds < 12:
        changed = False
        rounds += 1
        for f in all_funcs:
            s = src_cache.get(f["file"], "")
            for c in f["calls"]:
                if c in STL_LIKE or c == f["name"]:
                    continue
                if c in allocs_B or c in inherited:
                    unprotected_call = False
                    for m in re.finditer(r"(?<![\w.>])" + re.escape(c) + r"\s*\(", s[f["init_start"]:f["end"]]):
                        pos = f["init_start"] + m.start()
                        covered = any(o <= pos <= cl and effective_catch(types) for (o, cl, types) in f["tries"])
                        if not covered:
                            unprotected_call = True
                            break
                    if not unprotected_call:
                        continue
                    key = f["name"]
                    tag = f"via {c}"
                    if tag not in inherited.get(key, set()):
                        inherited.setdefault(key, set()).add(tag)
                        changed = True

    return {"funcs": all_funcs, "hits": all_hits, "allocs_B": allocs_B, "inherited": inherited}


# ============================================================
# ENUMERACAO (git ls-files -z, escopo src/ include/)
# ============================================================

def enumerate_tracked_files(root):
    try:
        proc = subprocess.run(
            ["git", "ls-files", "-z", "--",
             "src/*.cpp", "src/*.hpp", "src/*.h",
             "include/*.hpp", "include/*.h"],
            cwd=str(root), capture_output=True, check=True,
        )
    except (OSError, subprocess.CalledProcessError) as exc:
        fail(
            f"'git ls-files' falhou em '{root}' - varredura recusada, nunca presumida vazia "
            f"(GODS_LAWS.md GL-40): {exc}"
        )
    names = [p for p in proc.stdout.decode("utf-8", errors="replace").split("\0") if p]
    return sorted(names)


# ============================================================
# ARQUIVO DE EXCECOES DE FAMILIA B (tests/noexcept_alloc_exceptions.txt)
# ============================================================

VALID_EXCEPTION_TYPES_PREFIX = "DECISAO-LIDER:"
VALID_EXCEPTION_TYPE_TOOL = "FALSO-POSITIVO-DA-REGUA"


def parse_b_exceptions(text, source_label="tests/noexcept_alloc_exceptions.txt"):
    exceptions = {}
    errors = []
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) != 5:
            errors.append(
                f"{source_label}: linha malformada (esperava 5 campos separados por '|', "
                f"achou {len(parts)}): {line!r}"
            )
            continue
        caminho, funcao, tipo, razao, item = parts
        if tipo != VALID_EXCEPTION_TYPE_TOOL and not tipo.startswith(VALID_EXCEPTION_TYPES_PREFIX):
            errors.append(
                f"{source_label}: tipo invalido {tipo!r} para {caminho}|{funcao} (esperado "
                f"{VALID_EXCEPTION_TYPE_TOOL!r} ou {VALID_EXCEPTION_TYPES_PREFIX!r}DD/MM/AAAA)"
            )
            continue
        exceptions[(caminho, funcao)] = {
            "tipo": tipo, "razao": razao, "item": item, "raw": line,
        }
    return exceptions, errors


# ============================================================
# BASELINE DE FAMILIA A (tests/noexcept_alloc_family_a_baseline.txt)
# ============================================================

def parse_family_a_baseline(text, source_label="tests/noexcept_alloc_family_a_baseline.txt"):
    sites = set()
    errors = []
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) != 3:
            errors.append(
                f"{source_label}: linha malformada (esperava 3 campos 'caminho|funcao|forma', "
                f"achou {len(parts)}): {line!r}"
            )
            continue
        sites.add(tuple(parts))
    return sites, errors


# ============================================================
# BASELINE DE FAMILIA C - copia de gltfx_err
# (tests/noexcept_alloc_err_copy_baseline.txt, TODO.md ERR-COPY-GATE)
# ============================================================

def parse_err_copy_baseline(text, source_label="tests/noexcept_alloc_err_copy_baseline.txt"):
    """MESMO formato de 3 campos que a familia A ja usa
    ('caminho|campo2|campo3') - reaproveita o parser generico em vez
    de duplicar 15 linhas identicas so' para trocar o nome do arquivo
    (GODS_LAWS.md L-33, DRY). A CATRACA em si (novos/orfaos contra
    esta base) FOI temporaria por desenho: F3 gravou aqui os 129
    defeitos reais medidos em 18/09/2026 para o CI nao ficar vermelho
    ate' o conserto (ERR-COPY-FIX, F4) fechar - F4 esvaziou o arquivo
    nesta mesma fatia (ERR-COPY-GATE fecha o ciclo), e a partir daqui
    QUALQUER sitio de familia C volta a reprovar na hora
    (arquivo=vazio - sitio novo=todos). Nunca uma tolerancia
    permanente."""
    return parse_family_a_baseline(text, source_label=source_label)


# ============================================================
# TODO.md - so para a regra de morte de item (mesmo parse de
# check_test_parity.py/check_measured_parity.py)
# ============================================================

_TODO_ROW_RE = re.compile(r"^\|.*\|$")


def parse_todo_status(text):
    status_by_item = {}
    for line in text.splitlines():
        line = line.rstrip("\n")
        if not _TODO_ROW_RE.match(line.strip()):
            continue
        parts = line.split("|")
        if len(parts) != 12:
            continue
        item_id = parts[2].strip()
        status_text = parts[9].strip()
        if not item_id or item_id in ("ID", "---") or set(item_id) <= {"-"}:
            continue
        status_by_item[item_id] = {
            "status_text": status_text,
            "concluded": status_text.startswith("✅"),
        }
    return status_by_item


def validate_item_deaths(items_by_key, todo_status, todo_text, label):
    """items_by_key: {chave: item_id}, chave so para a mensagem. Regra
    de morte (mesma de check_test_parity.py/check_measured_parity.py):
    item concluido em TODO.md, ou item que nao existe em lugar nenhum
    (nem tabela nem prosa entre crases), reprova - exceto SEM-PENDENCIA."""
    errors = []
    for key, item in items_by_key.items():
        if item == SEM_PENDENCIA:
            continue
        status = todo_status.get(item)
        if status is not None:
            if status["concluded"]:
                errors.append(
                    f"{label} {key}: aponta para o item {item!r}, marcado como CONCLUIDO "
                    f"({status['status_text']}) em TODO.md - regra 'concluido sem par': "
                    "apague esta linha"
                )
            continue
        if todo_text is not None and f"`{item}`" in todo_text:
            continue
        errors.append(
            f"{label} {key}: cita item {item!r}, que nao existe em TODO.md (nem na tabela "
            "nem como `id` entre crases em prosa) - ponteiro para o nada"
        )
    return errors


# ============================================================
# "O QUE ESTA REGUA NAO VE" - impresso SEMPRE, junto do zero
# (GODS_LAWS.md L-43, defeito 3 da secao 8 do plano da fatia)
# ============================================================

BLIND_SPOTS_TEXT = (
    "o que esta regua NAO ve (declarado, nunca implicito): concatenacao com + / +=,\n"
    "  std::optional<contentor>::emplace, construcao de std::variant fora da forma\n"
    "  ::ok(std::move(...)), sobrecargas colapsadas por nome, lambda anonima cujo\n"
    "  corpo aloca fora do texto\n"
    "COPIA DE CONTENTOR POR ATRIBUICAO (destino = origem;) e INVISIVEL INTEIRA, nas\n"
    "  DUAS familias, NAO SO na A: struct inteira com vetor por dest = other, ou\n"
    "  atribuicao direta pra dentro de um MEMBRO ja existente (inclusive pra dentro\n"
    "  de std::optional<std::vector<...>>) - medido contra gl_context_facade.cpp:329\n"
    "  (consertado em 7a34bb2): plantado de volta, o motor devolveu\n"
    "  familia_B_achados=0 - ESTE CASO MATA EM QUALQUER UM DOS CINCO SISTEMAS, em\n"
    "  Release, nao so no modo de depuracao da Microsoft; marcado por fixture em\n"
    "  fixtures/noexcept_alloc/gap_optional_vector_assignment.cpp (--selftest)\n"
    "familia_A_linha_de_base cobre SO construcao DIRETA de vector/string - tipo do\n"
    "  projeto que carrega vector/string por MEMBRO (composicao) fica de fora, cerca\n"
    "  de 80 sitios adicionais medidos a mao (RELATORIO.md), que podem crescer SEM\n"
    "  este portao perceber; decisao do lider, 18/09/2026, ESCOPO.md Decisao 13\n"
    "FAMILIA C (copia de gltfx_err, TODO.md ERR-COPY-GATE) e' ancorada por NOME\n"
    "  (gltfx_err) e por chamada literal (::err() - copia por OUTRA via (atribuicao\n"
    "  direta, referencia so' copiada varias chamadas depois, funcao auxiliar do\n"
    "  projeto que devolve gltfx_err& e nao se chama with_*) fica invisivel; a\n"
    "  medicao de 'a copia ainda mata?' (parse_err_copy_ctor_noexcept) so' le' a\n"
    "  declaracao do CONSTRUTOR DE COPIA em err.hpp - um segundo caminho de copia\n"
    "  implicita por outra assinatura ficaria fora do texto buscado; a garantia\n"
    "  real e' o static_assert de is_nothrow_copy_constructible_v em err.hpp\n"
    "  (portao de TIPO, guardiao irmao deste script). ERR-COPY-FIX (F4, f0dbea6)\n"
    "  tornou a copia noexcept de verdade; a base congelada\n"
    "  (tests/noexcept_alloc_err_copy_baseline.txt) foi ESVAZIADA nesta fatia -\n"
    "  qualquer sítio de família C que reaparecer reprova na hora, sem tolerância\n"
    "substr() sobre nome declarado como std::string_view E como std::string em\n"
    "  algum ponto da árvore (B-ambiguo) não é decidido pelo texto: o portão conta\n"
    "  e lista cada caso, e só aprova o número declarado em\n"
    "  FAMILY_B_AMBIGUOUS_SUBSTR_DECLARED, por (arquivo, função, receptor)"
)


# NOEXCEPT-AMBIGUO-DECLARADO (leader decision, 2026-12-22, via AskUserQuestion: "Declarar e contar"):
# a substr() call on a receiver whose name is declared both as std::string_view AND as std::string
# (resolve_string_view_substr() reads the name, not the type) may or may not allocate. Before this
# slice the case dropped out of the report without a count. Now every case inside noexcept without
# an effective try is counted and listed on every run, and the count per (file, function, receiver)
# is EXACT: one extra case fails the gate (the leader reviews changes to this table before accepting
# them), and one fewer also fails (a stale table must not leave slack for another case to return
# silently). Counting is per key, never a set: match_an_ident has TWO substr calls on the same
# receiver, and a third one must fail. Measured on 2026-12-24 with the failure line writing its detail through printable_escape (no substr on the detail): 4 cases in 3 keys.
FAMILY_B_AMBIGUOUS_SUBSTR_DECLARED = (
    (("src/gfss/anb_parse.cpp", "ascii_case_insensitive_starts_with", "text"), 1),
    (("src/gfss/anb_parse.cpp", "match_an_ident", "name"), 2),
    (("src/gfui/attribute_match.cpp", "includes_holds", "value"), 1),
)


def ambiguous_substr_sites(hits):
    """The B-ambiguo cases that count: inside a noexcept function, without an effective try, and inside
    a named function. The try and named-function conditions match allocs_B in analyze_tree(); the noexcept
    condition is added here. Returns the list sorted by file and line."""
    sites = [h for h in hits
             if h["family"] == "B-ambiguo" and h["func_noexcept"] and not h["protected"]
             and h["func"] != "<fora de funcao>"]
    return sorted(sites, key=lambda h: (h["file"], h["line"]))


def compare_ambiguous_substr(sites, declared):
    """(above, below): the keys whose case count exceeds the declared count, and the keys that fell
    below it (including declared keys that disappeared). Each item is (key, seen, declared)."""
    seen = {}
    for h in sites:
        key = (h["file"], h["func"], h.get("recv") or "")
        seen[key] = seen.get(key, 0) + 1
    expected = dict(declared)
    above = sorted((k, n, expected.get(k, 0)) for k, n in seen.items() if n > expected.get(k, 0))
    below = sorted((k, seen.get(k, 0), n) for k, n in expected.items() if seen.get(k, 0) < n)
    return above, below


# ============================================================
# RELATORIO
# ============================================================

def run_gate(root, exceptions_text, baseline_text, todo_text, calibration_dir,
             enumerate_fn=enumerate_tracked_files, read_fn=None,
             err_copy_baseline_text=None, enforce_err_copy_universe_floor=False,
             err_copy_is_noexcept=False, ambiguous_substr_declared=()):
    """O portao inteiro, como uma funcao pura o bastante para
    --selftest poder chamar com fixtures em vez de tocar o disco real
    quando faz sentido. Devolve (report_lines, ok, findings) -
    report_lines e a saida de duas camadas; ok e o veredicto; findings
    e um dict com o detalhe nomeado dos achados, para os controles do
    --selftest inspecionarem sem re-parsear texto.

    err_copy_is_noexcept: repassado a analyze_tree() para o scan REAL
    (decide se a familia C ainda acusa). Default False preserva todo
    chamador anterior a ERR-COPY-FIX; so' real_main() passa True, e
    so' depois de MEDIR contra include/glintfx/core/err.hpp de
    verdade via parse_err_copy_ctor_noexcept() (nunca assumido aqui)."""
    if read_fn is None:
        def read_fn(path):
            return path.read_text(encoding="utf-8", errors="replace")

    lines = []
    reasons = []

    # ---- DEGRAU 1: arquivos_encontrados == 0 reprova ----
    rel_paths = enumerate_fn(root)
    # GATE-SYMLINK-ENUMERATION (slice 3, refinement): only a symbolic link to a
    # DIRECTORY leaves the scan; it is only counted and declared, never opened
    # (reading a directory raised IsADirectoryError and failed the whole repo).
    # A link to a FILE is read through the link, as before; a broken link
    # (is_dir() False) keeps the old behavior.
    vinculos = {rel for rel in rel_paths if (root / rel).is_symlink() and (root / rel).is_dir()}
    if vinculos:
        rel_paths = [rel for rel in rel_paths if rel not in vinculos]
        lines.append(
            f"{len(vinculos)} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)"
        )
    arquivos_encontrados = len(rel_paths)

    files = []
    arquivos_analisados = 0
    arquivos_pulados = 0
    for rel in rel_paths:
        try:
            text = read_fn(root / rel)
        except OSError as exc:
            arquivos_pulados += 1
            reasons.append(f"arquivo pulado (erro de leitura): {rel} ({exc})")
            arquivos_analisados += 1
            continue
        files.append((rel, text))
        arquivos_analisados += 1

    # ---- DEGRAU 2: analisados != encontrados reprova (armadilha do lote) ----
    if arquivos_analisados != arquivos_encontrados:
        reasons.append(
            f"cobertura perdida: encontrados={arquivos_encontrados}, "
            f"analisados={arquivos_analisados} - o lote parou no meio (GODS_LAWS.md L-36)"
        )

    tree = analyze_tree(files, err_copy_is_noexcept=err_copy_is_noexcept)
    funcoes = len(tree["funcs"])
    funcoes_noexcept = sum(1 for f in tree["funcs"] if f["noexcept"])

    # ---- DEGRAU 3: funcoes_noexcept == 0 reprova ----
    if funcoes_noexcept == 0:
        reasons.append(
            "funcoes_noexcept=0 - uma regua que deixou de casar chaves acha zero funcao e "
            "imprime zero achado, o que parece limpeza mas e varredura quebrada (GODS_LAWS.md GL-40)"
        )

    # ---- DEGRAU 4: calibracao roda em TODA execucao ----
    # LE SEMPRE DO DISCO REAL, nunca via `read_fn` (que --selftest pode
    # injetar como um duble apontando para uma arvore sintetica
    # completamente diferente) - a calibracao prova a REGUA contra as
    # duas fixtures fixas do repositorio, nunca contra o que quer que
    # o chamador tenha simulado como "arvore".
    calib_dirty_path = calibration_dir / "calib_dirty_complex_match.cpp"
    calib_clean_path = calibration_dir / "calib_clean_complex_match.cpp"
    calib_ok = True
    calib_detail = "nao rodada"
    try:
        dirty_text = calib_dirty_path.read_text(encoding="utf-8")
        clean_text = calib_clean_path.read_text(encoding="utf-8")
        dirty_tree = analyze_tree([("calib_dirty_complex_match.cpp", dirty_text)])
        clean_tree = analyze_tree([("calib_clean_complex_match.cpp", clean_text)])
        dirty_reproved = _tree_has_any_finding(dirty_tree)
        clean_reproved = _tree_has_any_finding(clean_tree)
        if dirty_reproved and not clean_reproved:
            acc_line = next(iter(dirty_reproved))
            calib_detail = f"fixture_suja=ACUSADA(linha {acc_line}) fixture_limpa=ABSOLVIDA"
        else:
            calib_ok = False
            calib_detail = (
                f"FALHOU: fixture_suja acusada={bool(dirty_reproved)}, "
                f"fixture_limpa acusada={bool(clean_reproved)} (esperava suja=True, limpa=False)"
            )
            reasons.append(
                f"calibracao reprovou: {calib_detail} - a regua nao esta calibrada, nada "
                "abaixo dela pode ser confiado (GODS_LAWS.md L-43)"
            )
    except OSError as exc:
        calib_ok = False
        calib_detail = f"FALHOU: fixture de calibracao ilegivel ({exc})"
        reasons.append(f"calibracao nao rodou: {calib_detail}")

    # ---- DEGRAU 4b: calibracao da FAMILIA C (copia de gltfx_err),
    # roda em TODA execucao, mesma logica do DEGRAU 4 acima - le
    # SEMPRE do disco real (calibration_dir), nunca via `read_fn`.
    # Os DOIS arquivos sao os MESMOS usados pelo --selftest (nunca uma
    # fixture so' para a calibracao): bad_err_copy_accessor.cpp
    # mimetiza a forma REAL, hoje desprotegida, de
    # src/platform/wayland/seat_adapter.cpp:88 (`seat_proxy.err()`
    # dentro de `open() noexcept`, sem `try`) e TEM de ser acusada;
    # good_err_copy_in_try.cpp mimetiza a forma REAL, ja' consertada,
    # de src/platform/gl/gpu_enumeration_facade.cpp:92/:154 (idioma
    # FIX-OOM-B9) e TEM de ser absolvida.
    err_copy_calib_dirty_path = calibration_dir / "bad_err_copy_accessor.cpp"
    err_copy_calib_clean_path = calibration_dir / "good_err_copy_in_try.cpp"
    err_copy_calib_ok = True
    err_copy_calib_detail = "nao rodada"
    try:
        ec_dirty_text = err_copy_calib_dirty_path.read_text(encoding="utf-8")
        ec_clean_text = err_copy_calib_clean_path.read_text(encoding="utf-8")
        ec_dirty_tree = analyze_tree([("bad_err_copy_accessor.cpp", ec_dirty_text)])
        ec_clean_tree = analyze_tree([("good_err_copy_in_try.cpp", ec_clean_text)])
        ec_dirty_reproved = _tree_has_any_finding(ec_dirty_tree)
        ec_clean_reproved = _tree_has_any_finding(ec_clean_tree)
        if ec_dirty_reproved and not ec_clean_reproved:
            ec_line = next(iter(ec_dirty_reproved))
            err_copy_calib_detail = (
                f"fixture_suja=ACUSADA(linha {ec_line}, mimetiza "
                "seat_adapter.cpp:88) fixture_limpa=ABSOLVIDA(mimetiza "
                "gpu_enumeration_facade.cpp:92/:154)"
            )
        else:
            err_copy_calib_ok = False
            err_copy_calib_detail = (
                f"FALHOU: fixture_suja acusada={bool(ec_dirty_reproved)}, "
                f"fixture_limpa acusada={bool(ec_clean_reproved)} (esperava suja=True, limpa=False)"
            )
            reasons.append(
                f"calibracao familia C reprovou: {err_copy_calib_detail} - o detector de copia "
                "de gltfx_err nao esta calibrado, nada abaixo dele pode ser confiado (GODS_LAWS.md L-43)"
            )
    except OSError as exc:
        err_copy_calib_ok = False
        err_copy_calib_detail = f"FALHOU: fixture de calibracao da familia C ilegivel ({exc})"
        reasons.append(f"calibracao familia C nao rodou: {err_copy_calib_detail}")

    # ---- DEGRAU 4c: calibracao NOS DOIS SENTIDOS do "err.hpp esta
    # noexcept?" (ERR-COPY-FIX, F4 - TODO.md ERR-COPY-GATE). O DEGRAU
    # 4b acima so' prova que a REGUA DE TEXTO acha o padrao de copia
    # QUANDO assume que o tipo ainda lanca (err_copy_is_noexcept=False,
    # o default de analyze_tree()) - nunca provou o outro lado. Este
    # degrau roda os MESMOS DOIS arquivos de novo, desta vez com
    # err_copy_is_noexcept=True, e exige que os DOIS sejam ABSOLVIDOS -
    # inclusive bad_err_copy_accessor.cpp, que continua textualmente
    # "desprotegido" (sem try) mas cuja copia agora NAO ALOCA MAIS
    # (ESCOPO.md Decisao 17). Sem este segundo sentido, "absolver por
    # medicao" vira "absolver por cegueira" - a mesma familia de
    # defeito que GODS_LAWS.md L-43 nomeia ("zero de varredura
    # estreita"): um portao que so' testa o lado que ja' sabia acusar
    # nunca prova que aprendeu a perdoar pelo motivo certo.
    err_copy_type_calib_ok = True
    err_copy_type_calib_detail = "nao rodada"
    try:
        et_dirty_tree = analyze_tree([("bad_err_copy_accessor.cpp", ec_dirty_text)], err_copy_is_noexcept=True)
        et_clean_tree = analyze_tree([("good_err_copy_in_try.cpp", ec_clean_text)], err_copy_is_noexcept=True)
        et_dirty_reproved = _tree_has_any_finding(et_dirty_tree)
        et_clean_reproved = _tree_has_any_finding(et_clean_tree)
        if not et_dirty_reproved and not et_clean_reproved:
            err_copy_type_calib_detail = (
                "com err_copy_is_noexcept=True, AS DUAS fixtures absolvidas "
                "(inclusive a desprotegida - a copia deixou de alocar)"
            )
        else:
            err_copy_type_calib_ok = False
            err_copy_type_calib_detail = (
                f"FALHOU: com err_copy_is_noexcept=True esperava as duas fixtures "
                f"absolvidas, achou fixture_suja acusada={bool(et_dirty_reproved)}, "
                f"fixture_limpa acusada={bool(et_clean_reproved)}"
            )
            reasons.append(
                f"calibracao familia C (sentido noexcept=True) reprovou: "
                f"{err_copy_type_calib_detail} - absolver por medicao virou absolver "
                "por cegueira (GODS_LAWS.md L-43)"
            )
    except OSError as exc:
        err_copy_type_calib_ok = False
        err_copy_type_calib_detail = f"FALHOU: fixture de calibracao da familia C ilegivel ({exc})"
        reasons.append(f"calibracao familia C (sentido noexcept=True) nao rodou: {err_copy_type_calib_detail}")

    # Segunda metade do DEGRAU 4c: calibra o PARSER de texto do header
    # (parse_err_copy_ctor_noexcept()) contra DUAS formas sinteticas da
    # declaracao do construtor de copia - nunca contra o err.hpp REAL
    # (que so' tem UM estado de cada vez, e por isso nunca prova os
    # dois sentidos sozinho). Mimetiza a forma REAL da declaracao
    # (GLINTFX_API + tipo + nome de parametro), inclusive o
    # construtor-de-codigo e o operator= de copia ao lado, que a busca
    # tem que ATRAVESSAR sem casar por engano (ver o docstring da
    # funcao para a razao de cada um).
    err_copy_parser_calib_header_sem_noexcept = (
        "class gltfx_err {\n"
        "public:\n"
        "    explicit gltfx_err(gltfx_err_code code) noexcept;\n"
        "    gltfx_err(const gltfx_err &other);\n"
        "    gltfx_err(gltfx_err &&other) noexcept;\n"
        "    gltfx_err &operator=(const gltfx_err &other) noexcept;\n"
        "};\n"
    )
    err_copy_parser_calib_header_com_noexcept = (
        "class gltfx_err {\n"
        "public:\n"
        "    explicit gltfx_err(gltfx_err_code code) noexcept;\n"
        "    GLINTFX_API gltfx_err(const gltfx_err &other) noexcept;\n"
        "    gltfx_err(gltfx_err &&other) noexcept;\n"
        "    gltfx_err &operator=(const gltfx_err &other) noexcept;\n"
        "};\n"
    )
    err_copy_parser_calib_sem = parse_err_copy_ctor_noexcept(err_copy_parser_calib_header_sem_noexcept)
    err_copy_parser_calib_com = parse_err_copy_ctor_noexcept(err_copy_parser_calib_header_com_noexcept)
    if err_copy_parser_calib_sem is False and err_copy_parser_calib_com is True:
        err_copy_type_calib_detail += (
            " | parser de header: forma-sem-noexcept=False, forma-com-noexcept=True - ok"
        )
    else:
        err_copy_type_calib_ok = False
        err_copy_type_calib_detail += (
            f" | FALHOU parser de header: forma-sem-noexcept={err_copy_parser_calib_sem!r} "
            f"(esperava False), forma-com-noexcept={err_copy_parser_calib_com!r} (esperava True)"
        )
        reasons.append(
            "calibracao do parser de parse_err_copy_ctor_noexcept() reprovou - "
            f"{err_copy_type_calib_detail} (GODS_LAWS.md L-43)"
        )

    # ---- FAMILIA B: achados bloqueantes ----
    b_exceptions, b_exc_errors = parse_b_exceptions(exceptions_text)
    reasons.extend(f"tests/noexcept_alloc_exceptions.txt: {e}" for e in b_exc_errors)
    todo_status = parse_todo_status(todo_text) if todo_text is not None else {}
    b_items_by_key = {f"{c}|{fn}": exc["item"] for (c, fn), exc in b_exceptions.items()}
    reasons.extend(
        validate_item_deaths(b_items_by_key, todo_status, todo_text, "tests/noexcept_alloc_exceptions.txt")
    )

    # SITIO-UNICO (conserto sobre defeito medido em 18/09/2026, achado F6:
    # a mesma funcao noexcept alcancada por MAIS DE UM caminho de
    # propagacao transitiva produzia DUAS entradas em tree["funcs"] para o
    # MESMO sitio real - mesmo arquivo, mesma linha, mesmo nome (a chamada
    # recursiva da propria funcao dentro do proprio corpo confunde
    # find_functions(), que reabre um "cabecalho" fantasma logo apos o
    # primeiro). Sem agrupar aqui, familia_B_achados publicava contagem de
    # LINHA EMITIDA, nunca de SITIO ENCONTRADO - o numero publicado nao
    # era o que aparentava (GODS_LAWS.md L-43: o entregavel e o RELATORIO,
    # nunca decoracao do motor). Agrupa por (arquivo, linha, nome) ANTES
    # de contar e ANTES de imprimir; funde direto/herdado por UNIAO -
    # NUNCA descarta o segundo caminho, so a CONTAGEM duplicada dele.
    grouped_sites = {}
    site_order = []
    for f in tree["funcs"]:
        if not f["noexcept"]:
            continue
        direct = tree["allocs_B"].get(f["name"])
        indirect = tree["inherited"].get(f["name"])
        if not direct and not indirect:
            continue
        site_key = (f["file"], f["line"], f["name"])
        if site_key not in grouped_sites:
            grouped_sites[site_key] = {"direct": set(), "indirect": set()}
            site_order.append(site_key)
        if direct:
            grouped_sites[site_key]["direct"].update(direct)
        if indirect:
            grouped_sites[site_key]["indirect"].update(indirect)

    b_findings = []
    for site_key in site_order:
        site_file, site_line, site_func = site_key
        merged = grouped_sites[site_key]
        exc = b_exceptions.get((site_file, site_func))
        finding = {
            "file": site_file, "func": site_func, "line": site_line,
            "direct": sorted(merged["direct"]),
            "indirect": sorted(merged["indirect"]),
            "covered": exc is not None,
        }
        b_findings.append(finding)
        if exc is None:
            reasons.append(
                f"familia B: {site_file}:{site_line} funcao {site_func}() e noexcept e aloca "
                f"sem try eficaz (direto={finding['direct']}, herdado={finding['indirect']}) - "
                "sem excecao em tests/noexcept_alloc_exceptions.txt (GODS_LAWS.md GL-22)"
            )

    familia_B_achados = sum(1 for x in b_findings if not x["covered"])
    familia_B_excecoes = sum(1 for x in b_findings if x["covered"])

    # ---- FAMILY B, ambiguous substr: declared and counted (NOEXCEPT-AMBIGUO-DECLARADO) ----
    # The default ambiguous_substr_declared is empty: a synthetic tree with one ambiguous case fails.
    ambiguous_sites = ambiguous_substr_sites(tree["hits"])
    ambiguous_above, ambiguous_below = compare_ambiguous_substr(ambiguous_sites, ambiguous_substr_declared)
    for (a_file, a_func, a_recv), seen, declared in ambiguous_above:
        reasons.append(
            f"família B ambígua: {a_file} função {a_func}() tem {seen} substr() sobre '{a_recv}' "
            f"(declarado como std::string_view e como std::string), declarado {declared} - caso novo, "
            "o líder decide (FAMILY_B_AMBIGUOUS_SUBSTR_DECLARED, decisão de 22/12/2026)"
        )
    for (a_file, a_func, a_recv), seen, declared in ambiguous_below:
        reasons.append(
            f"família B ambígua: {a_file} função {a_func}() tem {seen} substr() sobre '{a_recv}', "
            f"declarado {declared} - o caso sumiu; baixe o número em FAMILY_B_AMBIGUOUS_SUBSTR_DECLARED"
        )

    # ---- FAMILIA A: catraca ----
    baseline_sites, baseline_errors = parse_family_a_baseline(baseline_text)
    reasons.extend(f"tests/noexcept_alloc_family_a_baseline.txt: {e}" for e in baseline_errors)

    current_sites = set()
    for h in tree["hits"]:
        if h["family"] in ("A", "A?"):
            current_sites.add(h["site"])

    familia_A_novos = sorted(current_sites - baseline_sites)
    familia_A_orfaos = sorted(baseline_sites - current_sites)
    for site in familia_A_novos:
        reasons.append(
            f"familia A: sitio novo fora da linha de base: {site[0]}|{site[1]}|{site[2]} - "
            "acrescente a tests/noexcept_alloc_family_a_baseline.txt (ESCOPO.md Decisao 13) "
            "ou conserte (degrau 1/2/3 da escada, docs/api-conventions.md R3)"
        )
    for site in familia_A_orfaos:
        reasons.append(
            f"familia A: linha da baseline sem sitio correspondente (orfa): "
            f"{site[0]}|{site[1]}|{site[2]} - o sitio sumiu; remova a linha de "
            "tests/noexcept_alloc_family_a_baseline.txt"
        )

    # ---- FAMILIA C: copia de gltfx_err - catraca temporaria (F3/F4,
    # TODO.md ERR-COPY-GATE) ----
    if err_copy_baseline_text is None:
        err_copy_baseline_text = "# nenhum sitio na linha de base\n"
    err_copy_baseline_sites, err_copy_baseline_errors = parse_err_copy_baseline(err_copy_baseline_text)
    reasons.extend(f"tests/noexcept_alloc_err_copy_baseline.txt: {e}" for e in err_copy_baseline_errors)

    # copia_de_err_sitios_analisados: TODO sitio `::err(` encontrado,
    # copia ou nao (o UNIVERSO, piso da GL-40 - "o que o portao OLHOU",
    # nunca "o que ele ACHOU"). copia_de_err_achados: so' os que SAO
    # copia (familia C), dentro de noexcept, sem try eficaz.
    copia_de_err_sitios_analisados = sum(1 for h in tree["hits"] if h["type"] == "errcopy")
    err_copy_current_sites = set()
    for h in tree["hits"]:
        if h["type"] != "errcopy" or h["family"] != "C":
            continue
        if h["func_noexcept"] and not h["protected"]:
            err_copy_current_sites.add((h["file"], str(h["line"]), h["kind"]))

    # PISO (opt-in, GODS_LAWS.md GL-40): "analisados=0 e' varredura
    # quebrada; achados=0 e' desfecho legitimo depois do conserto -
    # nunca inverter os dois". Desligado por padrao porque
    # copia_de_err_sitios_analisados=0 e' o resultado NORMAL de
    # qualquer arvore sintetica de 1-2 arquivos que os OUTROS
    # controles do --selftest usam (eles nunca continham um `::err(`
    # e nao tem por que passar a conter) - real_main() liga este piso
    # explicitamente, porque so' ali "179" e' uma expectativa real
    # sobre ESTE projeto.
    if enforce_err_copy_universe_floor and copia_de_err_sitios_analisados == 0:
        reasons.append(
            "copia_de_err_sitios_analisados=0 - a varredura da familia C (copia de "
            "gltfx_err via '::err(') nao encontrou nenhum sitio na arvore real, o que "
            "parece limpeza mas e' regua quebrada (GODS_LAWS.md GL-40): a fabrica "
            "gltfx_rslt<T>::err() existe e e' chamada em toda a base"
        )

    err_copy_novos = sorted(err_copy_current_sites - err_copy_baseline_sites)
    err_copy_orfaos = sorted(err_copy_baseline_sites - err_copy_current_sites)
    for site in err_copy_novos:
        reasons.append(
            f"familia C (copia de gltfx_err): sitio novo fora da base congelada: "
            f"{site[0]}:{site[1]} ({site[2]}) - acrescente a "
            "tests/noexcept_alloc_err_copy_baseline.txt (ESCOPO.md Decisao 17, catraca "
            "temporaria ate' ERR-COPY-FIX) ou conserte"
        )
    for site in err_copy_orfaos:
        reasons.append(
            f"familia C (copia de gltfx_err): linha da base congelada sem sitio "
            f"correspondente (orfa): {site[0]}:{site[1]} ({site[2]}) - o sitio sumiu "
            "(conserto chegou?); remova a linha de "
            "tests/noexcept_alloc_err_copy_baseline.txt"
        )

    ok = not reasons

    # ---- RELATORIO, DUAS CAMADAS ----
    lines.append("[camada 1 - numeros crus]")
    lines.append("escopo: src/ include/ (arquivos rastreados por git ls-files)")
    lines.append(
        f"arquivos_encontrados={arquivos_encontrados}  arquivos_analisados={arquivos_analisados}  "
        f"arquivos_pulados={arquivos_pulados}"
    )
    lines.append(f"funcoes={funcoes}  funcoes_noexcept={funcoes_noexcept}")
    lines.append(f"calibracao: {calib_detail}")
    lines.append(f"calibracao_familia_C: {err_copy_calib_detail}")
    lines.append(f"calibracao_familia_C_tipo(err_copy_is_noexcept): {err_copy_type_calib_detail}")
    lines.append(f"gltfx_err_copia_e_noexcept={err_copy_is_noexcept}")
    lines.append(f"familia_B_achados={familia_B_achados}  familia_B_excecoes_declaradas={familia_B_excecoes}")
    lines.append(
        f"familia_B_ambiguos_substr={len(ambiguous_sites)}  "
        f"familia_B_ambiguos_declarados={sum(n for _k, n in ambiguous_substr_declared)}  "
        f"familia_B_ambiguos_acima={len(ambiguous_above)}  familia_B_ambiguos_abaixo={len(ambiguous_below)}"
    )
    for h in ambiguous_sites:
        lines.append(f"  ambíguo: {h['file']}:{h['line']} {h['func']}() substr sobre '{h.get('recv') or ''}'")
    lines.append(
        f"familia_A_sitios={len(current_sites)}  familia_A_linha_de_base={len(baseline_sites)}  "
        f"familia_A_novos={len(familia_A_novos)}  familia_A_orfaos={len(familia_A_orfaos)}"
    )
    lines.append(
        f"copia_de_err_sitios_analisados={copia_de_err_sitios_analisados}  "
        f"copia_de_err_achados={len(err_copy_current_sites)}  "
        f"copia_de_err_linha_de_base={len(err_copy_baseline_sites)}  "
        f"copia_de_err_novos={len(err_copy_novos)}  copia_de_err_orfaos={len(err_copy_orfaos)}"
    )
    lines.append("[camada 2 - criterio aplicado]")
    lines.append(BLIND_SPOTS_TEXT)
    if ok:
        lines.append("veredito: APROVADO")
    else:
        lines.append(f"veredito: REPROVADO ({len(reasons)} motivo(s)):")
        for r in reasons:
            lines.append(f"  - {r}")

    findings = {
        "b_findings": b_findings,
        "familia_A_novos": familia_A_novos,
        "familia_A_orfaos": familia_A_orfaos,
        "calib_ok": calib_ok,
        "arquivos_encontrados": arquivos_encontrados,
        "arquivos_analisados": arquivos_analisados,
        "funcoes_noexcept": funcoes_noexcept,
        "reasons": reasons,
        "err_copy_calib_ok": err_copy_calib_ok,
        "err_copy_type_calib_ok": err_copy_type_calib_ok,
        "err_copy_is_noexcept": err_copy_is_noexcept,
        "copia_de_err_sitios_analisados": copia_de_err_sitios_analisados,
        "err_copy_current_sites": sorted(err_copy_current_sites),
        "err_copy_novos": err_copy_novos,
        "err_copy_orfaos": err_copy_orfaos,
        "ambiguous_sites": [(h["file"], h["line"], h["func"], h.get("recv") or "") for h in ambiguous_sites],
        "ambiguous_above": ambiguous_above,
        "ambiguous_below": ambiguous_below,
    }
    return lines, ok, findings


def _tree_has_any_finding(tree):
    """Usado pela calibracao E pelos controles de fixture do
    --selftest: devolve o conjunto de linhas de achado (familia A OU
    familia B - direta OU HERDADA por propagacao transitiva -
    desprotegida, sem olhar excecao nenhuma - testa a REGUA, nunca o
    arquivo de excecoes) num unico arquivo pequeno. Vazio == absolvido.
    A metade herdada (tree["inherited"]) e a mesma logica que
    run_gate() usa para os achados reais (B4/B5 da familia B so
    aparecem por essa via) - uma versao anterior deste controle so
    olhava tree["allocs_B"] (achado DIRETO) e deixava bad_transitive.
    cpp passar batido, exatamente a classe de bug que este portao
    existe para pegar."""
    lines = set()
    for h in tree["hits"]:
        if h["family"] in ("A", "A?"):
            lines.add(h["line"])
        if h["family"] == "C" and h["func_noexcept"] and not h["protected"]:
            lines.add(h["line"])
    for f in tree["funcs"]:
        if not f["noexcept"]:
            continue
        if f["name"] in tree["allocs_B"]:
            for site in tree["allocs_B"][f["name"]]:
                lines.add(int(site.split(":")[1]))
        if f["name"] in tree["inherited"]:
            lines.add(f["line"])
    return lines


# ============================================================
# MODO REAL
# ============================================================

def real_main(args):
    parser = argparse.ArgumentParser(prog=SCRIPT_NAME, add_help=False)
    parser.add_argument("root")
    parser.add_argument("--json", default=None)
    parsed = parser.parse_args(args)

    root = Path(parsed.root)
    exceptions_path = root / "tests" / "noexcept_alloc_exceptions.txt"
    baseline_path = root / "tests" / "noexcept_alloc_family_a_baseline.txt"
    err_copy_baseline_path = root / "tests" / "noexcept_alloc_err_copy_baseline.txt"
    err_hpp_path = root / "include" / "glintfx" / "core" / "err.hpp"
    todo_path = root / "TODO.md"
    calibration_dir = Path(__file__).resolve().parent / FIXTURES_DIR_NAME

    try:
        exceptions_text = exceptions_path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"nao consegui ler {exceptions_path}: {exc}")
    try:
        baseline_text = baseline_path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"nao consegui ler {baseline_path}: {exc}")
    try:
        err_copy_baseline_text = err_copy_baseline_path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"nao consegui ler {err_copy_baseline_path}: {exc}")
    todo_text = None
    if todo_path.exists():
        todo_text = todo_path.read_text(encoding="utf-8", errors="replace")

    # MEDIDO, nunca assumido (GODS_LAWS.md GL-40/L-43): a familia C so'
    # deixa de acusar quando o construtor de copia REAL de `gltfx_err`
    # (include/glintfx/core/err.hpp) de fato carrega `noexcept` na
    # assinatura. Se a declaracao mudou de forma a ponto do parser nao
    # a reconhecer mais (None), a varredura esta quebrada - recusar,
    # nunca presumir noexcept nem presumir throwing no lugar do numero
    # que faltou.
    try:
        err_hpp_text = err_hpp_path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"nao consegui ler {err_hpp_path}: {exc}")
    err_copy_is_noexcept = parse_err_copy_ctor_noexcept(err_hpp_text)
    if err_copy_is_noexcept is None:
        fail(
            f"nao encontrei a declaracao do construtor de copia de gltfx_err em "
            f"{err_hpp_path} na forma esperada ('gltfx_err(const gltfx_err &...)') - "
            "a varredura da familia C esta quebrada, nunca presumida noexcept nem "
            "throwing no lugar do numero que faltou (GODS_LAWS.md GL-40)"
        )

    # enforce_err_copy_universe_floor=True: SO' aqui, no scan REAL do
    # projeto, "179 sitios ::err(" e' uma expectativa que faz sentido
    # (GODS_LAWS.md GL-40 - ver o comentario ao lado do uso da flag em
    # run_gate() para o porque de --selftest nao ligar isto).
    lines, ok, findings = run_gate(
        root, exceptions_text, baseline_text, todo_text, calibration_dir,
        err_copy_baseline_text=err_copy_baseline_text,
        enforce_err_copy_universe_floor=True,
        err_copy_is_noexcept=err_copy_is_noexcept,
        ambiguous_substr_declared=FAMILY_B_AMBIGUOUS_SUBSTR_DECLARED,
    )
    for line in lines:
        print(f"{SCRIPT_NAME}: {line}" if not line.startswith(" ") else line)

    if parsed.json is not None:
        Path(parsed.json).write_text(json.dumps(findings, indent=1, ensure_ascii=False, default=list))

    if not ok:
        sys.exit(1)


# ============================================================
# --selftest
# ============================================================

def _fixture_path(name):
    return Path(__file__).resolve().parent / FIXTURES_DIR_NAME / name


DIRTY_FIXTURES = [
    "bad_push_back.cpp",
    "bad_string_from_view.cpp",
    "bad_transitive.cpp",
    "bad_new_array.cpp",
    "bad_duplicate_site_merges.cpp",
    "calib_dirty_complex_match.cpp",
    "bad_err_copy_chain.cpp",
    "bad_err_copy_accessor.cpp",
    "bad_std_vector_reserve.cpp",
    "bad_reserve_mixed_receiver_types.cpp",
    "bad_project_reserve_not_noexcept.cpp",
    "bad_reserve_auto_homonym.cpp",
    "bad_reserve_overload_not_noexcept.cpp",
    "bad_scoped_member_reserve_vector.cpp",
    "bad_scoped_member_reserve_not_noexcept.cpp",
]
CLEAN_FIXTURES = [
    "good_fixed_buffer.cpp",
    "good_try_catch.cpp",
    "good_not_noexcept.cpp",
    "good_nothrow_new.cpp",
    "good_string_view_substr.cpp",
    "calib_clean_complex_match.cpp",
    "good_err_copy_prvalue.cpp",
    "good_err_copy_moved.cpp",
    "good_err_copy_in_try.cpp",
    "good_project_reserve_noexcept.cpp",
    "good_scoped_member_reserve.cpp",
]


def selftest_dirty_fixtures_are_accused():
    ok = True
    for name in DIRTY_FIXTURES:
        path = _fixture_path(name)
        if not path.exists():
            print(f"selftest: fixture suja ausente: {path}", file=sys.stderr)
            ok = False
            continue
        text = path.read_text(encoding="utf-8")
        tree = analyze_tree([(name, text)])
        found = _tree_has_any_finding(tree)
        if not found:
            print(f"selftest: fixture suja NAO acusada: {name}", file=sys.stderr)
            ok = False
        else:
            print(f"selftest: {name} acusada (linha(s) {sorted(found)}) - ok")
    return ok


def selftest_clean_fixtures_are_absolved():
    ok = True
    for name in CLEAN_FIXTURES:
        path = _fixture_path(name)
        if not path.exists():
            print(f"selftest: fixture limpa ausente: {path}", file=sys.stderr)
            ok = False
            continue
        text = path.read_text(encoding="utf-8")
        tree = analyze_tree([(name, text)])
        found = _tree_has_any_finding(tree)
        if found:
            print(f"selftest: fixture limpa ACUSADA por engano: {name} (linha(s) {sorted(found)})", file=sys.stderr)
            ok = False
        else:
            print(f"selftest: {name} absolvida - ok")
    return ok


def selftest_empty_scan_reproves():
    def empty_enumerate(_root):
        return []

    def fake_read(_path):
        return ""

    lines, ok, _ = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=empty_enumerate, read_fn=fake_read,
    )
    if ok:
        print("selftest: DEGRAU-1 FALHOU (varredura vazia deveria reprovar)", file=sys.stderr)
        return False
    if not any("arquivos_encontrados=0" in ln for ln in lines):
        print(f"selftest: DEGRAU-1 FALHOU (nao imprimiu arquivos_encontrados=0): {lines}", file=sys.stderr)
        return False
    print("selftest: DEGRAU-1 OK (arquivos_encontrados=0 reprova)")
    return True


def selftest_batch_loss_reproves():
    files = {"a.cpp": "void f() noexcept {}\n"}

    def enumerate_two(_root):
        return ["a.cpp", "b.cpp"]

    def read_only_a(path):
        name = Path(path).name
        if name not in files:
            raise OSError("arquivo nao encontrado (simulado)")
        return files[name]

    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_two, read_fn=read_only_a,
    )
    _ = lines, ok  # inspecionados via findings["reasons"] abaixo
    reasons = findings["reasons"]
    if not any("pulado" in r for r in reasons):
        print(f"selftest: LOTE-PARCIAL FALHOU (nao registrou o arquivo pulado): {reasons}", file=sys.stderr)
        return False
    print("selftest: LOTE-PARCIAL OK (arquivo que falha a leitura e registrado, nunca some em silencio)")
    return True


def _symlink_or_skip(target, link, is_dir):
    """GATE-SYMLINK-ENUMERATION: create link -> target with a relative target
    resolved from the link's own directory (native separators), and with
    target_is_directory for a directory target (on Windows the flag decides
    the kind of link). Returns False when the platform refuses symlinks
    (no privilege): the control is then declared as skipped, never silent."""
    assert os.path.exists(target), "alvo do vinculo nao existe: %s" % target
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print("selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: %s)" % exc)
        return False
    return True


def selftest_symlink_dir_control():
    """GATE-SYMLINK-ENUMERATION (slice 3): a tracked symlink to a directory
    under src/ is not a file. Before the fix, the read opened the directory
    (IsADirectoryError) and the gate reproved the whole repo with 'arquivo
    pulado'. It must now be skipped, declared with a count, and no 'pulado'
    finding may appear."""
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "src" / "app").mkdir(parents=True)
        (root / "include").mkdir()
        (root / "src" / "app" / "real.cpp").write_text("void f() noexcept {}\n", encoding="utf-8")
        if not _symlink_or_skip(str(root / "include"), str(root / "src" / "app" / "linkdir.cpp"), True):
            return None

        def enumerate_with_link(_root):
            return ["src/app/linkdir.cpp", "src/app/real.cpp"]

        lines, _ok, findings = run_gate(
            root, "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
            None, _fixture_path("."), enumerate_fn=enumerate_with_link,
        )
    reasons = findings["reasons"]
    if any("pulado" in r for r in reasons):
        print(f"selftest: SYMLINK-DIR-NOEXCEPT FALHOU (vinculo para diretorio foi lido como arquivo e pulado): {reasons}", file=sys.stderr)
        return False
    if not any("1 vinculo(s) simbolico(s)" in ln for ln in lines):
        print(f"selftest: SYMLINK-DIR-NOEXCEPT FALHOU (vinculo fora da varredura nao foi declarado com contagem): {lines}", file=sys.stderr)
        return False
    print("selftest: SYMLINK-DIR-NOEXCEPT OK (vinculo para diretorio em src/ e pulado e declarado, nunca lido como arquivo)")
    return True


def selftest_symlink_file_control():
    """GATE-SYMLINK-ENUMERATION (refinement): a tracked symlink to a FILE is
    still a file. It is read through the link, as on origin/main, so a real
    noexcept-that-allocates in the target must still be accused under the
    link's own path (familia B). Dropping every link made it green."""
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "src").mkdir()
        (root / "tests").mkdir()
        (root / "tests" / "probe_target.cpp").write_text(
            "void f() noexcept { std::vector<int> v; v.push_back(1); }\n", encoding="utf-8")
        if not _symlink_or_skip(str(root / "tests" / "probe_target.cpp"), str(root / "src" / "probe.cpp"), False):
            return None

        def enumerate_link(_root):
            return ["src/probe.cpp"]

        lines, _ok, findings = run_gate(
            root, "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
            None, _fixture_path("."), enumerate_fn=enumerate_link,
        )
    reasons = findings["reasons"]
    if any("vinculo(s) simbolico(s)" in ln for ln in lines):
        print(f"selftest: SYMLINK-ARQUIVO-NOEXCEPT FALHOU (vinculo para arquivo foi tratado como fora da varredura): {lines}", file=sys.stderr)
        return False
    if not any("familia B" in r and "src/probe.cpp" in r for r in reasons):
        print(f"selftest: SYMLINK-ARQUIVO-NOEXCEPT FALHOU (noexcept que aloca no alvo do vinculo para arquivo nao foi pego): {reasons}", file=sys.stderr)
        return False
    print("selftest: SYMLINK-ARQUIVO-NOEXCEPT OK (vinculo para arquivo e lido pelo caminho do vinculo; alocacao no alvo e pega)")
    return True


def selftest_calibration_wired_into_real_gate():
    """Prova que run_gate() de fato roda a calibracao (nao so os
    testes dedicados acima, que chamam analyze_tree() direto) - contra
    um repo VAZIO (zero arquivo em src/include), a calibracao ainda
    roda e ainda precisa passar."""
    def empty_enumerate(_root):
        return []

    lines, _ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=empty_enumerate,
    )
    if not findings["calib_ok"]:
        print(f"selftest: CALIBRACAO-LIGADA FALHOU (calibracao nao passou mesmo em repo vazio): {lines}", file=sys.stderr)
        return False
    if not any("calibracao: fixture_suja=ACUSADA" in ln for ln in lines):
        print(f"selftest: CALIBRACAO-LIGADA FALHOU (linha de calibracao ausente do relatorio): {lines}", file=sys.stderr)
        return False
    print("selftest: CALIBRACAO-LIGADA OK (roda em toda execucao, inclusive repo vazio)")
    return True


def selftest_family_a_ratchet_new_site_reproves():
    files = {"src/probe.cpp": "std::vector<int> f() noexcept { std::vector<int> v; return v; }\n"}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(_path):
        return files["src/probe.cpp"]

    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n",
        "# nenhum sitio na linha de base\n",  # baseline vazia - o sitio acima e sempre "novo"
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    if ok:
        print("selftest: CATRACA-A-NOVO FALHOU (sitio de familia A fora da baseline deveria reprovar)", file=sys.stderr)
        return False
    if not findings["familia_A_novos"]:
        print(f"selftest: CATRACA-A-NOVO FALHOU (nao listou sitio novo): {lines}", file=sys.stderr)
        return False
    print(f"selftest: CATRACA-A-NOVO OK (sitio fora da baseline reprova): {findings['familia_A_novos']}")
    return True


def selftest_family_a_ratchet_orphan_reproves():
    files = {"src/probe.cpp": "void f() noexcept {}\n"}  # nenhum sitio real

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(path):
        return files["src/probe.cpp"]

    baseline = "src/probe.cpp|f|vector:default-decl\n"  # linha que nao existe mais na fonte
    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", baseline,
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    if ok:
        print("selftest: CATRACA-A-ORFAO FALHOU (linha da baseline sem sitio deveria reprovar)", file=sys.stderr)
        return False
    if not findings["familia_A_orfaos"]:
        print(f"selftest: CATRACA-A-ORFAO FALHOU (nao listou orfao): {lines}", file=sys.stderr)
        return False
    print(f"selftest: CATRACA-A-ORFAO OK (sitio que sumiu da fonte reprova): {findings['familia_A_orfaos']}")
    return True


def selftest_family_a_ratchet_matching_baseline_passes():
    files = {"src/probe.cpp": "void f() noexcept { std::vector<int> v; (void)v; }\n"}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(path):
        return files["src/probe.cpp"]

    baseline = "src/probe.cpp|f|vector:default-decl\n"
    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", baseline,
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    if not ok:
        print(f"selftest: CATRACA-A-ESTAVEL FALHOU (sitio que bate com a baseline nao deveria reprovar): {lines}", file=sys.stderr)
        return False
    print("selftest: CATRACA-A-ESTAVEL OK (sitio igual a baseline nao reprova)")
    return True


def selftest_family_b_exception_accepted():
    files = {"src/probe.cpp": "void f() noexcept { std::vector<int> v; v.push_back(1); }\n"}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(path):
        return files["src/probe.cpp"]

    exceptions = "src/probe.cpp|f|FALSO-POSITIVO-DA-REGUA|explicacao qualquer|SEM-PENDENCIA\n"
    lines, ok, findings = run_gate(
        Path("/nonexistent"), exceptions, "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    b_reproved = any("familia B" in r for r in findings["reasons"])
    if b_reproved:
        print(f"selftest: EXCECAO-B-ACEITA FALHOU (achado coberto por excecao valida reprovou): {lines}", file=sys.stderr)
        return False
    print("selftest: EXCECAO-B-ACEITA OK (excecao com 5 campos validos absolve o achado)")
    return True


def selftest_family_b_exception_with_concluded_item_reproves():
    files = {"src/probe.cpp": "void f() noexcept { std::vector<int> v; v.push_back(1); }\n"}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(path):
        return files["src/probe.cpp"]

    exceptions = "src/probe.cpp|f|FALSO-POSITIVO-DA-REGUA|razao|ITEM-CONCLUIDO\n"
    todo_text = (
        "| WSJF | ID | Onda | Grupo | Descricao | Prioridade | Pre-requisito | Dificuldade | Status | Estado |\n"
        "|---|---|---|---|---|---|---|---|---|---|\n"
        "| 1.0 | ITEM-CONCLUIDO | W1 | X | y | Alta | - | Media | ✅ Concluído | - |\n"
    )
    lines, ok, findings = run_gate(
        Path("/nonexistent"), exceptions, "# nenhum sitio na linha de base\n",
        todo_text, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    if ok:
        print("selftest: EXCECAO-B-ITEM-MORTO FALHOU (item concluido deveria reprovar - regra de morte)", file=sys.stderr)
        return False
    print("selftest: EXCECAO-B-ITEM-MORTO OK (excecao cujo item ja fechou reprova)")
    return True


def selftest_family_b_duplicate_site_merges_into_one_line():
    """Prova o conserto F6 (achado do time-lead, 18/09/2026): um sitio
    (arquivo, linha, nome) que find_functions() acerta encontrar DUAS
    vezes - aqui, por um `struct` de namespace logo apos a funcao
    noexcept, a mesma forma que expos o defeito real em
    src/gfss/selector_parse.cpp - produz UMA SO linha de achado, com os
    DOIS caminhos de heranca (via helper_a/via helper_b) FUNDIDOS no
    mesmo "herdado", nunca duas linhas identicas e nunca um caminho
    descartado."""
    path = _fixture_path("bad_duplicate_site_merges.cpp")
    if not path.exists():
        print(f"selftest: fixture de fusao ausente: {path}", file=sys.stderr)
        return False
    text = path.read_text(encoding="utf-8")

    def enumerate_one(_root):
        return ["probe.cpp"]

    def read_one(_path):
        return text

    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    if ok:
        print("selftest: FUSAO-DE-SITIO FALHOU (fixture suja deveria reprovar)", file=sys.stderr)
        return False
    target_findings = [f for f in findings["b_findings"] if f["func"] == "target"]
    if len(target_findings) != 1:
        print(
            f"selftest: FUSAO-DE-SITIO FALHOU (esperava 1 achado para target(), achou "
            f"{len(target_findings)}): {lines}",
            file=sys.stderr,
        )
        return False
    indirect = set(target_findings[0]["indirect"])
    if indirect != {"via helper_a", "via helper_b"}:
        print(
            f"selftest: FUSAO-DE-SITIO FALHOU (esperava os DOIS caminhos fundidos, achou "
            f"{sorted(indirect)}): {lines}",
            file=sys.stderr,
        )
        return False
    target_reasons = [r for r in findings["reasons"] if "funcao target()" in r]
    if len(target_reasons) != 1:
        print(
            f"selftest: FUSAO-DE-SITIO FALHOU (esperava 1 motivo de reprovacao para target(), "
            f"achou {len(target_reasons)}): {target_reasons}",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: FUSAO-DE-SITIO OK (sitio duplicado vira 1 linha, "
        f"caminhos fundidos: {sorted(indirect)})"
    )
    return True


def selftest_known_gap_optional_vector_assignment_currently_absolved():
    """MARCADOR DE LACUNA, NAO CONTROLE DE ACERTO (GODS_LAWS.md L-43,
    ESCOPO.md Decisao 13; achado do time-lead em 18/09/2026 contra
    src/platform/gl/gl_context_facade.cpp:329, consertado no codigo
    real pelo commit 7a34bb2). Este controle prova que o motor ATUAL
    ainda ABSOLVE uma copia de std::vector por ATRIBUICAO para dentro
    de um std::optional<std::vector<...>> ja existente, dentro de
    funcao noexcept - a MESMA forma que matava o processo do
    consumidor em QUALQUER sistema (familia B, nao familia A: nao
    depende do modo de depuracao da Microsoft). O veredito esperado
    AQUI E ABSOLVIDA - e o proprio ponto do controle, nao um bug dele.

    SE ISTO COMECAR A FALHAR: nao conserte o controle nem a fixture.
    E SINAL DE ACERTO - o motor foi alargado para rastrear atribuicao
    de contentor (fatia futura, fora do escopo desta). Nesse dia, mova
    tests/tools/fixtures/noexcept_alloc/gap_optional_vector_assignment.cpp
    para DIRTY_FIXTURES e apague este controle-marcador (GODS_LAWS.md
    L-67: o que se revoga se apaga, nunca se arquiva)."""
    name = "gap_optional_vector_assignment.cpp"
    path = _fixture_path(name)
    if not path.exists():
        print(f"selftest: fixture de lacuna ausente: {path}", file=sys.stderr)
        return False
    text = path.read_text(encoding="utf-8")
    tree = analyze_tree([(name, text)])
    found = _tree_has_any_finding(tree)
    if found:
        print(
            f"selftest: LACUNA-ATRIBUICAO-OPTIONAL: o motor passou a acusar "
            f"(linha(s) {sorted(found)}) - isto E SINAL DE ACERTO (a lacuna foi "
            "fechada), NAO uma regressao a consertar: mova a fixture para "
            "DIRTY_FIXTURES e apague este controle-marcador",
            file=sys.stderr,
        )
        return False
    print(
        "selftest: LACUNA-ATRIBUICAO-OPTIONAL OK (marcador de lacuna: o motor ATUAL "
        "ainda absolve atribuicao de vector para dentro de optional<vector>, "
        "ESCOPO.md Decisao 13 - gl_context_facade.cpp:329, consertado em 7a34bb2)"
    )
    return True


_ERR_COPY_PROBE_SRC = (
    "struct gltfx_err {};\n"
    "template <typename T> struct gltfx_rslt {\n"
    "    static gltfx_rslt err(gltfx_err e) noexcept { return gltfx_rslt{e}; }\n"
    "    gltfx_err m;\n"
    "};\n"
    "namespace {\n"
    "gltfx_rslt<int> forward(gltfx_rslt<int> src) noexcept {\n"
    "    return gltfx_rslt<int>::err(src.err());\n"
    "}\n"
    "} // namespace\n"
)
_ERR_COPY_PROBE_CALL_LINE = _ERR_COPY_PROBE_SRC.splitlines().index(
    "    return gltfx_rslt<int>::err(src.err());"
) + 1


def selftest_err_copy_ratchet_new_site_reproves():
    """FAMILIA C - mesma prova que CATRACA-A-NOVO ja faz para familia
    A (linha 88 do arquivo `src/probe.cpp` sintetico contem um
    `::err(src.err())` desprotegido, dentro de noexcept - forma
    ACESSOR_err_constref, uma das 129 defeitos reais)."""
    files = {"src/probe.cpp": _ERR_COPY_PROBE_SRC}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(_path):
        return files["src/probe.cpp"]

    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
        err_copy_baseline_text="# nenhum sitio na linha de base\n",
    )
    if ok:
        print("selftest: ERRCOPY-CATRACA-NOVO FALHOU (sitio de familia C fora da base deveria reprovar)", file=sys.stderr)
        return False
    if not findings["err_copy_novos"]:
        print(f"selftest: ERRCOPY-CATRACA-NOVO FALHOU (nao listou sitio novo): {lines}", file=sys.stderr)
        return False
    print(f"selftest: ERRCOPY-CATRACA-NOVO OK (sitio fora da base congelada reprova): {findings['err_copy_novos']}")
    return True


def selftest_err_copy_ratchet_orphan_reproves():
    files = {"src/probe.cpp": "void f() noexcept {}\n"}  # nenhum sitio de familia C

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(_path):
        return files["src/probe.cpp"]

    baseline = "src/probe.cpp|3|copy-accessor\n"  # linha que nao existe mais na fonte
    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
        err_copy_baseline_text=baseline,
    )
    if ok:
        print("selftest: ERRCOPY-CATRACA-ORFAO FALHOU (linha da base sem sitio deveria reprovar)", file=sys.stderr)
        return False
    if not findings["err_copy_orfaos"]:
        print(f"selftest: ERRCOPY-CATRACA-ORFAO FALHOU (nao listou orfao): {lines}", file=sys.stderr)
        return False
    print(f"selftest: ERRCOPY-CATRACA-ORFAO OK (sitio que sumiu da fonte reprova): {findings['err_copy_orfaos']}")
    return True


def selftest_err_copy_ratchet_matching_baseline_passes():
    files = {"src/probe.cpp": _ERR_COPY_PROBE_SRC}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(_path):
        return files["src/probe.cpp"]

    baseline = f"src/probe.cpp|{_ERR_COPY_PROBE_CALL_LINE}|copy-accessor\n"
    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
        err_copy_baseline_text=baseline,
    )
    if not ok:
        print(
            f"selftest: ERRCOPY-CATRACA-ESTAVEL FALHOU (sitio identico a base congelada nao "
            f"deveria reprovar): {lines}",
            file=sys.stderr,
        )
        return False
    print("selftest: ERRCOPY-CATRACA-ESTAVEL OK (sitio igual a base congelada nao reprova)")
    return True


def selftest_err_copy_universe_floor_reproves_when_enabled():
    """PISO opt-in (GODS_LAWS.md GL-40): com `enforce_err_copy_
    universe_floor=True` (o que real_main() liga), uma arvore sem
    NENHUM `::err(` reprova - "analisados=0 e' varredura quebrada"."""
    files = {"src/probe.cpp": "void f() noexcept {}\n"}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(_path):
        return files["src/probe.cpp"]

    lines, ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
        err_copy_baseline_text="# nenhum sitio na linha de base\n",
        enforce_err_copy_universe_floor=True,
    )
    if ok:
        print(
            "selftest: ERRCOPY-PISO-LIGADO FALHOU (universo zero com o piso ligado deveria reprovar)",
            file=sys.stderr,
        )
        return False
    if not any("copia_de_err_sitios_analisados=0" in r for r in findings["reasons"]):
        print(f"selftest: ERRCOPY-PISO-LIGADO FALHOU (nao imprimiu o motivo do piso): {lines}", file=sys.stderr)
        return False
    print("selftest: ERRCOPY-PISO-LIGADO OK (universo zero reprova quando o piso esta ligado)")
    return True


def selftest_err_copy_universe_floor_off_by_default():
    """O outro sentido do piso: DESLIGADO (o default de todo chamador
    que nao e' real_main() - inclusive os demais controles deste
    --selftest, cujas fixtures nunca contem '::err('), universo zero
    NAO reprova."""
    files = {"src/probe.cpp": "void f() noexcept {}\n"}

    def enumerate_one(_root):
        return ["src/probe.cpp"]

    def read_one(_path):
        return files["src/probe.cpp"]

    lines, ok, _findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=enumerate_one, read_fn=read_one,
    )
    if not ok:
        print(f"selftest: ERRCOPY-PISO-DESLIGADO FALHOU (deveria passar com o piso desligado): {lines}", file=sys.stderr)
        return False
    print("selftest: ERRCOPY-PISO-DESLIGADO OK (universo zero nao reprova quando o piso esta desligado, o default)")
    return True


def selftest_err_copy_ctor_noexcept_parser():
    """Calibra parse_err_copy_ctor_noexcept() NOS DOIS SENTIDOS contra
    formas sinteticas da declaracao do construtor de copia - nunca
    contra o err.hpp real (que so' tem UM estado de cada vez, entao
    nunca prova os dois sentidos sozinho). Tambem prova que o
    construtor-de-codigo, o construtor-de-movimento e o operator= de
    copia (todos vizinhos, na forma real do header) nao confundem a
    busca em nenhum dos dois sentidos, e que uma declaracao ausente
    devolve None (nunca um bool inventado)."""
    sem_noexcept = (
        "class gltfx_err {\n"
        "public:\n"
        "    explicit gltfx_err(gltfx_err_code code) noexcept;\n"
        "    gltfx_err(const gltfx_err &other);\n"
        "    gltfx_err(gltfx_err &&other) noexcept;\n"
        "    gltfx_err &operator=(const gltfx_err &other) noexcept;\n"
        "};\n"
    )
    com_noexcept = (
        "class gltfx_err {\n"
        "public:\n"
        "    explicit gltfx_err(gltfx_err_code code) noexcept;\n"
        "    GLINTFX_API gltfx_err(const gltfx_err &other) noexcept;\n"
        "    gltfx_err(gltfx_err &&other) noexcept;\n"
        "    gltfx_err &operator=(const gltfx_err &other) noexcept;\n"
        "};\n"
    )
    sem_ausente = "class gltfx_err {\npublic:\n    int m_code;\n};\n"
    r_sem = parse_err_copy_ctor_noexcept(sem_noexcept)
    r_com = parse_err_copy_ctor_noexcept(com_noexcept)
    r_ausente = parse_err_copy_ctor_noexcept(sem_ausente)
    if r_sem is not False:
        print(f"selftest: ERRCOPY-PARSER-HEADER FALHOU (forma sem noexcept devolveu {r_sem!r}, esperava False)", file=sys.stderr)
        return False
    if r_com is not True:
        print(f"selftest: ERRCOPY-PARSER-HEADER FALHOU (forma com noexcept devolveu {r_com!r}, esperava True)", file=sys.stderr)
        return False
    if r_ausente is not None:
        print(f"selftest: ERRCOPY-PARSER-HEADER FALHOU (declaracao ausente devolveu {r_ausente!r}, esperava None)", file=sys.stderr)
        return False
    print("selftest: ERRCOPY-PARSER-HEADER OK (sem-noexcept=False, com-noexcept=True, ausente=None)")
    return True


def selftest_err_copy_type_flag_flips_verdict():
    """Prova o mecanismo INTEIRO (nao so' o parser de header isolado):
    as MESMAS duas fixtures do DEGRAU 4b (bad_err_copy_accessor.cpp
    desprotegida, good_err_copy_in_try.cpp protegida) mudam de
    veredito quando err_copy_is_noexcept muda, sem mudar UMA LINHA de
    C++. Com False (o default, 'o tipo ainda lanca'): a desprotegida
    ACUSA. Com True (o estado real pos-ERR-COPY-FIX): a MESMA
    desprotegida ABSOLVE - a copia deixou de alocar, entao
    'desprotegida' deixou de ser perigosa. Isto e' a prova, dentro do
    proprio motor, de que restaurar o `noexcept` faz o achado voltar -
    a mutacao real (fora da arvore, GODS_LAWS.md L-27) confirma o
    mesmo efeito contra os 179 sitios reais, nao so' contra 1 fixture."""
    dirty_text = _fixture_path("bad_err_copy_accessor.cpp").read_text(encoding="utf-8")
    clean_text = _fixture_path("good_err_copy_in_try.cpp").read_text(encoding="utf-8")

    tree_throws = analyze_tree([("bad_err_copy_accessor.cpp", dirty_text)], err_copy_is_noexcept=False)
    tree_noexcept = analyze_tree([("bad_err_copy_accessor.cpp", dirty_text)], err_copy_is_noexcept=True)
    accused_when_throws = _tree_has_any_finding(tree_throws)
    accused_when_noexcept = _tree_has_any_finding(tree_noexcept)
    if not accused_when_throws:
        print("selftest: ERRCOPY-FLAG-FLIP FALHOU (com err_copy_is_noexcept=False deveria acusar)", file=sys.stderr)
        return False
    if accused_when_noexcept:
        print(
            f"selftest: ERRCOPY-FLAG-FLIP FALHOU (com err_copy_is_noexcept=True ainda acusou: "
            f"{accused_when_noexcept})", file=sys.stderr,
        )
        return False

    clean_throws = _tree_has_any_finding(analyze_tree([("good_err_copy_in_try.cpp", clean_text)], err_copy_is_noexcept=False))
    clean_noexcept = _tree_has_any_finding(analyze_tree([("good_err_copy_in_try.cpp", clean_text)], err_copy_is_noexcept=True))
    if clean_throws or clean_noexcept:
        print(
            f"selftest: ERRCOPY-FLAG-FLIP FALHOU (fixture protegida deveria absolver nos dois "
            f"sentidos: throws={clean_throws}, noexcept={clean_noexcept})", file=sys.stderr,
        )
        return False
    print(
        f"selftest: ERRCOPY-FLAG-FLIP OK (mesma fixture desprotegida: "
        f"acusada={sorted(accused_when_throws)} quando throws, absolvida quando noexcept)"
    )
    return True


def selftest_err_copy_type_calibration_wired_into_real_gate():
    """Espelho de selftest_calibration_wired_into_real_gate(), agora
    para o DEGRAU 4c: contra um repo VAZIO, a calibracao dos dois
    sentidos ainda roda e ainda precisa passar - nao e' so' um teste
    dedicado chamando analyze_tree() direto."""
    def empty_enumerate(_root):
        return []

    lines, _ok, findings = run_gate(
        Path("/nonexistent"), "# nenhuma excecao\n", "# nenhum sitio na linha de base\n",
        None, _fixture_path("."), enumerate_fn=empty_enumerate,
    )
    if not findings["err_copy_type_calib_ok"]:
        print(
            f"selftest: ERRCOPY-CALIBRACAO-TIPO-LIGADA FALHOU (calibracao nao passou mesmo em "
            f"repo vazio): {lines}", file=sys.stderr,
        )
        return False
    if not any("AS DUAS fixtures absolvidas" in ln for ln in lines):
        print(
            f"selftest: ERRCOPY-CALIBRACAO-TIPO-LIGADA FALHOU (linha de calibracao ausente do "
            f"relatorio): {lines}", file=sys.stderr,
        )
        return False
    print("selftest: ERRCOPY-CALIBRACAO-TIPO-LIGADA OK (roda em toda execucao, inclusive repo vazio)")
    return True


_TAIL_SUBSTR_PROBE_SRC = (
    "std::size_t tail_size(const std::string &text) noexcept { return text.substr(1).size(); }\n"
)


def selftest_substr_on_std_string_in_noexcept_reproves():
    """Controle em memoria do ramo B do substr sobre std::string
    (NOEXCEPT-SUBSTR-B-SEM-CONTROLE). Antes dele, nenhuma fixtura usava
    substr sobre std::string: o mutante que troca a familia "B" por "-"
    no ramo de substr de analyze_tree() passava nos controles de
    fixtura, suja e limpa, sem que nenhum deles reprovasse. Aqui o
    achado e' exigido: substr de std::string dentro de noexcept deve
    acusar."""
    tree = analyze_tree([("probe.cpp", _TAIL_SUBSTR_PROBE_SRC)])
    found = _tree_has_any_finding(tree)
    if not found:
        print(
            "selftest: SUBSTR-STRING-NOEXCEPT FALHOU (substr sobre std::string dentro de "
            "noexcept deveria acusar, e nao acusou)",
            file=sys.stderr,
        )
        return False
    print(f"selftest: SUBSTR-STRING-NOEXCEPT OK (substr sobre std::string em noexcept acusado, linha(s) {sorted(found)})")
    return True


# The name `amb` is declared both as std::string_view AND as std::string: the substr stays B-ambiguo.
_AMBIGUOUS_SUBSTR_DECLS = (
    "void take_view(std::string_view amb) noexcept;\n"
    "void take_owned(std::string amb);\n"
)
_AMBIGUOUS_SUBSTR_ONE = "bool head_is_a(std::string_view amb) noexcept { return amb.substr(0, 1).size() == 1; }\n"
_AMBIGUOUS_SUBSTR_TWO = (
    "bool head_is_a(std::string_view amb) noexcept {\n"
    "    return amb.substr(0, 1).size() == 1 && amb.substr(1).size() > 0;\n"
    "}\n"
)
# The empty noexcept function next to it exists only so the funcoes_noexcept=0 floor does not fail for another reason.
_AMBIGUOUS_SUBSTR_NOT_NOEXCEPT = (
    "bool head_is_a(std::string_view amb) { return amb.substr(0, 1).size() == 1; }\n"
    "int nothing_here() noexcept { return 0; }\n"
)
_AMBIGUOUS_KEY = ("src/probe.cpp", "head_is_a", "amb")
_OTHER_KEY = ("src/probe.cpp", "other_function", "amb")
# Same ambiguous name, but the substr sits inside an effective try: it must NOT be counted.
_AMBIGUOUS_SUBSTR_PROTECTED = (
    "bool head_is_a(std::string_view amb) noexcept {\n"
    "    try { return amb.substr(0, 1).size() == 1; } catch (...) { return false; }\n"
    "}\n"
)
# Same ambiguous name at namespace scope, outside any function: it must NOT be counted.
_AMBIGUOUS_SUBSTR_OUTSIDE_FUNCTION = (
    "static const auto head_outside = amb.substr(0, 1);\n"
    "int nothing_here() noexcept { return 0; }\n"  # keeps the noexcept-function floor from failing for another reason
)


def selftest_ambiguous_substr_declared_and_counted():
    """Wrapper: an exception inside the control is reported as a named failure, never a bare traceback."""
    try:
        return _ambiguous_substr_control_body()
    except Exception as exc:
        print(f"selftest: SUBSTR-AMBIGUO-DECLARADO FALHOU (exceção {type(exc).__name__}: {exc})", file=sys.stderr)
        return False


def _ambiguous_substr_control_body():
    """Control for NOEXCEPT-AMBIGUO-DECLARADO, in memory, through the whole run_gate(). Eight cases:
    with no declaration, one ambiguous case fails; declared 1, the same case passes and shows up
    counted and listed in the report; declared 2 with 1 seen fails (a stale table gives no slack);
    two substr calls in the same function with 1 declared fail (counted per key, never as a set);
    two keys with the same total but one going up and the other going down fail (per key, never total);
    outside noexcept the case is not counted; inside an effective try the case is not counted;
    outside any function the case is not counted."""
    def gate(body, declared):
        src = _AMBIGUOUS_SUBSTR_DECLS + body
        return run_gate(
            Path("/nonexistent"), "# nenhuma exceção\n", "# nenhum sítio na linha de base\n", None,
            _fixture_path("."), enumerate_fn=lambda _root: ["src/probe.cpp"], read_fn=lambda _path: src,
            ambiguous_substr_declared=declared,
        )

    problems = []
    lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_ONE, ())
    if ok or not findings["ambiguous_above"]:
        problems.append(f"sem declaração: esperava REPROVADO com caso acima do declarado, ok={ok}")
    if not any("caso novo" in reason for reason in findings["reasons"]):
        problems.append("sem declaração: o motivo não diz 'caso novo' (o líder decide)")
    lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_ONE, ((_AMBIGUOUS_KEY, 1),))
    if not ok:
        problems.append(f"declarado 1, visto 1: esperava APROVADO, motivos={findings['reasons']}")
    if not any("familia_B_ambiguos_substr=1 " in ln for ln in lines):
        problems.append("declarado 1, visto 1: a contagem não apareceu no relatório")
    if not any("ambíguo: src/probe.cpp:3 head_is_a()" in ln for ln in lines):
        problems.append("declarado 1, visto 1: o caso não foi listado no relatório")
    _lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_ONE, ((_AMBIGUOUS_KEY, 2),))
    if ok or not findings["ambiguous_below"]:
        problems.append(f"declarado 2, visto 1: esperava REPROVADO com caso abaixo do declarado, ok={ok}")
    if not any("familia_B_ambiguos_declarados=2  familia_B_ambiguos_acima=0  familia_B_ambiguos_abaixo=1" in ln
               for ln in _lines):
        problems.append("declarado 2, visto 1: o resumo não imprimiu declarados=2, acima=0 e abaixo=1 nessa ordem")
    _lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_TWO, ((_AMBIGUOUS_KEY, 1),))
    if ok or not findings["ambiguous_above"]:
        problems.append(f"dois substr na mesma função, declarado 1: esperava REPROVADO, ok={ok}")
    # Two keys, same total (2 seen, 2 declared), one above and one below: per-key compare must fail.
    _lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_TWO, ((_AMBIGUOUS_KEY, 1), (_OTHER_KEY, 1)))
    if ok or findings["ambiguous_above"] != [(_AMBIGUOUS_KEY, 2, 1)] or findings["ambiguous_below"] != [(_OTHER_KEY, 0, 1)]:
        problems.append(f"sobe E desce por chave: esperava REPROVADO com A acima (2 de 1) e B abaixo (0 de 1), "
                        f"ok={ok}, acima={findings['ambiguous_above']}, abaixo={findings['ambiguous_below']}")
    _lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_NOT_NOEXCEPT, ())
    if not ok or findings["ambiguous_sites"]:
        problems.append(f"fora de noexcept: esperava APROVADO sem caso contado, casos={findings['ambiguous_sites']}")
    _lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_PROTECTED, ())
    if not ok or findings["ambiguous_sites"]:
        problems.append(f"dentro de try eficaz: esperava APROVADO sem caso contado, casos={findings['ambiguous_sites']}")
    _lines, ok, findings = gate(_AMBIGUOUS_SUBSTR_OUTSIDE_FUNCTION, ())
    if not ok or findings["ambiguous_sites"]:
        problems.append(f"fora de função: esperava APROVADO sem caso contado, casos={findings['ambiguous_sites']}")
    if problems:
        for problem in problems:
            print(f"selftest: SUBSTR-AMBIGUO-DECLARADO FALHOU ({problem})", file=sys.stderr)
        return False
    print("selftest: SUBSTR-AMBIGUO-DECLARADO OK (caso novo reprova, declarado aprova e aparece contado, "
          "tabela acima do visto reprova, conta por chave, sobe E desce por chave reprova, "
          "fora de noexcept, dentro de try eficaz e fora de função não contam)")
    return True


def selftest_main():
    controls = [
        selftest_dirty_fixtures_are_accused(),
        selftest_clean_fixtures_are_absolved(),
        selftest_empty_scan_reproves(),
        selftest_batch_loss_reproves(),
        selftest_symlink_dir_control(),
        selftest_symlink_file_control(),
        selftest_calibration_wired_into_real_gate(),
        selftest_family_a_ratchet_new_site_reproves(),
        selftest_family_a_ratchet_orphan_reproves(),
        selftest_family_a_ratchet_matching_baseline_passes(),
        selftest_family_b_exception_accepted(),
        selftest_family_b_exception_with_concluded_item_reproves(),
        selftest_family_b_duplicate_site_merges_into_one_line(),
        selftest_known_gap_optional_vector_assignment_currently_absolved(),
        selftest_err_copy_ratchet_new_site_reproves(),
        selftest_err_copy_ratchet_orphan_reproves(),
        selftest_err_copy_ratchet_matching_baseline_passes(),
        selftest_err_copy_universe_floor_reproves_when_enabled(),
        selftest_err_copy_universe_floor_off_by_default(),
        selftest_err_copy_ctor_noexcept_parser(),
        selftest_err_copy_type_flag_flips_verdict(),
        selftest_err_copy_type_calibration_wired_into_real_gate(),
        selftest_substr_on_std_string_in_noexcept_reproves(),
        selftest_ambiguous_substr_declared_and_counted(),
    ]
    # Literal pin: the selftest must run exactly this many controls. A control removed from the list (or
    # added without moving this number) is a named failure, never a silent pass. Limit: it counts; it does not
    # name which control left the list.
    expected_controls = 24
    if len(controls) != expected_controls:
        print(f"{SCRIPT_NAME} --selftest: FALHOU (selftest_main tem {len(controls)} controles na lista, "
              f"esperado {expected_controls}: um controle saiu ou entrou sem atualizar esta contagem)",
              file=sys.stderr)
        sys.exit(1)
    pulados = sum(1 for c in controls if c is None)
    if pulados == 2 and os.name == "posix":
        print(f"{SCRIPT_NAME} --selftest: TODOS os controles de vinculo PULADOS num Linux (reprova)", file=sys.stderr)
        sys.exit(1)
    if not all(c for c in controls if c is not None):
        print(f"{SCRIPT_NAME} --selftest: FALHOU (ver acima)", file=sys.stderr)
        sys.exit(1)
    print(f"{SCRIPT_NAME} --selftest: os {len(controls) - pulados} controles OK, {pulados} vinculo(s) pulado(s) declarado(s)")


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    else:
        real_main(args)


if __name__ == "__main__":
    main()
