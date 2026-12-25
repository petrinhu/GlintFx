#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# check_claim_citations.py - CLAIM-CITATIONS sub-fatia E3 (docs/plano-
# w7c.md sec. 3.E, decisoes D14/D15; docs/plano-w7c-adendo-revalidacao.
# md sec. 3.E). Cabecalhos publicos afirmam comportamento igual entre
# sistemas ou medido, sem citar quem mediu (a mesma doenca de DOCS-
# COUNT-VOCAB, achado do CTO em 06/09/2026: "measured"/"identical"/
# "proved" em prosa, sem apontar para o teste que carrega a medida).
# Este portao varre os COMENTARIOS publicos (include/**/*.hpp) atras
# do vocabulario fechado abaixo e reprova qualquer ocorrencia sem uma
# das tres formas de citacao aceitas.
#
# VOCABULARIO FECHADO (D15):
#   - Igualdade entre sistemas: identical, identically, same on both,
#     same on all, both systems, both platforms, all five, every
#     platform.
#   - Medicao: measured, proved, proven.
#   - FORA, PERDA DECLARADA (D15): "never"/"always" - 378 e 26
#     ocorrencias em include/ na varredura de 06/09/2026 (F15 do
#     plano), quase todas contrato de funcao ("never allocates",
#     "always returns"), nao alegacao de medida especifica; incluir
#     as duas produziria um portao que reprova a propria prosa
#     estrutural deste projeto, nao a doenca que ele existe pra
#     corrigir.
#
# TRES FORMAS DE CITACAO ACEITAS, no MESMO bloco de comentario
# contiguo (GODS_LAWS.md GL-40: enumeradas, fechado):
#   1. Teste citado: uma frase-gatilho ("Proved by:", "proven by",
#      "proved live by" e as outras formas de "proved"/"proven" ate
#      "by", ou "see") SEGUIDA, NA MESMA FRASE, por um nome que EXISTE
#      no inventario fechado (test_name_inventory.py, E1), na forma de
#      identificador (um nome so de minusculas, como "shapes", so conta
#      entre crases) - citation_grammar.has_cited_test_reference(), cujo
#      cabecalho tem as tres regras e os vermelhos delas
#      (CITATION-COMMON-WORD, TODO.md).
#   2. static_assert nomeado: o bloco menciona a palavra "static_
#      assert" E um static_assert(...) REAL aparece nas proximas
#      _STATIC_ASSERT_WINDOW_LINES linhas do MESMO arquivo (a prova
#      compila com o proprio build do consumidor - nao ha "citacao
#      falsa" possivel aqui, um static_assert que nao existe nao
#      compila).
#   3. "by construction": aceita, mas CONTADA A PARTE, impressa como
#      "N alegacao(oes) por construcao, sem teste" (D15) - uma
#      alegacao de que o comportamento e' garantido pela FORMA do
#      codigo (ex.: uma validacao comum antes de qualquer backend ver
#      a requisicao), nunca por medicao em cada sistema.
#
# QUARTA SAIDA, NAO UMA FORMA DE CITACAO: tests/claim_exceptions.txt,
# MESMA forma e MESMA regra de morte de tests/parity_exceptions.txt
# (GODS_LAWS.md L-17 - "arquivo | trecho-ancora | item", item tem que
# existir em TODO.md e NAO estar concluido; entrada morre e reprova
# quando o item fecha).
#
# GODS_LAWS.md GL-40 (piso de varredura nao-vazia): zero blocos de
# comentario varridos, ou zero arquivo .hpp varrido, reprova - sinal
# de leitor quebrado, nunca "nenhum cabecalho existe".
#
# O QUE ESTE PORTAO NAO VE (GODS_LAWS.md GL-40, declarado tambem no
# relatorio de cada execucao):
#   - Uma citacao escrita fora das formas de frase-gatilho ("Exercised
#     by `x`", "`x` proves this") nao conta, e o fim de frase e' uma
#     regra de texto, nao gramatica - os limites estao declarados no
#     cabecalho de citation_grammar.py.
#   - static_assert cuja mensagem NAO prova de fato a alegacao do
#     comentario (o portao so confere que um static_assert real
#     existe perto, nunca que o PREDICADO dele corresponde ao texto
#     em prosa - isso e' revisao humana, nao mecanizavel aqui).
#   - "by construction" e aceito pela FRASE, nunca verificado - uma
#     alegacao falsa que usa essa frase escapa deste portao (a mesma
#     fronteira que L-36 ja aceita para qualquer prosa nao executavel).
#   - Comentario fora de include/**/*.hpp (src/, tests/, docs/) nunca
#     e varrido - este portao e' sobre a SUPERFICIE PUBLICA, o
#     vocabulario de DOCS-COUNT-VOCAB (numero de contagem, nao o
#     mesmo vocabulario) cobre a prosa versionada em geral.
#
# Usage:
#   check_claim_citations.py --check <repo-root>
#   check_claim_citations.py --selftest

import contextlib
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile

# GATE-ENV-SWEEP, categoria OUTPUT_ENCODING (TODO.md; achado de
# 05/09/2026, GHA run 33986752839, job "Windows - compartilhado";
# tests/tools/check_env_sweep.py's own header comment tem o relato
# completo). A codificacao padrao de stdout/stderr e' um FATO DA
# MAQUINA (UTF-8 no Linux/CI, cp1252 no console Windows) - este modulo
# imprime os emblemas de status de TODO.md (✅/🔍/⏳) em varios pontos
# (real_main(), validate_claim_exceptions(), o --selftest), e o
# console Windows sem esta linha crasha com UnicodeEncodeError no
# primeiro caractere fora de cp1252, a MESMA doenca que ja derrubou
# check_test_parity.py's own validate_exceptions() (o remedio aqui e'
# identico ao de la, arquivo inteiro, nunca por print). errors=
# "backslashreplace" e' o fail-safe para o proximo simbolo que
# TODO.md's status column ainda vai ganhar.
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")

import citation_grammar
import check_selftest_orphan
import test_name_inventory

SCRIPT_NAME = "check_claim_citations.py"
EXCEPTIONS_RELPATH = os.path.join("tests", "claim_exceptions.txt")
_STATIC_ASSERT_WINDOW_LINES = 60

# --- vocabulario fechado (D15) -------------------------------------------

_EQUALITY_TERMS = (
    "identical",
    "identically",
    "same on both",
    "same on all",
    "both systems",
    "both platforms",
    "all five",
    "every platform",
)
_MEASUREMENT_TERMS = ("measured", "proved", "proven")
_ALL_TERMS = _EQUALITY_TERMS + _MEASUREMENT_TERMS


def _term_pattern(term):
    return re.compile(r"\b" + r"\s+".join(re.escape(word) for word in term.split()) + r"\b", re.IGNORECASE)


_TERM_PATTERNS = tuple((term, _term_pattern(term)) for term in _ALL_TERMS)

_BY_CONSTRUCTION_RE = re.compile(r"\bby\s+construction\b", re.IGNORECASE)
_STATIC_ASSERT_MENTION_RE = re.compile(r"\bstatic_assert\b")
_STATIC_ASSERT_CALL_RE = re.compile(r"\bstatic_assert\s*\(")


def find_claim_terms(spaced_text):
    """Devolve a lista (ordem do vocabulario, D15) dos termos do
    vocabulario fechado que aparecem em `spaced_text` - lista vazia
    quando o bloco nao alega nada."""
    return [term for term, pattern in _TERM_PATTERNS if pattern.search(spaced_text)]


# --- extracao de blocos de comentario -------------------------------------

_LINE_COMMENT_RE = re.compile(r"^\s*//(.*)$")


