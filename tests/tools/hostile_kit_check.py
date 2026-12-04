# SPDX-License-Identifier: AGPL-3.0-or-later
#
# hostile_kit_check.py - IMG-HOSTILE-KIT: verifies the fixture kit committed under
# tests/fixtures/png and tests/fixtures/inflate against its manifests.
#
# This is an independent path, not a re-run of the generator: it parses the chunks
# of every PNG file, checks each CRC, joins the IDAT, inflates them with zlib (used
# here only to decompress, the compression side is never touched), undoes the
# filters of PNG 3 section 9 and unpacks the bit depths of section 7.2, and compares
# the result with the source samples written in the .inc. Inflate fixtures marked as
# valid are decompressed again and compared with the expected output. Refused
# (hostile) inflate fixtures are NOT asked again to zlib: the verdict written by the
# generator, with the zlib version, is what counts.
#
# Usage:
#   hostile_kit_check.py <raiz-do-repositorio>
#   hostile_kit_check.py --selftest
#
# Exit code: 0 when every family passes, 1 otherwise, 2 on bad usage.

import hashlib
import os
import re
import shutil
import struct
import sys
import tempfile
import zlib

PNG_INC = os.path.join("tests", "fixtures", "png", "png_fixtures.inc")
PNG_MANIFEST = os.path.join("tests", "fixtures", "png", "manifest.txt")
INFLATE_INC = os.path.join("tests", "fixtures", "inflate", "inflate_fixtures.inc")
INFLATE_MANIFEST = os.path.join("tests", "fixtures", "inflate", "manifest.txt")

# channels per colour type (PNG 3 section 11.2.2)
# PNG 3 section 5.2: the eight signature bytes (format constant, not a checkout property)
PNG_SIGNATURE = b"\x89PNG\x0d\x0a\x1a\x0a"

CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
# allowed bit depths per colour type (PNG 3 section 11.2.1)
DEPTHS = {0: (1, 2, 4, 8, 16), 2: (8, 16), 3: (1, 2, 4, 8), 4: (8, 16), 6: (8, 16)}

ARRAY_RE = re.compile(r"inline constexpr std::uint(8|16)_t (\w+)\[\] = \{([^}]*)\};")
PNG_LIST_RE = re.compile(r"inline constexpr png_hostile_fixture k_png_fixtures\[\] = \{([^}]*)\};")
INFLATE_LIST_RE = re.compile(r"inline constexpr inflate_hostile_fixture k_inflate_fixtures\[\] = \{([^}]*)\};")
PNG_REC_RE = re.compile(
    r'inline constexpr png_hostile_fixture (\w+) = \{ "([^"]*)", (\w+), (\d+), (\d+), (\d+), (\d+), '
    r"(\w+), (\w+|\{\}), (\w+|\{\}) \};"
)
INFLATE_REC_RE = re.compile(
    r'inline constexpr inflate_hostile_fixture (\w+) = \{ "([^"]*)", (\w+), (true|false), (true|false), '
    r"(\w+|\{\}) \};"
)


class KitError(Exception):
    """A check that failed for one fixture; the message names the reason."""


def _sha256(data):
    return hashlib.sha256(data).hexdigest()


def _read(path):
    # universal newlines: the same text is read whatever the line ending of the checkout
    with open(path, encoding="utf-8", newline=None) as handle:
        return handle.read()


def _read_bytes(path):
    with open(path, "rb") as handle:
        return handle.read()


def _parse_arrays(text):
    arrays = {}
    for match in ARRAY_RE.finditer(text):
        values = []
        for token in match.group(3).split(","):
            token = token.strip()
            if token:
                values.append(int(token, 16) if token.lower().startswith("0x") else int(token))
        arrays[match.group(2)] = values
    return arrays


def _array_values(arrays, name):
    # "{}" in a record means an empty span (no palette, no tRNS, no expected output)
    if name == "{}":
        return []
    if name not in arrays:
        raise KitError("array '%s' referenced by a record is not declared in the .inc" % name)
    return arrays[name]


def _parse_manifest(text):
    rows = []
    zlib_version = None
    for raw in text.split("\n"):
        line = raw.strip("\r")
        if not line or line.startswith("#"):
            continue
        fields = line.split("\t")
        if fields[0] == "zlib_runtime":
            if len(fields) != 2 or not fields[1]:
                raise KitError("manifest: zlib_runtime line malformed")
            zlib_version = fields[1]
            continue
        rows.append(fields)
    return zlib_version, rows