def extract_comment_blocks(text):
    """Devolve a lista de blocos de comentario de LINHA contiguos (nao
    ha comentario de bloco /* */ em include/**/*.hpp - confirmado por
    `git ls-files -z 'include/*.hpp' | xargs -0 grep -cE '/\\*'`, zero
    ocorrencias em toda a arvore em 24/09/2026; se isso mudar um dia,
    este extrator PRECISA aprender a forma nova, e o piso de varredura
    abaixo e' o que vai denunciar um bloco /* */ sendo ignorado
    silenciosamente, nunca este comentario sozinho).

    Cada bloco carrega DUAS juncoes do mesmo conteudo (ver o
    cabecalho de citation_grammar.py: um identificador longo pode ser
    quebrado pelo reflow do comentario sem nenhum espaco no ponto da
    quebra - so a juncao SEM separador reconstroi esse caso):
      - spaced_text: linhas unidas por um espaco (o caso comum, quebra
        numa fronteira de palavra de verdade).
      - tight_text: linhas concatenadas sem separador nenhum."""
    blocks = []
    current = []

    def flush():
        if not current:
            return
        start_line = current[0][0]
        end_line = current[-1][0]
        spaced_text = " ".join(content.strip() for _, content in current if content.strip())
        # tight_text usa strip() COMPLETO por linha (nunca so' um
        # espaco): uma linha de continuacao de item de lista chega
        # aqui com indentacao (varios espacos) preservada por
        # desenho - essa indentacao e' formatacao do comentario, nao
        # parte da prosa, e sobrevivendo ela quebra a reconstrucao de
        # um identificador partido no meio pelo reflow (achado real,
        # loop.hpp:165-172, "loop_callbacks_type_" + "\n    test.cpp"
        # - sem o strip() completo aqui, o tight_text vira "..type_
        # "    "test.cpp.." com os 4 espacos de indentacao no meio, e
        # a busca por substring falha mesmo com o nome certo presente).
        tight_text = "".join(content.strip() for _, content in current)
        blocks.append(
            {
                "start_line": start_line,
                "end_line": end_line,
                "spaced_text": spaced_text,
                "tight_text": tight_text,
            }
        )
        current.clear()

    for line_no, raw_line in enumerate(text.splitlines(), start=1):
        match = _LINE_COMMENT_RE.match(raw_line)
        if match is None:
            flush()
            continue
        content = match.group(1)
        if content.startswith(" "):
            content = content[1:]
        current.append((line_no, content))
    flush()
    return blocks


# --- resolucao de cada bloco alegado --------------------------------------


def _static_assert_follows(file_lines, block_end_line):
    """True quando um static_assert(...) REAL aparece nas proximas
    _STATIC_ASSERT_WINDOW_LINES linhas do arquivo, apos o fim do
    bloco (indice 1-based `block_end_line`). file_lines e' 0-based
    (splitlines()); block_end_line ja e' a ULTIMA linha do bloco de
    comentario, entao a janela comeca em file_lines[block_end_line]
    (a linha seguinte, indice 0-based == numero de linha 1-based do
    fim do bloco)."""
    window = file_lines[block_end_line : block_end_line + _STATIC_ASSERT_WINDOW_LINES]
    return any(_STATIC_ASSERT_CALL_RE.search(line) for line in window)


def resolve_block(block, file_lines, known_test_names):
    """Devolve um dict {"status": ..., "detail": ...} para um bloco
    que JA contem ao menos um termo do vocabulario fechado (o
    chamador so invoca isto depois de find_claim_terms() nao-vazio).
    status um de: "cited_test", "static_assert", "by_construction",
    "unresolved" (excecao e' resolvida por quem chama, comparando
    contra tests/claim_exceptions.txt - este resolvedor nao conhece
    o arquivo de excecoes)."""
    unknown = citation_grammar.unknown_cited_names(block["spaced_text"], known_test_names)
    if unknown:
        return {"status": "unknown_test_name", "detail": ", ".join(unknown)}
    cited_name = citation_grammar.has_cited_test_reference(
        block["spaced_text"], block["tight_text"], known_test_names
    )
    if cited_name is not None:
        return {"status": "cited_test", "detail": cited_name}
    if _STATIC_ASSERT_MENTION_RE.search(block["spaced_text"]) and _static_assert_follows(
        file_lines, block["end_line"]
    ):
        return {"status": "static_assert", "detail": None}
    if _BY_CONSTRUCTION_RE.search(block["spaced_text"]):
        return {"status": "by_construction", "detail": None}
    return {"status": "unresolved", "detail": None}


# --- tests/claim_exceptions.txt -------------------------------------------


def parse_claim_exceptions_text(text, source_label="tests/claim_exceptions.txt"):
    """Formato: "arquivo | trecho-ancora | item" - um registro por
    linha, "#" comentario, linha em branco ignorada. MESMA forma de
    tests/parity_exceptions.txt (check_test_parity.py's own parse_
    exceptions_text()), tres campos em vez de quatro/cinco porque
    esta excecao nao tem "sistema_onde_falta" nem apelido - so aponta
    para um trecho de comentario e o item que ainda deixa a alegacao
    sem citacao."""
    exceptions = []
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|")]
        if len(parts) != 3:
            fail(
                f"{source_label}: linha malformada (esperava 3 campos separados por "
                f"'|', achou {len(parts)}): {line!r}"
            )
        file_relpath, anchor, item = parts
        if not anchor:
            fail(f"{source_label}: trecho-ancora vazio: {line!r}")
        exceptions.append({"file": file_relpath, "anchor": anchor, "item": item, "used": False})
    return exceptions


def validate_claim_exceptions(exceptions, todo_status):
    """Mesma regra de morte de check_test_parity.py's own validate_
    exceptions(): item que nao existe em TODO.md, ou que ja esta
    CONCLUIDO (✅), invalida a linha - a alegacao ou ja foi resolvida
    (e a excecao deveria ter sumido junto) ou nunca devia ter apontado
    para ali."""
    errors = []
    for exc in exceptions:
        item = exc["item"]
        entry = todo_status.get(item)
        if entry is None:
            errors.append(f"{exc['file']}: excecao cita item {item!r}, que nao existe em TODO.md")
            continue
        if entry["concluded"]:
            errors.append(
                f"{exc['file']}: excecao aponta para o item {item!r}, marcado como CONCLUIDO "
                f"({entry['status_text']}) em TODO.md - a alegacao deveria ter sido resolvida "
                "(citar teste ou reescrever) e esta linha apagada de tests/claim_exceptions.txt"
            )
    return errors


def find_matching_exception(file_relpath, block, exceptions):
    """Devolve a primeira excecao (nao usada ainda) cujo `file` bate
    com `file_relpath` e cujo `anchor` e substring do bloco (spaced ou
    tight - mesma razao das duas juncoes do resolvedor acima: o
    trecho-ancora escrito a mao pode ter sido copiado da prosa
    original, que pode ter sido reflow depois). Marca `used=True` na
    excecao encontrada - quem chama depois soma as NAO usadas como
    mortas (gemeo L-17 do apelido morto de check_test_parity.py)."""
    for exc in exceptions:
        if exc["file"] != file_relpath:
            continue
        if exc["anchor"] in block["spaced_text"] or exc["anchor"] in block["tight_text"]:
            exc["used"] = True
            return exc
    return None


# --- TODO.md status (mesma leitura de check_test_parity.py's own
# parse_todo_status_text(), reusada por importacao para nao duplicar a
# tabela de 12 colunas / indice do Status) --------------------------------


def parse_todo_status_text(text):
    import check_test_parity

    return check_test_parity.parse_todo_status_text(text)


# --- IO -------------------------------------------------------------------


def fail(message):
    print(f"{SCRIPT_NAME}: {message}", file=sys.stderr)
    sys.exit(1)


def read_text_lenient(path):
    try:
        with open(path, "r", encoding="utf-8", errors="surrogateescape") as handle:
            return handle.read()
    except OSError:
        return None


def split_directory_links(root, relpaths):
    """GATE-SYMLINK-ENUMERATION: devolve (relpaths sem os vinculos simbolicos para DIRETORIO, quantos
    foram tirados). Um vinculo para diretorio nao e cabecalho: nao e aberto, e a contagem o declara."""
    dir_links = {
        p for p in relpaths
        if os.path.islink(os.path.join(root, p)) and os.path.isdir(os.path.join(root, p))
    }
    return [p for p in relpaths if p not in dir_links], len(dir_links)


# --- modo real -------------------------------------------------------------