def _canonical_source(width, height, ct, bd, samples, palette, trns):
    # the digest of the source samples, written as bytes in a fixed layout (PNG side)
    parts = [
        struct.pack(">IIBB", width, height, ct, bd),
        struct.pack(">%dH" % len(samples), *samples),
        struct.pack(">I", len(palette)),
        bytes(palette),
        struct.pack(">I", len(trns)),
        struct.pack(">%dH" % len(trns), *trns),
    ]
    return _sha256(b"".join(parts))


def _unfilter(data, width, height, ct, bd):
    channels = CHANNELS[ct]
    bpp = max(1, channels * bd // 8)
    stride = (width * channels * bd + 7) // 8
    if len(data) != height * (stride + 1):
        raise KitError("decoded length %d != %d (rows of %d bytes plus filter byte)"
                       % (len(data), height * (stride + 1), stride))
    rows = []
    prev = bytearray(stride)
    pos = 0
    for _ in range(height):
        kind = data[pos]
        line = bytearray(data[pos + 1:pos + 1 + stride])
        pos += stride + 1
        for i in range(stride):
            left = line[i - bpp] if i >= bpp else 0
            up = prev[i]
            upleft = prev[i - bpp] if i >= bpp else 0
            if kind == 0:
                value = line[i]
            elif kind == 1:
                value = line[i] + left
            elif kind == 2:
                value = line[i] + up
            elif kind == 3:
                value = line[i] + ((left + up) >> 1)
            elif kind == 4:
                estimate = left + up - upleft
                d_left, d_up, d_upleft = abs(estimate - left), abs(estimate - up), abs(estimate - upleft)
                if d_left <= d_up and d_left <= d_upleft:
                    predictor = left
                elif d_up <= d_upleft:
                    predictor = up
                else:
                    predictor = upleft
                value = line[i] + predictor
            else:
                raise KitError("filter type %d is not in 0..4" % kind)
            line[i] = value & 0xFF
        rows.append(bytes(line))
        prev = line
    return rows


def _unpack(rows, width, ct, bd):
    channels = CHANNELS[ct]
    samples = []
    for row in rows:
        count = width * channels
        for k in range(count):
            if bd == 16:
                samples.append(struct.unpack(">H", row[2 * k:2 * k + 2])[0])
            elif bd == 8:
                samples.append(row[k])
            else:
                bit = k * bd
                shift = 8 - bd - (bit % 8)
                samples.append((row[bit // 8] >> shift) & ((1 << bd) - 1))
    return samples


def _decode_png(file_bytes):
    if file_bytes[:8] != PNG_SIGNATURE:
        raise KitError("PNG signature is wrong")
    pos = 8
    ihdr = None
    plte = None
    trns = None
    idat = []
    saw_end = False
    while pos < len(file_bytes):
        if pos + 12 > len(file_bytes):
            raise KitError("truncated chunk header at byte %d" % pos)
        length = struct.unpack(">I", file_bytes[pos:pos + 4])[0]
        if pos + 12 + length > len(file_bytes):
            raise KitError("chunk at byte %d runs past the end of the file" % pos)
        ctype = file_bytes[pos + 4:pos + 8]
        data = file_bytes[pos + 8:pos + 8 + length]
        crc = struct.unpack(">I", file_bytes[pos + 8 + length:pos + 12 + length])[0]
        if zlib.crc32(ctype + data) & 0xFFFFFFFF != crc:
            raise KitError("CRC of chunk %s is wrong" % ctype.decode("ascii", "replace"))
        if ctype == b"IHDR":
            ihdr = data
        elif ctype == b"PLTE":
            plte = data
        elif ctype == b"tRNS":
            trns = data
        elif ctype == b"IDAT":
            idat.append(data)
        elif ctype == b"IEND":
            saw_end = True
        pos += 12 + length
    if ihdr is None or len(ihdr) != 13 or not idat or not saw_end:
        raise KitError("missing IHDR, IDAT or IEND")
    width, height, bd, ct, comp, filt, interlace = struct.unpack(">IIBBBBB", ihdr)
    if ct not in DEPTHS or bd not in DEPTHS[ct]:
        raise KitError("colour type %d with depth %d is not allowed" % (ct, bd))
    if comp != 0 or filt != 0 or interlace != 0:
        raise KitError("compression, filter or interlace method is not 0")
    if width == 0 or height == 0:
        raise KitError("zero dimension")
    if ct == 3 and (plte is None or len(plte) % 3 != 0 or not plte):
        raise KitError("palette type without a valid PLTE")
    if ct in (4, 6) and trns is not None:
        raise KitError("tRNS is not allowed with an alpha colour type")
    try:
        raw = zlib.decompress(b"".join(idat))
    except zlib.error as exc:
        raise KitError("IDAT does not inflate: %s" % exc)
    rows = _unfilter(raw, width, height, ct, bd)
    samples = _unpack(rows, width, ct, bd)
    trns_values = []
    if trns is not None:
        if ct == 3:
            trns_values = list(trns)
        elif ct == 0:
            trns_values = [struct.unpack(">H", trns[:2])[0]]
        elif ct == 2:
            trns_values = list(struct.unpack(">HHH", trns[:6]))
    return {
        "width": width, "height": height, "ct": ct, "bd": bd,
        "samples": samples, "palette": list(plte) if plte else [], "trns": trns_values,
    }


def _verify_png(root, lines):
    failures = []
    inc_path = os.path.join(root, PNG_INC)
    man_path = os.path.join(root, PNG_MANIFEST)
    text = _read(inc_path)
    arrays = _parse_arrays(text)
    records = {m.group(1): m.groups() for m in PNG_REC_RE.finditer(text)}
    list_match = PNG_LIST_RE.search(text)
    order = [n.strip() for n in list_match.group(1).split(",") if n.strip()] if list_match else []
    zlib_version, rows = _parse_manifest(_read(man_path))
    if not zlib_version:
        failures.append("manifest: zlib_runtime version missing")
    png_rows = {}
    for fields in rows:
        if fields[0] != "png":
            failures.append("manifest: row of another family in png manifest: %s" % fields[0])
            continue
        if len(fields) != 5:
            failures.append("manifest: png row without 5 fields: %r" % fields[1:3])
            continue
        png_rows[fields[2]] = fields
    encontrados = len(order)
    if encontrados == 0:
        failures.append("piso GL-40: zero png entries in the .inc")
    if len(rows) != encontrados:
        failures.append("count: manifest has %d rows, .inc has %d entries" % (len(rows), encontrados))
    analisados = 0
    falharam = 0
    for name in order:
        analisados += 1
        bad = []
        try:
            if name not in records:
                raise KitError("record %s listed in k_png_fixtures is not declared" % name)
            _, rec_name, file_arr, width, height, ct, bd, samp_arr, pal_arr, trns_arr = records[name]
            file_bytes = bytes(_array_values(arrays, file_arr))
            samples = _array_values(arrays, samp_arr)
            palette = _array_values(arrays, pal_arr)
            trns = _array_values(arrays, trns_arr)
            row = png_rows.get(rec_name)
            if row is None:
                raise KitError("no manifest row for %s" % rec_name)
            if row[3] != _sha256(file_bytes):
                bad.append("file sha256 differs from the manifest")
            if row[4] != _canonical_source(int(width), int(height), int(ct), int(bd),
                                           samples, palette, trns):
                bad.append("source digest differs from the manifest")
            decoded = _decode_png(file_bytes)
            if (decoded["width"], decoded["height"], decoded["ct"], decoded["bd"]) != (
                    int(width), int(height), int(ct), int(bd)):
                bad.append("IHDR differs from the record")
            if decoded["samples"] != samples:
                bad.append("decoded samples differ from the .inc samples")
            if decoded["palette"] != palette:
                bad.append("PLTE differs from the .inc palette")
            if decoded["trns"] != trns:
                bad.append("tRNS differs from the .inc tRNS")
        except KitError as exc:
            bad.append(str(exc))
        if bad:
            falharam += 1
            failures.append("png %s: %s" % (name, "; ".join(bad)))
    lines.append("png: encontrados=%d analisados=%d falharam=%d" % (encontrados, analisados, falharam))
    return failures


def _verify_inflate(root, lines):
    failures = []
    text = _read(os.path.join(root, INFLATE_INC))
    arrays = _parse_arrays(text)
    records = {m.group(1): m.groups() for m in INFLATE_REC_RE.finditer(text)}
    list_match = INFLATE_LIST_RE.search(text)
    order = [n.strip() for n in list_match.group(1).split(",") if n.strip()] if list_match else []
    zlib_version, rows = _parse_manifest(_read(os.path.join(root, INFLATE_MANIFEST)))
    if not zlib_version:
        failures.append("manifest: zlib_runtime version missing")
    inf_rows = {}
    for fields in rows:
        if fields[0] != "inflate":
            failures.append("manifest: row of another family in inflate manifest: %s" % fields[0])
            continue
        if len(fields) != 9:
            failures.append("manifest: inflate row without 9 fields: %r" % fields[1:3])
            continue
        inf_rows[fields[2]] = fields
    encontrados = len(order)
    if encontrados == 0:
        failures.append("piso GL-40: zero inflate entries in the .inc")
    if len(rows) != encontrados:
        failures.append("count: manifest has %d rows, .inc has %d entries" % (len(rows), encontrados))
    analisados = 0
    falharam = 0
    for name in order:
        analisados += 1
        bad = []
        try:
            if name not in records:
                raise KitError("record %s listed in k_inflate_fixtures is not declared" % name)
            _, rec_name, stream_arr, wrapped, accepted, expected_arr = records[name]
            stream = bytes(_array_values(arrays, stream_arr))
            expected = bytes(_array_values(arrays, expected_arr))
            is_zlib = wrapped == "true"
            is_accepted = accepted == "true"
            row = inf_rows.get(rec_name)
            if row is None:
                raise KitError("no manifest row for %s" % rec_name)
            # row: inflate, index, name, wrapper, stream sha, verdict, detail, rule, expected sha
            if row[3] != ("zlib" if is_zlib else "raw"):
                bad.append("wrapper in the manifest differs from the .inc")
            if row[4] != _sha256(stream):
                bad.append("stream sha256 differs from the manifest")
            verdict = row[5]
            rule = row[7]
            if not rule:
                bad.append("rule is empty")
            if rule.startswith("valido"):
                if verdict != "ok":
                    bad.append("valid fixture refused by the oracle (generator bug): %s" % verdict)
            elif not rule.startswith("hostil"):
                bad.append("rule must start with 'valido' or 'hostil'")
            if is_accepted != (verdict == "ok"):
                bad.append("accepted flag differs from the oracle verdict")
            if is_accepted:
                if row[8] != _sha256(expected):
                    bad.append("expected sha256 differs from the manifest")
            if is_accepted and rule.startswith("valido"):
                # only VALID streams are inflated again here; hostile ones keep the recorded
                # verdict, because zlib and zlib-ng may disagree on malformed input
                obj = zlib.decompressobj(15 if is_zlib else -15)
                try:
                    out = obj.decompress(stream) + obj.flush()
                except zlib.error as exc:
                    bad.append("local zlib refuses an accepted stream: %s" % exc)
                else:
                    if not obj.eof or obj.unused_data:
                        bad.append("local zlib: stream does not end cleanly")
                    if out != expected:
                        bad.append("local zlib output differs from the expected output")
        except KitError as exc:
            bad.append(str(exc))
        if bad:
            falharam += 1
            failures.append("inflate %s: %s" % (name, "; ".join(bad)))
    lines.append("inflate: encontrados=%d analisados=%d falharam=%d" % (encontrados, analisados, falharam))
    return failures


def verify(root):
    lines = []
    failures = []
    failures += _verify_png(root, lines)
    failures += _verify_inflate(root, lines)
    return failures, lines


# ---------------------------------------------------------------- selftest
# The kit below is written by hand: its bytes and digests are literals, computed once
# from the stored-block and chunk layout described in PNG 3 section 5 and RFC 1950/1951.
# It does not import the generator and does not read the tree (it must run from the
# committed blob, before the real fixtures exist).

_P0_FILE = (
    "0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, "
    "0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x08, 0x00, 0x00, 0x00, 0x00, 0xd1, 0x49, 0x20, "
    "0x56, 0x00, 0x00, 0x00, 0x0e, 0x49, 0x44, 0x41, 0x54, 0x78, 0x01, 0x01, 0x03, 0x00, 0xfc, 0xff, "
    "0x00, 0x00, 0xff, 0x01, 0x02, 0x01, 0x00, 0xb7, 0x01, 0x2e, 0xf7, 0x00, 0x00, 0x00, 0x00, 0x49, "
    "0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82"
)
_P0_FILE_SHA = "b0464bcfa8627351c496358610ccdef56533ecb29bc0d058863cac5fbe129e09"
_P0_SOURCE_SHA = "831192edc43179b767c76fffe719e6ab522a810e693e2c73051085a72065c4c7"
_P1_FILE = (
    "0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, "
    "0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x10, 0x00, 0x00, 0x00, 0x00, 0x6a, 0xee, 0x47, "
    "0x16, 0x00, 0x00, 0x00, 0x0e, 0x49, 0x44, 0x41, 0x54, 0x78, 0x01, 0x01, 0x03, 0x00, 0xfc, 0xff, "
    "0x00, 0x12, 0x34, 0x00, 0x5b, 0x00, 0x47, 0x4d, 0xa8, 0xc3, 0x85, 0x00, 0x00, 0x00, 0x00, 0x49, "
    "0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82"
)
_P0_TAMPERED_SHA = "159eed0b4fca811a35d0895133d8096a5d7614f099be542124bbd53c1461701d"
_P1_FILE_SHA = "d718965824b2a6e6c1b1f0b50ea7d18bba25c1e8fb8aace46fe25b4ba6919859"
_P1_SOURCE_SHA = "6667a74453789fbbb7658eff5fb51bac6bf98b5d01da3bcdc56b3fa15b788a97"
_I0_STREAM = "0x01, 0x00, 0x00, 0xff, 0xff"
_I0_STREAM_SHA = "f067985d352d2da6dfaef4844a66d06c5371ecbd9530a4d195ac599fef8b3427"
_I1_STREAM = "0x07"
_I1_STREAM_SHA = "ca358758f6d27e6cf45272937977a748fd88391db679ceda7dc7bf1f005ee879"
_ZLIB_VERSION = "1.3.1.zlib-ng"
_EMPTY_SHA = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"


def _kit_files():
    header = "// SPDX-License-Identifier: AGPL-3.0-or-later\n"
    png_inc = (
        header
        + "inline constexpr std::uint8_t png_000_file[] = { " + _P0_FILE + " };\n"
        + "inline constexpr std::uint16_t png_000_samples[] = { 0x0000, 0x00ff };\n"
        + "inline constexpr png_hostile_fixture png_000 = { \"p0\", png_000_file, 2, 1, 0, 8, "
        + "png_000_samples, {}, {} };\n"
        + "inline constexpr std::uint8_t png_001_file[] = { " + _P1_FILE + " };\n"
        + "inline constexpr std::uint16_t png_001_samples[] = { 0x1234 };\n"
        + "inline constexpr png_hostile_fixture png_001 = { \"p1\", png_001_file, 1, 1, 0, 16, "
        + "png_001_samples, {}, {} };\n"
        + "inline constexpr png_hostile_fixture k_png_fixtures[] = { png_000, png_001 };\n"
    )
    png_manifest = (
        "# SPDX-License-Identifier: AGPL-3.0-or-later\n"
        "zlib_runtime\t" + _ZLIB_VERSION + "\n"
        "png\t0\tp0\t" + _P0_FILE_SHA + "\t" + _P0_SOURCE_SHA + "\n"
        "png\t1\tp1\t" + _P1_FILE_SHA + "\t" + _P1_SOURCE_SHA + "\n"
    )
    inflate_inc = (
        header
        + "inline constexpr std::uint8_t inflate_000_stream[] = { " + _I0_STREAM + " };\n"
        + "inline constexpr inflate_hostile_fixture inflate_000 = { \"i0\", inflate_000_stream, false, true, "
        + "{} };\n"
        + "inline constexpr std::uint8_t inflate_001_stream[] = { " + _I1_STREAM + " };\n"
        + "inline constexpr inflate_hostile_fixture inflate_001 = { \"i1\", inflate_001_stream, false, false, "
        + "{} };\n"
        + "inline constexpr inflate_hostile_fixture k_inflate_fixtures[] = { inflate_000, inflate_001 };\n"
    )
    inflate_manifest = (
        "# SPDX-License-Identifier: AGPL-3.0-or-later\n"
        "zlib_runtime\t" + _ZLIB_VERSION + "\n"
        "inflate\t0\ti0\traw\t" + _I0_STREAM_SHA + "\tok\tlen=0\tvalido: bloco armazenado de comprimento 0\t" + _EMPTY_SHA + "\n"
        "inflate\t1\ti1\traw\t" + _I1_STREAM_SHA + "\terror\ttipo de bloco 11\thostil: RFC 1951 3.2.3, BTYPE 11\t-\n"
    )
    return {
        PNG_INC: png_inc, PNG_MANIFEST: png_manifest,
        INFLATE_INC: inflate_inc, INFLATE_MANIFEST: inflate_manifest,
    }


def _write_kit(root, files):
    for rel, text in files.items():
        path = os.path.join(root, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(text)


def _run_case(base, name, expect_ok, mutate=None, crlf=False, expect_count=None):
    root = tempfile.mkdtemp(prefix="hostile_kit_selftest_", dir=base)
    try:
        files = _kit_files()
        if mutate is not None:
            files = mutate(files)
        if crlf:
            # environment fact: a Windows checkout turns every LF into a CRLF pair (measured on the
            # Windows job; see the fase entry in .gitattributes). The verdict must not change.
            files = {k: v.replace("\n", "\r\n") for k, v in files.items()}
        _write_kit(root, files)
        failures, lines = verify(root)
        passed = not failures
        if expect_count is not None:
            counts_ok = all(expect_count in line for line in lines)
        else:
            counts_ok = True
        result = passed == expect_ok and counts_ok
        return result, name, failures, lines
    finally:
        shutil.rmtree(root, ignore_errors=True)


def selftest():
    base = tempfile.mkdtemp(prefix="hostile_kit_selftest_base_")
    results = []
    try:
        def lie_source(files):
            files[PNG_MANIFEST] = files[PNG_MANIFEST].replace(_P0_SOURCE_SHA, "0" * 64)
            return files

        def bad_sample(files):
            # the .inc says 254 where the file decodes to 255; the manifest carries the digest of the
            # tampered samples too, so only the independent decode can catch this control
            files[PNG_INC] = files[PNG_INC].replace("0x0000, 0x00ff", "0x0000, 0x00fe")
            files[PNG_MANIFEST] = files[PNG_MANIFEST].replace(_P0_SOURCE_SHA, _P0_TAMPERED_SHA)
            return files

        def bad_file_sha(files):
            files[PNG_MANIFEST] = files[PNG_MANIFEST].replace(_P1_FILE_SHA, "1" * 64)
            return files

        def short_manifest(files):
            files[INFLATE_MANIFEST] = "\n".join(files[INFLATE_MANIFEST].split("\n")[:-2]) + "\n"
            return files

        def empty_family(files):
            files[PNG_INC] = files[PNG_INC].split("inline constexpr png_hostile_fixture k_png_fixtures")[0] \
                + "inline constexpr png_hostile_fixture k_png_fixtures[] = {};\n"
            files[PNG_MANIFEST] = "zlib_runtime\t" + _ZLIB_VERSION + "\n"
            return files

        results.append(_run_case(base, "positivo: o kit minimo passa", True, expect_count="analisados=2"))
        results.append(_run_case(base, "manifesto que mente no resumo do pixel de origem", False, lie_source))
        results.append(_run_case(base, "amostra do .inc que nao bate com a decodificacao", False, bad_sample))
        results.append(_run_case(base, "sha256 dos bytes errado no manifesto", False, bad_file_sha))
        results.append(_run_case(base, "contagem do .inc diferente do manifesto", False, short_manifest))
        results.append(_run_case(base, "familia vazia (piso GL-40)", False, empty_family))
        results.append(_run_case(base, "o mesmo kit com fim de linha trocado em todo arquivo passa", True, crlf=True,
                                 expect_count="analisados=2"))
    finally:
        shutil.rmtree(base, ignore_errors=True)
    bad = [(name, failures) for ok, name, failures, _ in results if not ok]
    for ok, name, failures, lines in results:
        print("%s: %s" % ("ok" if ok else "FALHOU", name))
        for line in lines:
            print("    " + line)
        for failure in failures[:3]:
            print("    motivo: " + failure)
    if bad:
        print("hostile_kit_check --selftest: FALHOU (%d de %d casos)" % (len(bad), len(results)))
        return 1
    print("hostile_kit_check --selftest: OK (%d casos)" % len(results))
    return 0


def main(argv):
    if len(argv) == 2 and argv[1] == "--selftest":
        return selftest()
    if len(argv) != 2:
        print("uso: hostile_kit_check.py <raiz> | --selftest", file=sys.stderr)
        return 2
    failures, lines = verify(argv[1])
    for line in lines:
        print(line)
    for failure in failures:
        print("FALHA: " + failure)
    verdict = "OK" if not failures else "FALHOU"
    print("hostile_kit_check: %s" % verdict)
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