def scan_claims(hpp_paths, hpp_texts, known_test_names, exceptions):
    """Funcao pura sobre texto ja lido - o mesmo caminho de codigo
    roda em real_main() e em --selftest. Devolve (results, counts):
    results e a lista de todo bloco alegado (status "cited_test"/
    "static_assert"/"by_construction"/"excepted"/"unresolved"),
    counts e um dict com a contagem de cada status mais "blocks_
    scanned" (denominador do piso de varredura)."""
    results = []
    blocks_scanned = 0
    lists_read = 0
    names_checked = 0
    lists_multi = 0
    for relpath in hpp_paths:
        text = hpp_texts.get(relpath)
        if text is None:
            continue
        file_lines = text.splitlines()
        for block in extract_comment_blocks(text):
            terms = find_claim_terms(block["spaced_text"])
            if not terms:
                continue
            blocks_scanned += 1
            for names in citation_grammar.proved_name_lists(block["spaced_text"], known_test_names):
                lists_read += 1
                names_checked += len(names)
                lists_multi += 1 if len(names) > 1 else 0
            resolved = resolve_block(block, file_lines, known_test_names)
            status = resolved["status"]
            detail = resolved["detail"]
            if status == "unresolved":
                exc = find_matching_exception(relpath, block, exceptions)
                if exc is not None:
                    status = "excepted"
                    detail = exc["item"]
            results.append(
                {
                    "file": relpath,
                    "line": block["start_line"],
                    "terms": terms,
                    "status": status,
                    "detail": detail,
                }
            )
    counts = {"blocks_scanned": blocks_scanned, "lists_read": lists_read, "names_checked": names_checked, "lists_multi": lists_multi}
    for status in ("cited_test", "static_assert", "by_construction", "excepted", "unresolved", "unknown_test_name"):
        counts[status] = sum(1 for r in results if r["status"] == status)
    return results, counts


def real_main(args):
    if len(args) != 1:
        fail("usage: check_claim_citations.py --check <repo-root>")
    root = args[0]

    known_test_names = test_name_inventory.real_main([root])

    hpp_relpaths, ok = check_selftest_orphan.scanned_paths(root)
    if not ok:
        fail(f"'git ls-files' falhou em '{root}' (nao e repositorio git, ou git indisponivel)")
    hpp_relpaths = sorted(p for p in hpp_relpaths if p.startswith("include/") and p.endswith(".hpp"))
    # GATE-SYMLINK-ENUMERATION: a link to a DIRECTORY is not a header; it is counted and declared,
    # never opened (a silent skip there was the defect). A link to a file stays in the scan.
    hpp_relpaths, dir_link_count = split_directory_links(root, hpp_relpaths)
    if dir_link_count:
        print(f"{SCRIPT_NAME}: {dir_link_count} vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)")
    if not hpp_relpaths:
        fail("varredura vazia: 0 cabecalho(s) .hpp em include/ - GODS_LAWS.md GL-40")
    hpp_texts = {p: read_text_lenient(os.path.join(root, p)) for p in hpp_relpaths}

    exceptions_path = os.path.join(root, EXCEPTIONS_RELPATH)
    exceptions_text = read_text_lenient(exceptions_path)
    if exceptions_text is None:
        fail(f"nao foi possivel ler '{exceptions_path}'")
    exceptions = parse_claim_exceptions_text(exceptions_text)

    todo_path = os.path.join(root, "TODO.md")
    todo_text = read_text_lenient(todo_path)
    if todo_text is None:
        fail(f"nao foi possivel ler '{todo_path}'")
    todo_status = parse_todo_status_text(todo_text)

    exc_errors = validate_claim_exceptions(exceptions, todo_status)
    if exc_errors:
        for error in exc_errors:
            print(f"{SCRIPT_NAME}: {error}", file=sys.stderr)
        fail(f"{len(exc_errors)} excecao(oes) invalida(s) em {EXCEPTIONS_RELPATH} (ver acima)")

    results, counts = scan_claims(hpp_relpaths, hpp_texts, known_test_names, exceptions)

    dead_exceptions = [exc for exc in exceptions if not exc["used"]]

    print(
        f"{SCRIPT_NAME}: {len(hpp_relpaths)} cabecalho(s) .hpp varrido(s), "
        f"{counts['blocks_scanned']} bloco(s) de comentario com alegacao do vocabulario fechado"
    )
    print(
        f"{SCRIPT_NAME}: {counts['cited_test']} citada(s) por teste, "
        f"{counts['static_assert']} por static_assert, "
        f"{counts['by_construction']} por construcao (sem teste), "
        f"{counts['excepted']} por excecao, "
        f"{counts['unresolved']} sem citacao, "
        f"{counts['unknown_test_name']} com nome de teste inexistente"
    )
    print(f"{SCRIPT_NAME}: {len(exceptions)} excecao(oes) em {EXCEPTIONS_RELPATH}, {len(dead_exceptions)} morta(s)")
    print(
        f"{SCRIPT_NAME}: {counts['lists_read']} lista(s) 'Proved by' lida(s), "
        f"{counts['lists_multi']} com mais de um nome, {counts['names_checked']} nome(s) conferido(s) no inventario"
    )

    if counts["lists_read"] == 0:
        fail(
            "varredura vazia de listas 'Proved by': nenhuma lista de nomes foi lida - GODS_LAWS.md GL-40, "
            "isto e' sinal de leitor quebrado, nunca 'nenhuma citacao tem nome'"
        )

    if counts["blocks_scanned"] == 0:
        fail(
            "varredura vazia: nenhum bloco de comentario com vocabulario fechado encontrado - "
            "GODS_LAWS.md GL-40, isto e sinal de vocabulario/extrator quebrado, nunca 'nenhuma "
            "alegacao existe' (o vocabulario ja apareceu em dezenas de cabecalhos, medido em "
            "24/09/2026)"
        )

    unknown_names = [r for r in results if r["status"] == "unknown_test_name"]
    if unknown_names:
        for r in unknown_names:
            print(
                f"{SCRIPT_NAME}: {r['file']}:{r['line']}: 'Proved by:' cita nome(s) que nao existe(m) "
                f"na suite: {r['detail']}",
                file=sys.stderr,
            )
        fail(f"{len(unknown_names)} alegacao(oes) com nome de teste inexistente (ver acima)")

    unresolved = [r for r in results if r["status"] == "unresolved"]
    if unresolved:
        for r in unresolved:
            print(
                f"{SCRIPT_NAME}: {r['file']}:{r['line']}: alegacao sem citacao "
                f"(termo(s): {', '.join(r['terms'])})",
                file=sys.stderr,
            )
        fail(f"{len(unresolved)} alegacao(oes) sem citacao (ver acima)")

    if dead_exceptions:
        for exc in dead_exceptions:
            print(
                f"{SCRIPT_NAME}: excecao morta - {exc['file']} | {exc['anchor']!r} | {exc['item']} "
                "nao casou com nenhum bloco alegado real (a alegacao ja foi resolvida de outro jeito, "
                "ou o trecho-ancora nao existe mais)",
                file=sys.stderr,
            )
        fail(f"{len(dead_exceptions)} excecao(oes) morta(s) em {EXCEPTIONS_RELPATH} (ver acima)")

    return results


# --- controles do --selftest -----------------------------------------------

_FIXTURE_HPP_TEXT_UNCITED = (
    "// This value is measured to be identical on every platform, but\n"
    "// nothing here says who measured it.\n"
    "struct thing {};\n"
)

_FIXTURE_HPP_TEXT_CITED = (
    "// This value is measured to be identical on every platform.\n"
    "// Proved by: real_registrado_test (both systems, same result).\n"
    "struct thing {};\n"
)

_FIXTURE_HPP_TEXT_STATIC_ASSERT = (
    "// This aggregate is trivially copyable, measured the same on\n"
    "// every platform via a static_assert right below.\n"
    "static_assert(std::is_trivially_copyable_v<thing>, \"must stay flat\");\n"
)

_FIXTURE_HPP_TEXT_BY_CONSTRUCTION = (
    "// The refusal is identical on every platform by construction,\n"
    "// not by measurement - the common validation layer runs before\n"
    "// any backend sees the request.\n"
    "struct thing {};\n"
)

_FIXTURE_HPP_TEXT_NO_CLAIM = "// A comment with no claim vocabulary at all.\nstruct thing {};\n"

# A forma do achado da S6 (D-W8-1086, CITATION-COMMON-WORD): a alegacao
# e um "see" num paragrafo, a palavra comum que tambem e nome de teste
# (o exemplo `shapes`) na prosa de outro.
_FIXTURE_HPP_TEXT_COMMON_WORD = (
    "// Every compiler on all five platforms lays this out identically\n"
    "// (see the unit enum's own comment below).\n"
    "//\n"
    "// The cost of three parallel {magnitude, unit} shapes is three enums.\n"
    "struct thing {};\n"
)


def _selftest_find_claim_terms():
    terms = find_claim_terms("This value is measured to be identical on every platform.")
    if set(terms) != {"measured", "identical", "every platform"}:
        print(f"selftest: TERMOS FALHOU: {terms}", file=sys.stderr)
        return False
    if find_claim_terms("This function never allocates and always returns a value."):
        print("selftest: TERMOS FALHOU ('never'/'always' nao deveriam contar - D15)", file=sys.stderr)
        return False
    print(f"selftest: TERMOS OK: {sorted(set(terms))}")
    return True


def _selftest_extract_comment_blocks():
    text = "// linha um\n// linha dois\n\nint code();\n// bloco separado\n"
    blocks = extract_comment_blocks(text)
    if len(blocks) != 2:
        print(f"selftest: BLOCOS FALHOU (esperava 2 blocos): {blocks}", file=sys.stderr)
        return False
    if blocks[0]["spaced_text"] != "linha um linha dois":
        print(f"selftest: BLOCOS FALHOU (spaced_text errado): {blocks[0]}", file=sys.stderr)
        return False
    print(f"selftest: BLOCOS OK: {[b['spaced_text'] for b in blocks]}")
    return True


# VERMELHO da tabela E3: "measured sem citacao reprova".
def _selftest_uncited_claim_unresolved():
    known = {"real_registrado_test"}
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_UNCITED)
    file_lines = _FIXTURE_HPP_TEXT_UNCITED.splitlines()
    resolved = [resolve_block(b, file_lines, known) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "unresolved" for r in resolved):
        print(f"selftest: SEM-CITACAO FALHOU (deveria ficar 'unresolved'): {resolved}", file=sys.stderr)
        return False
    print("selftest: SEM-CITACAO OK (alegacao sem nenhuma das tres formas de citacao fica 'unresolved')")
    return True


# VERMELHO da tabela E3: "citacao de teste que nao existe reprova".
def _selftest_cited_but_unknown_test_unresolved():
    known = {"outro_test_qualquer"}
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_CITED)
    file_lines = _FIXTURE_HPP_TEXT_CITED.splitlines()
    resolved = [resolve_block(b, file_lines, known) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "unknown_test_name" for r in resolved):
        print(f"selftest: TESTE-FANTASMA FALHOU (nome fora do inventario deveria ficar 'unknown_test_name'): {resolved}", file=sys.stderr)
        return False
    print("selftest: TESTE-FANTASMA OK (citacao de teste que nao existe no inventario nunca resolve)")
    return True


def _selftest_cited_real_test_resolved():
    known = {"real_registrado_test"}
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_CITED)
    file_lines = _FIXTURE_HPP_TEXT_CITED.splitlines()
    resolved = [resolve_block(b, file_lines, known) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "cited_test" or r["detail"] != "real_registrado_test" for r in resolved):
        print(f"selftest: CITACAO-REAL FALHOU: {resolved}", file=sys.stderr)
        return False
    print("selftest: CITACAO-REAL OK (nome real do inventario resolve como 'cited_test')")
    return True


# VERMELHO de regressao (S6): a palavra comum da prosa, que tambem e o
# nome do exemplo `shapes` no inventario, nao resolve a alegacao. Com a
# gramatica de antes de CITATION-COMMON-WORD, resolvia como
# "cited_test" pelo "see" do outro paragrafo.
def _selftest_common_word_in_prose_unresolved():
    known = {"shapes", "draw2d_shapes_parity_test"}
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_COMMON_WORD)
    file_lines = _FIXTURE_HPP_TEXT_COMMON_WORD.splitlines()
    resolved = [resolve_block(b, file_lines, known) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "unresolved" for r in resolved):
        print(f"selftest: PALAVRA-COMUM FALHOU (a prosa virou citacao): {resolved}", file=sys.stderr)
        return False
    print("selftest: PALAVRA-COMUM OK (palavra comum da prosa, que tambem e nome de teste, nao resolve a alegacao)")
    return True


def _selftest_static_assert_nearby_resolved():
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_STATIC_ASSERT)
    file_lines = _FIXTURE_HPP_TEXT_STATIC_ASSERT.splitlines()
    resolved = [resolve_block(b, file_lines, set()) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "static_assert" for r in resolved):
        print(f"selftest: STATIC-ASSERT FALHOU: {resolved}", file=sys.stderr)
        return False
    print("selftest: STATIC-ASSERT OK ('static_assert' mencionado + static_assert( real perto resolve)")
    return True


# Mutante que mata: aceitar 'static_assert' mencionado SEM um
# static_assert( real por perto (a mencao sozinha, em prosa, sem o
# codigo, nao prova nada).
def _selftest_static_assert_mentioned_without_real_one_unresolved():
    text = "// This is measured the same on every platform via a static_assert.\nstruct thing {};\n"
    blocks = extract_comment_blocks(text)
    file_lines = text.splitlines()
    resolved = [resolve_block(b, file_lines, set()) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "unresolved" for r in resolved):
        print(f"selftest: STATIC-ASSERT-FANTASMA FALHOU: {resolved}", file=sys.stderr)
        return False
    print("selftest: STATIC-ASSERT-FANTASMA OK ('static_assert' mencionado sem um real por perto nao resolve)")
    return True


def _selftest_by_construction_resolved_and_counted_apart():
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_BY_CONSTRUCTION)
    file_lines = _FIXTURE_HPP_TEXT_BY_CONSTRUCTION.splitlines()
    resolved = [resolve_block(b, file_lines, set()) for b in blocks if find_claim_terms(b["spaced_text"])]
    if not resolved or any(r["status"] != "by_construction" for r in resolved):
        print(f"selftest: POR-CONSTRUCAO FALHOU: {resolved}", file=sys.stderr)
        return False
    print("selftest: POR-CONSTRUCAO OK ('by construction' resolve numa categoria propria)")
    return True


def _selftest_no_claim_vocabulary_no_blocks_flagged():
    blocks = extract_comment_blocks(_FIXTURE_HPP_TEXT_NO_CLAIM)
    flagged = [b for b in blocks if find_claim_terms(b["spaced_text"])]
    if flagged:
        print(f"selftest: SEM-ALEGACAO FALHOU (bloco sem vocabulario foi sinalizado): {flagged}", file=sys.stderr)
        return False
    print("selftest: SEM-ALEGACAO OK (bloco sem vocabulario fechado nunca e sinalizado)")
    return True


# VERMELHO da tabela E3: "exceção apontando para item concluído
# reprova".
def _selftest_exception_pointing_to_concluded_item_rejected():
    todo_status = {
        "ITEM-ABERTO": {"status_text": "🔍 Pendente verificação", "concluded": False},
        "ITEM-FECHADO": {"status_text": "✅ Feito", "concluded": True},
    }
    exceptions = parse_claim_exceptions_text(
        "include/glintfx/x.hpp | trecho de exemplo | ITEM-FECHADO\n"
    )
    errors = validate_claim_exceptions(exceptions, todo_status)
    if not errors:
        print("selftest: EXCECAO-ITEM-CONCLUIDO FALHOU (deveria reprovar)", file=sys.stderr)
        return False
    print(f"selftest: EXCECAO-ITEM-CONCLUIDO OK (excecao para item ✅ reprova): {errors}")
    return True


def _selftest_exception_pointing_to_open_item_accepted():
    todo_status = {"ITEM-ABERTO": {"status_text": "⏳ Pendente", "concluded": False}}
    exceptions = parse_claim_exceptions_text("include/glintfx/x.hpp | trecho de exemplo | ITEM-ABERTO\n")
    errors = validate_claim_exceptions(exceptions, todo_status)
    if errors:
        print(f"selftest: EXCECAO-ITEM-ABERTO FALHOU (nao deveria reprovar): {errors}", file=sys.stderr)
        return False
    print("selftest: EXCECAO-ITEM-ABERTO OK (excecao para item aberto passa)")
    return True


# Gemeo L-17 do apelido morto de check_test_parity.py: excecao cujo
# trecho-ancora nunca casa com bloco alegado real fica "nao usada" e
# tem de reprovar como morta.
def _selftest_dead_exception_detected():
    known = set()
    exceptions = parse_claim_exceptions_text(
        "include/glintfx/gfss/value.hpp | frase que nao existe em lugar nenhum | ITEM-ABERTO\n"
    )
    _, counts = scan_claims(
        ["include/glintfx/gfss/value.hpp"],
        {"include/glintfx/gfss/value.hpp": _FIXTURE_HPP_TEXT_UNCITED},
        known,
        exceptions,
    )
    dead = [exc for exc in exceptions if not exc["used"]]
    if not dead:
        print("selftest: EXCECAO-MORTA FALHOU (deveria ter ficado sem uso)", file=sys.stderr)
        return False
    print(f"selftest: EXCECAO-MORTA OK (excecao cujo trecho-ancora nunca casa fica marcada morta): {counts}")
    return True


def _selftest_matching_exception_resolves_and_is_used():
    known = set()
    exceptions = parse_claim_exceptions_text(
        "include/glintfx/gfss/value.hpp | measured to be identical | ITEM-ABERTO\n"
    )
    results, counts = scan_claims(
        ["include/glintfx/gfss/value.hpp"],
        {"include/glintfx/gfss/value.hpp": _FIXTURE_HPP_TEXT_UNCITED},
        known,
        exceptions,
    )
    if counts["excepted"] != 1 or counts["unresolved"] != 0:
        print(f"selftest: EXCECAO-CASA FALHOU: {counts} / {results}", file=sys.stderr)
        return False
    if not exceptions[0]["used"]:
        print("selftest: EXCECAO-CASA FALHOU (excecao deveria ter sido marcada usada)", file=sys.stderr)
        return False
    print(f"selftest: EXCECAO-CASA OK (trecho-ancora presente no bloco resolve como 'excepted'): {counts}")
    return True


# VERMELHO da tabela E3: "varredura vazia reprova" - zero blocos com
# vocabulario fechado no universo de arquivos varridos.
# PISO (GL-40): a contagem de listas e de nomes conferidos sai do scan, nao de
# um contador fixo; uma lista com dois nomes conta uma lista e dois nomes.
def _selftest_proved_lists_counted_and_names_conferred():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: window_parity_test and rslt_test (both systems).\n"
        "struct thing {};\n"
    )
    known = {"window_parity_test", "rslt_test"}
    _, counts = scan_claims(["include/x.hpp"], {"include/x.hpp": text}, known, [])
    if counts["lists_read"] != 1 or counts["names_checked"] != 2 or counts["lists_multi"] != 1:
        print(f"{SCRIPT_NAME} selftest: PISO-LISTAS FALHOU (contagem errada): {counts}", file=sys.stderr)
        return False
    print("selftest: PISO-LISTAS OK (uma lista de dois nomes conta uma lista, dois nomes conferidos)")
    return True


def _selftest_empty_scan_yields_zero_blocks():
    _, counts = scan_claims(
        ["include/glintfx/x.hpp"],
        {"include/glintfx/x.hpp": _FIXTURE_HPP_TEXT_NO_CLAIM},
        set(),
        [],
    )
    if counts["blocks_scanned"] != 0:
        print(f"selftest: VARREDURA-VAZIA FALHOU (deveria contar zero blocos): {counts}", file=sys.stderr)
        return False
    print("selftest: VARREDURA-VAZIA OK (universo sem vocabulario fechado mede zero blocos - real_main reprova nisso)")
    return True


# MEDIDO, NUNCA SUPOSTO: roda contra a arvore real deste repositorio
# (o mesmo caminho de codigo de real_main), sem as duas reprovacoes
# finais (sem citacao / excecao morta) - so prova que o piso de
# varredura nao esta zerado na arvore real e que tests/claim_
# exceptions.txt tem forma valida. Pula, declarado, se git nao
# funcionar aqui.
def _selftest_measured_scan_on_real_tree(repo_root=None):
    if repo_root is None:
        here = os.path.dirname(os.path.abspath(__file__))
        repo_root = os.path.abspath(os.path.join(here, "..", ".."))
    hpp_relpaths, ok = check_selftest_orphan.scanned_paths(repo_root)
    if not ok:
        print("selftest: MEDIDO-ARVORE-REAL PULADO (git ls-files indisponivel aqui - declarado, nao calado)")
        return SELFTEST_SKIPPED
    hpp_relpaths = sorted(p for p in hpp_relpaths if p.startswith("include/") and p.endswith(".hpp"))
    hpp_relpaths, _dir_links = split_directory_links(repo_root, hpp_relpaths)
    if not hpp_relpaths:
        print("selftest: MEDIDO-ARVORE-REAL PULADO (nenhum .hpp em include/ aqui - declarado, nao calado)")
        return SELFTEST_SKIPPED
    hpp_texts = {p: read_text_lenient(os.path.join(repo_root, p)) for p in hpp_relpaths}
    known_test_names, ok2 = _known_names_on_real_tree(repo_root)
    if not ok2:
        print("selftest: MEDIDO-ARVORE-REAL PULADO (inventario de testes indisponivel aqui - declarado, nao calado)")
        return SELFTEST_SKIPPED
    exceptions_text = read_text_lenient(os.path.join(repo_root, EXCEPTIONS_RELPATH))
    exceptions = parse_claim_exceptions_text(exceptions_text) if exceptions_text is not None else []
    results, counts = scan_claims(hpp_relpaths, hpp_texts, known_test_names, exceptions)
    print(
        f"selftest: MEDIDO-ARVORE-REAL: {len(hpp_relpaths)} cabecalho(s), "
        f"{counts['blocks_scanned']} bloco(s) alegado(s), {counts}"
    )
    if counts["blocks_scanned"] == 0:
        print("selftest: MEDIDO-ARVORE-REAL FALHOU (piso de varredura zerado contra a arvore real)", file=sys.stderr)
        return False
    return True


def _known_names_on_real_tree(repo_root):
    cmake_text = read_text_lenient(os.path.join(repo_root, "tests", "CMakeLists.txt"))
    if cmake_text is None:
        return set(), False
    containerfile_text = read_text_lenient(os.path.join(repo_root, "tests", "container", "Containerfile"))
    cpp_paths, ok = check_selftest_orphan.scanned_paths(repo_root)
    if not ok:
        return set(), False
    cpp_paths = [p for p in cpp_paths if p.endswith(".cpp")]
    cpp_texts = {p: read_text_lenient(os.path.join(repo_root, p)) for p in cpp_paths}
    names = test_name_inventory.build_inventory_from_texts(cmake_text, containerfile_text, cpp_texts)
    return names, True


_SELFTEST_KNOWN_NAMES = {"window_parity_test", "rslt_test", "alpha_parity_test"}


def _selftest_first_block_status(comment_text):
    """Status do primeiro bloco de `comment_text` (so' comentario de
    linha), resolvido contra _SELFTEST_KNOWN_NAMES - a mesma chamada
    que scan_claims faz para cada bloco do portao real."""
    blocks = extract_comment_blocks(comment_text)
    if not blocks:
        return "no_block"
    return resolve_block(blocks[0], comment_text.splitlines(), _SELFTEST_KNOWN_NAMES)["status"]


# VERMELHO (CLAIM-CITATIONS-FIRST-NAME-ONLY, TODO.md): "Proved by:" com
# dois nomes; o primeiro existe, o segundo NAO. O portao so conferia o
# primeiro, e o bloco passava como citado.
def _selftest_second_name_unknown_rejected():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: window_parity_test and nome_inventado_test (both systems).\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "unknown_test_name":
        print(
            f"{SCRIPT_NAME} selftest: SEGUNDO-NOME FALHOU (nome inventado no segundo lugar do "
            f"'Proved by:' foi aceito; status={status!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: SEGUNDO-NOME OK (nome inventado no segundo lugar do 'Proved by:' reprova)")
    return True


# VERMELHO (CLAIM-CITATION-NAME-GATE, TODO.md): nome unico, inexistente,
# no 'Proved by:'. Hoje reprova so' por acaso (sem nenhum nome real no
# bloco) e com a mensagem 'sem citacao', nunca pelo nome.
def _selftest_single_unknown_name_rejected():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: nome_inventado_test (both systems).\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "unknown_test_name":
        print(
            f"{SCRIPT_NAME} selftest: NOME-UNICO FALHOU (nome inexistente reprovado sem o nome, "
            f"status={status!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: NOME-UNICO OK ('Proved by:' com um unico nome inexistente reprova pelo nome)")
    return True


# VERMELHO (CLAIM-CITATION-NAME-GATE, TODO.md, o mesmo furo por outro
# caminho): o nome inventado fica na frase do 'Proved by:' e um nome real
# aparece na frase seguinte do mesmo bloco. Hoje o real basta.
def _selftest_unknown_name_beside_real_one_in_other_sentence_rejected():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: nome_inventado_test (both systems). See window_parity_test.\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "unknown_test_name":
        print(
            f"{SCRIPT_NAME} selftest: VIZINHO-REAL FALHOU (nome inventado aceito por causa de um "
            f"nome real em outra frase; status={status!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: VIZINHO-REAL OK (nome inexistente nao e' salvo por nome real de outra frase)")
    return True


# VERMELHO (CLAIM-CITATIONS-FIRST-NAME-ONLY, mutante M3): o mesmo nome
# inexistente repetido na mesma lista. O nome real vem primeiro; o
# inexistente aparece duas vezes e tem de reprovar o bloco pelo nome.
def _selftest_repeated_unknown_name_in_block_unknown():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: alpha_parity_test and beta_fake_test and beta_fake_test (both systems).\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "unknown_test_name":
        print(
            f"{SCRIPT_NAME} selftest: NOME-REPETIDO-BLOCO FALHOU (nome inexistente repetido na "
            f"mesma lista foi aceito; status={status!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: NOME-REPETIDO-BLOCO OK (nome inexistente repetido na mesma lista reprova o bloco)")
    return True


# CONTROLE: lista de nomes reais inteira continua aceita (nenhum falso
# positivo sobre a forma que o repositorio ja escreve).
def _selftest_real_name_list_still_cited():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: window_parity_test, rslt_test and window_parity_test (both systems).\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "cited_test":
        print(f"{SCRIPT_NAME} selftest: LISTA-REAL FALHOU (lista de nomes reais nao aceita: {status!r})", file=sys.stderr)
        return False
    print("selftest: LISTA-REAL OK (lista de nomes reais inteira continua citada)")
    return True


# CONTROLE: identificador partido pelo reflow (tight junction) continua
# aceito; a metade "window_parity_" sozinha nao vira nome inventado.
def _selftest_wrapped_identifier_still_cited():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: window_parity_\n"
        "// test (both systems).\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "cited_test":
        print(f"{SCRIPT_NAME} selftest: IDENT-PARTIDO FALHOU (identificador partido reprovado: {status!r})", file=sys.stderr)
        return False
    print("selftest: IDENT-PARTIDO OK (identificador partido pelo reflow continua citado)")
    return True


# CONTROLE: caminho de arquivo na frase do 'Proved by:' nao e' nome de
# teste (check_x_y.py: o '.py' seguido o torna arquivo, nao candidato).
def _selftest_file_path_in_scope_is_not_a_name():
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: window_parity_test (see tests/tools/check_x_y.py).\n"
        "struct thing {};\n"
    )
    status = _selftest_first_block_status(text)
    if status != "cited_test":
        print(f"{SCRIPT_NAME} selftest: CAMINHO FALHOU (arquivo de caminho tratado como nome: {status!r})", file=sys.stderr)
        return False
    print("selftest: CAMINHO OK (arquivo citado no escopo nao e' nome de teste)")
    return True


# VERMELHO (PORTAO-CITACOES-CEGO-FOREACH, D-WP1-0196; esta fatia): "Proved by:"
# que cita um nome registrado por foreach tem de ser aceito. Antes da expansao,
# o inventario nao via o nome e o bloco saia como unknown_test_name.
def _selftest_foreach_registered_name_cited():
    known = test_name_inventory.build_inventory_from_texts(test_name_inventory.FOREACH_FIXTURE_CMAKE_TEXT, None, {})
    text = (
        "// Measured identical on every platform.\n"
        "// Proved by: `registrado_b_test` (both systems).\n"
        "struct thing {};\n"
    )
    blocks = extract_comment_blocks(text)
    status = resolve_block(blocks[0], text.splitlines(), known)["status"] if blocks else "no_block"
    if status != "cited_test":
        print(
            f"{SCRIPT_NAME} selftest: FOREACH-CITADO FALHOU (nome registrado por foreach nao foi "
            f"aceito como citacao; status={status!r})",
            file=sys.stderr,
        )
        return False
    print("selftest: FOREACH-CITADO OK (nome registrado por foreach e' citacao aceita)")
    return True


# SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle que nao pode rodar aqui devolve
# SELFTEST_SKIPPED, nunca True. O relatorio do --selftest nomeia o pulado como PULADO
# e nao o conta como OK.
SELFTEST_SKIPPED = object()


def _selftest_pulo_sem_git_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: sem binario git no PATH, o controle medido na
    # arvore real tem de se declarar PULADO (o sentinela), nunca devolver True.
    with tempfile.TemporaryDirectory() as empty_path:
        saved_path = os.environ.get("PATH")
        os.environ["PATH"] = empty_path
        captured = io.StringIO()
        try:
            with contextlib.redirect_stdout(captured):
                result = _selftest_measured_scan_on_real_tree()
        finally:
            if saved_path is None:
                os.environ.pop("PATH", None)
            else:
                os.environ["PATH"] = saved_path
    ok = result is SELFTEST_SKIPPED and "pulado" in captured.getvalue().lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-SEM-GIT {'OK' if ok else 'FALHOU'}: sem git no PATH, o controle medido se declara PULADO (nao conta como OK)")
    return ok


def _selftest_pulo_sem_include_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: raiz git sem include/ faz o controle medido se
    # declarar PULADO no sitio "nenhum .hpp em include/", nunca devolver True.
    if shutil.which("git") is None:
        print(f"{SCRIPT_NAME} --selftest: PULO-SEM-INCLUDE PULADO: sem git no PATH, a raiz de teste nao se monta")
        return SELFTEST_SKIPPED
    with tempfile.TemporaryDirectory() as tmp:
        if subprocess.run(["git", "-C", tmp, "init", "-q"], capture_output=True, check=False).returncode != 0:
            print(f"{SCRIPT_NAME} --selftest: PULO-SEM-INCLUDE PULADO: git init falhou aqui")
            return SELFTEST_SKIPPED
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            result = _selftest_measured_scan_on_real_tree(tmp)
    text = captured.getvalue()
    ok = result is SELFTEST_SKIPPED and "nenhum .hpp em include/" in text and "pulado" in text.lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-SEM-INCLUDE {'OK' if ok else 'FALHOU'}: raiz sem include/, o controle medido se declara PULADO (nao conta como OK)")
    return ok


def _selftest_pulo_sem_inventario_declared():
    # SELFTEST-PULO-ENGOLE-VERDE: raiz com um .hpp e sem tests/CMakeLists.txt faz o
    # controle medido se declarar PULADO no sitio "inventario de testes indisponivel".
    if shutil.which("git") is None:
        print(f"{SCRIPT_NAME} --selftest: PULO-SEM-INVENTARIO PULADO: sem git no PATH, a raiz de teste nao se monta")
        return SELFTEST_SKIPPED
    with tempfile.TemporaryDirectory() as tmp:
        if subprocess.run(["git", "-C", tmp, "init", "-q"], capture_output=True, check=False).returncode != 0:
            print(f"{SCRIPT_NAME} --selftest: PULO-SEM-INVENTARIO PULADO: git init falhou aqui")
            return SELFTEST_SKIPPED
        include_dir = os.path.join(tmp, "include", "glintfx")
        os.makedirs(include_dir)
        with open(os.path.join(include_dir, "x.hpp"), "w", encoding="utf-8") as handle:
            handle.write("// x\n")
        captured = io.StringIO()
        with contextlib.redirect_stdout(captured):
            result = _selftest_measured_scan_on_real_tree(tmp)
    text = captured.getvalue()
    ok = result is SELFTEST_SKIPPED and "inventario de testes indisponivel" in text and "pulado" in text.lower()
    print(f"{SCRIPT_NAME} --selftest: PULO-SEM-INVENTARIO {'OK' if ok else 'FALHOU'}: sem tests/CMakeLists.txt, o controle medido se declara PULADO (nao conta como OK)")
    return ok


def _selftest_relatorio_pulo():
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): a regra do relatorio e' ela mesma um controle.
    def exit_of(table):
        captured = io.StringIO()
        try:
            with contextlib.redirect_stdout(captured), contextlib.redirect_stderr(captured):
                _selftest_report_and_exit(table)
        except SystemExit as exit_request:
            return exit_request.code, captured.getvalue()
        return None, captured.getvalue()

    mixed_code, mixed_text = exit_of([("passa", True), ("pulado-x", SELFTEST_SKIPPED)])
    all_code, _ = exit_of([("pulado-a", SELFTEST_SKIPPED)])
    plain_code, plain_text = exit_of([("a", True), ("b", True)])
    # SELFTEST-PULO-ENGOLE-VERDE: um controle False reprova (rc != 0 e != 77) e nomeia
    # o falho como FALHOU; falha vence pulo (rc != 0 mesmo com um PULADO na lista).
    falha_code, falha_text = exit_of([("ok", True), ("quebrado", False)])
    misto_code, misto_text = exit_of([("falha", False), ("pulado", SELFTEST_SKIPPED)])
    # SELFTEST-PULO-ENGOLE-VERDE: a truthy value that is not True (1) must also reprovar.
    truthy_code, truthy_text = exit_of([("truthy", 1)])
    ok = (
        mixed_code is None
        and "PULADO" in mixed_text
        and "pulado-x" in mixed_text
        and "os 2 controles OK" not in mixed_text
        and all_code == 77
        and plain_code is None
        and "os 2 controles OK" in plain_text
        and falha_code not in (None, 0, 77)
        and "FALHOU" in falha_text
        and "quebrado" in falha_text
        and misto_code not in (None, 0, 77)
        and "falha" in misto_text
        and truthy_code not in (None, 0, 77)
        and "FALHOU" in truthy_text
        and "truthy" in truthy_text
    )
    print(f"{SCRIPT_NAME} --selftest: RELATORIO-PULO {'OK' if ok else 'FALHOU'}: pulado nomeado, nao contado como OK; so-pulado sai 77")
    return ok


def _selftest_report_and_exit(named_results):
    # SELFTEST-PULO-ENGOLE-VERDE (GL-40): um controle pulado nao e OK. Sem pulo, a
    # linha "os N controles OK" fica como estava; com pulo, nomeia cada PULADO e
    # sai 0 se algum controle rodou e passou; sai 77 so se NENHUM rodou.
    failed = [name for name, ok in named_results if ok is not SELFTEST_SKIPPED and not ok]
    skipped = [name for name, ok in named_results if ok is SELFTEST_SKIPPED]
    total = len(named_results)
    ran = total - len(skipped)
    # SELFTEST-PULO-ENGOLE-VERDE: reprovar nao depende so da lista 'failed'; qualquer
    # valor que nao seja True nem PULADO reprova e nomeia o controle.
    reprovados = [name for name, ok in named_results if ok is not True and ok is not SELFTEST_SKIPPED]
    if failed or reprovados or not named_results:
        print(f"{SCRIPT_NAME} --selftest: FALHOU: {', '.join(reprovados) or 'lista de controles vazia'}", file=sys.stderr)
        sys.exit(1)
    if not skipped:
        print(f"{SCRIPT_NAME} --selftest: os {ran} controles OK")
        return
    print(
        f"{SCRIPT_NAME} --selftest: {ran} de {total} controles rodaram e passaram; "
        f"{len(skipped)} PULADO(S), nao rodaram aqui e nao sao OK: {', '.join(skipped)}"
    )
    if ran == 0:
        print(f"{SCRIPT_NAME} --selftest: nenhum controle rodou (todos PULADOS)", file=sys.stderr)
        sys.exit(77)


# GATE-SYMLINK-ENUMERATION (GL-40): um vinculo simbolico para DIRETORIO em include/ nao e cabecalho.
# O --check conta o vinculo e declara a linha "N vinculo(s) simbolico(s) para diretorio fora da
# varredura (nao e arquivo)"; um vinculo para ARQUIVO continua lido pelo proprio link. Os controles
# rodam o --check de verdade (processo filho, o mesmo real_main) sobre um repositorio git temporario.
_SYMLINK_CLAIM_HPP = "// Identical on both systems. Proved by: `alpha_test`.\n#pragma once\n"
_SYMLINK_CLAIM_DEAD = "// Identical on both systems. Proved by: `nao_existe_test`.\n"


def _symlink_or_skip(target, link, is_dir):
    """Cria link -> target (alvo relativo ao diretorio do link; target_is_directory para diretorio).
    False quando a plataforma recusa vinculo simbolico (sem privilegio): o controle se declara PULADO."""
    rel = os.path.relpath(target, start=os.path.dirname(link))
    try:
        os.symlink(rel, link, target_is_directory=is_dir)
    except (OSError, NotImplementedError) as exc:
        print(f"selftest: controle de vinculo PULADO (sem privilegio para vinculo simbolico: {exc})")
        return False
    return True


def _symlink_claim_repo(links):
    """Repositorio git temporario: um teste real, um cabecalho que o cita, um alvo fora de include/
    (docs/alvo.txt, com citacao morta) e `links` (link -> (alvo, e_diretorio)). None se o SO recusa vinculo."""
    root = tempfile.mkdtemp(prefix="claim-symlink-selftest-", dir=os.environ.get("TMPDIR") or None)
    files = {
        os.path.join("tests", "CMakeLists.txt"): "add_test(NAME alpha_test COMMAND true)\n",
        os.path.join("tests", "container", "Containerfile"): "",
        os.path.join("tests", "claim_exceptions.txt"): "",
        os.path.join("tests", "x.cpp"): "GLINTFX_TEST(beta_test)\n",
        "TODO.md": "# tabela\n",
        os.path.join("include", "glintfx", "alpha.hpp"): _SYMLINK_CLAIM_HPP,
        os.path.join("include", "glintfx", "sub", "inner.txt"): "x\n",
        os.path.join("docs", "alvo.txt"): _SYMLINK_CLAIM_DEAD,
    }
    for name, text in files.items():
        path = os.path.join(root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    for link, (target, is_dir) in links.items():
        if not _symlink_or_skip(os.path.join(root, target), os.path.join(root, link), is_dir):
            return None
    subprocess.run(["git", "-C", root, "init", "-q"], check=True)
    subprocess.run(["git", "-C", root, "add", "-A"], check=True)
    return root


def _run_claim_check(root):
    completed = subprocess.run(
        [sys.executable, os.path.abspath(__file__), "--check", root],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    return completed.returncode, completed.stdout + completed.stderr


def _selftest_symlink_dir_control():
    link = os.path.join("include", "glintfx", "zz-dlink.hpp")
    root = _symlink_claim_repo({link: (os.path.join("include", "glintfx", "sub"), True)})
    if root is None:
        print("selftest: SYMLINK-DIR PULADO (sem privilegio para vinculo simbolico, declarado)")
        return SELFTEST_SKIPPED if os.name != "posix" else False
    rc, out = _run_claim_check(root)
    ok = (
        rc == 0
        and f"{SCRIPT_NAME}: 1 cabecalho(s) .hpp varrido(s)," in out
        and "1 vinculo(s) simbolico(s) para diretorio fora da varredura (nao e arquivo)" in out
    )
    if not ok:
        print(f"selftest: SYMLINK-DIR FALHOU (vinculo para diretorio deve ser pulado e declarado): rc={rc}\n{out}", file=sys.stderr)
        return False
    print("selftest: SYMLINK-DIR OK (vinculo para diretorio fora da varredura, contado e declarado; aprovado)")
    return True


def _selftest_symlink_file_control():
    link = os.path.join("include", "glintfx", "zz-flink.hpp")
    root = _symlink_claim_repo({link: (os.path.join("docs", "alvo.txt"), False)})
    if root is None:
        print("selftest: SYMLINK-ARQUIVO PULADO (sem privilegio para vinculo simbolico, declarado)")
        return SELFTEST_SKIPPED if os.name != "posix" else False
    rc, out = _run_claim_check(root)
    ok = rc == 1 and "zz-flink.hpp:1:" in out and "nao_existe_test" in out and "vinculo(s) simbolico(s)" not in out
    if not ok:
        print(f"selftest: SYMLINK-ARQUIVO FALHOU (vinculo para arquivo deve continuar lido: citacao morta reprova): rc={rc}\n{out}", file=sys.stderr)
        return False
    print("selftest: SYMLINK-ARQUIVO OK (vinculo para arquivo continua lido: citacao morta reprova pelo vinculo)")
    return True


def selftest_main():
    _selftest_entry_guard_control()
    controls = [
        ("find_claim_terms", _selftest_find_claim_terms()),
        ("extract_comment_blocks", _selftest_extract_comment_blocks()),
        ("uncited_claim_unresolved", _selftest_uncited_claim_unresolved()),
        ("cited_but_unknown_test_unresolved", _selftest_cited_but_unknown_test_unresolved()),
        ("cited_real_test_resolved", _selftest_cited_real_test_resolved()),
        ("common_word_in_prose_unresolved", _selftest_common_word_in_prose_unresolved()),
        ("static_assert_nearby_resolved", _selftest_static_assert_nearby_resolved()),
        ("static_assert_mentioned_without_real_one_unresolved", _selftest_static_assert_mentioned_without_real_one_unresolved()),
        ("by_construction_resolved_and_counted_apart", _selftest_by_construction_resolved_and_counted_apart()),
        ("no_claim_vocabulary_no_blocks_flagged", _selftest_no_claim_vocabulary_no_blocks_flagged()),
        ("exception_pointing_to_concluded_item_rejected", _selftest_exception_pointing_to_concluded_item_rejected()),
        ("exception_pointing_to_open_item_accepted", _selftest_exception_pointing_to_open_item_accepted()),
        ("dead_exception_detected", _selftest_dead_exception_detected()),
        ("matching_exception_resolves_and_is_used", _selftest_matching_exception_resolves_and_is_used()),
        ("second_name_unknown_rejected", _selftest_second_name_unknown_rejected()),
        ("foreach_registered_name_cited", _selftest_foreach_registered_name_cited()),
        ("single_unknown_name_rejected", _selftest_single_unknown_name_rejected()),
        ("unknown_name_beside_real_one_in_other_sentence_rejected", _selftest_unknown_name_beside_real_one_in_other_sentence_rejected()),
        ("repeated_unknown_name_in_block_unknown", _selftest_repeated_unknown_name_in_block_unknown()),
        ("real_name_list_still_cited", _selftest_real_name_list_still_cited()),
        ("wrapped_identifier_still_cited", _selftest_wrapped_identifier_still_cited()),
        ("file_path_in_scope_is_not_a_name", _selftest_file_path_in_scope_is_not_a_name()),
        ("proved_lists_counted_and_names_conferred", _selftest_proved_lists_counted_and_names_conferred()),
        ("empty_scan_yields_zero_blocks", _selftest_empty_scan_yields_zero_blocks()),
        ("measured_scan_on_real_tree", _selftest_measured_scan_on_real_tree()),
        ("pulo_sem_git_declared", _selftest_pulo_sem_git_declared()),
        ("pulo_sem_include_declared", _selftest_pulo_sem_include_declared()),
        ("pulo_sem_inventario_declared", _selftest_pulo_sem_inventario_declared()),
        ("relatorio_pulo", _selftest_relatorio_pulo()),
        ("symlink_dir_control", _selftest_symlink_dir_control()),
        ("symlink_file_control", _selftest_symlink_file_control()),
    ]
    _selftest_report_and_exit(controls)


def main():
    args = sys.argv[1:]
    if args and args[0] == "--selftest":
        selftest_main()
    elif args and args[0] == "--check":
        real_main(args[1:])
    else:
        fail("usage: check_claim_citations.py --check <repo-root>  |  --selftest")


# Set to True by the entry-guard control (_selftest_entry_guard_control) as its
# last action, once every case passes; read by _check_selftest_ran() once main()
# is done. A --selftest that never reached the selftest (a dispatch removed, for
# example) exits 1 instead of 0.
_SELFTEST_RAN = False

_MAIN_BLOCK_EXPECTED = '''\
if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
'''


def _check_selftest_ran(argv):
    """Runs after main(): a --selftest that never reached the selftest must not exit 0."""
    if "--selftest" in argv[1:] and not _SELFTEST_RAN:
        print("check_claim_citations.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)", file=sys.stderr)
        sys.exit(1)


def _selftest_entry_guard_control():
    """Entry-guard control (GUARDA DA ENTRADA), in process only: no child process.
    Checks that the guard fires where it must and stays silent elsewhere, and that
    the __main__ block of this file is exactly the expected one (read with ast).
    On success it sets the sentinel as its last action; it restores it in finally."""
    import ast
    import contextlib
    import io
    import os

    cases = (
        ("não rodou", ["check_claim_citations.py", "--selftest"], False, 1,
         "check_claim_citations.py: FALHOU: --selftest não rodou o selftest (o main não o despachou)\n"),
        ("rodou", ["check_claim_citations.py", "--selftest"], True, None, ""),
        ("sem --selftest", ["check_claim_citations.py"], False, None, ""),
        ("--selftest só no lugar do nome do script", ["--selftest"], False, None, ""),
    )
    saved = globals()["_SELFTEST_RAN"]
    failure = None if saved is False else f"sentinela ligada antes do selftest: {saved!r}"
    try:
        for label, argv, ran, expected_code, expected_err in cases:
            if failure:
                break
            globals()["_SELFTEST_RAN"] = ran
            out, err = io.StringIO(), io.StringIO()
            code = None
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                try:
                    _check_selftest_ran(argv)
                except SystemExit as exc:
                    code = exc.code
            if code != expected_code or out.getvalue() or err.getvalue() != expected_err:
                failure = f"{label}: código {code!r}, err={err.getvalue()!r}"
    finally:
        globals()["_SELFTEST_RAN"] = saved
    if failure is None:
        with open(os.path.abspath(__file__), encoding="utf-8") as source:
            tree = ast.parse(source.read())
        main_test = ast.dump(ast.parse('__name__ == "__main__"', mode="eval").body)
        mains = [node for node in tree.body if isinstance(node, ast.If) and ast.dump(node.test) == main_test]
        expected = ast.dump(ast.parse(_MAIN_BLOCK_EXPECTED).body[0])
        if len(mains) != 1:
            failure = f"blocos __main__ no fonte: {len(mains)}, esperado 1"
        elif ast.dump(mains[0]) != expected:
            failure = "bloco __main__ do fonte difere do esperado (a guarda pode não estar chamada)"
    if failure:
        print(f"selftest: controle GUARDA DA ENTRADA FALHOU ({failure})", file=sys.stderr)
        sys.exit(1)
    globals()["_SELFTEST_RAN"] = True
    print(f"selftest: controle GUARDA DA ENTRADA OK ({len(cases)} casos e bloco __main__ exato)")


if __name__ == "__main__":
    try:
        main()
    except SystemExit as exit_request:
        # sys.exit(0) or sys.exit(None) inside main() must not skip the guard.
        if exit_request.code in (None, 0):
            _check_selftest_ran(sys.argv)
        raise
    _check_selftest_ran(sys.argv)
