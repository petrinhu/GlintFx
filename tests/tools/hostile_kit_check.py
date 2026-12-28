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


def verify(root, exceptions=None):
    lines = []
    failures = []
    failures += _verify_png(root, lines)
    failures += _verify_inflate(root, lines)
    failures += _verify_decode(root, lines, ZLIB_EXCEPTIONS if exceptions is None else exceptions)
    failures += _verify_digests(root, lines)
    return failures, lines


# ------------------------------------------------------------ decode family
# IMG-PNG commit 1: the checks of tests/fixtures/png_decode/. Independent of the generator:
# this module never imports it. The walk below is the first-refusal rule of the chunk walk
# (PNG 3 section 5 and 11.2), written here from the audit's Apendice B; the expansion to rgba8
# is written again from PNG 3 section 13.12.

DEC_INC_PATH = os.path.join("tests", "fixtures", "png_decode", "png_decode_fixtures.inc")
DEC_MANIFEST_PATH = os.path.join("tests", "fixtures", "png_decode", "manifest.txt")
DEC_REC_RE = re.compile(r"inline constexpr png_decode_fixture (\w+) = \{ (.*) \};")
LEGACY_TABLE_RE = re.compile(r"inline constexpr png_legacy_digest k_png_legacy_digests\[\] = \{(.*?)\n\};", re.S)
LEGACY_ENTRY_RE = re.compile(r'\{ "([^"]+)", 0x([0-9a-f]{16})ull \}')
# D-WP1-0121: the zlib verdict agrees with the decoder by default; these two fixtures are the only
# exceptions, each with the reason. A listed fixture that stops diverging in this way fails.
ZLIB_EXCEPTIONS = {
    # D-WP1-0073: zlib accepts length symbol 284 with 31 extra bits; the library refuses it
    "hostil-284-com-extra-31": ("internal:length_symbol_undefined", "ok"),
    # D-WP1-0121: without verify_checksums the library accepts a bad Adler-32; zlib always checks it
    "adler-errado-sem-pedir": ("ok", "error"),
}
DEC_LIST_RE = re.compile(r"inline constexpr png_decode_fixture k_png_decode_fixtures\[\] = \{([^}]*)\};")
FNV_OFFSET = 0xCBF29CE484222325
FNV_PRIME = 0x100000001B3
MASK64 = (1 << 64) - 1
INT31_MAX = 2147483647
ALLOWED_DEPTHS = DEPTHS
WALK_CODES = tuple("parse_failure:" + f for f in (
    "signature", "chunk_length", "chunk_type", "chunk_crc", "chunk_order", "ihdr", "width", "height",
    "color_type", "bit_depth", "compression_method", "filter_method", "interlace_method", "plte",
    "iend", "image_data_missing", "iend_missing")) + ("limit_exceeded:", "unsupported:critical_chunk")


def _fnv1a64(data):
    value = FNV_OFFSET
    for byte in data:
        value = ((value ^ byte) * FNV_PRIME) & MASK64
    return value


def _limits(options):
    if options == "default":
        return 1 << 24, 1 << 28
    if options == "max_2_31_1":
        return INT31_MAX, 1 << 64
    raise KitError("unknown limit options '%s'" % options)


def _ihdr_refusal(body, pos, side, pixels):
    if len(body) != 13:
        return ("parse_failure:ihdr", pos)
    width, height, depth, ct, comp, filt, interlace = struct.unpack(">IIBBBBB", body)
    if width == 0 or width > INT31_MAX:
        return ("parse_failure:width", pos)
    if height == 0 or height > INT31_MAX:
        return ("parse_failure:height", pos)
    if ct not in DEPTHS:
        return ("parse_failure:color_type", pos)
    if depth not in DEPTHS[ct]:
        return ("parse_failure:bit_depth", pos)
    if comp != 0:
        return ("parse_failure:compression_method", pos)
    if filt != 0:
        return ("parse_failure:filter_method", pos)
    if interlace not in (0, 1):
        return ("parse_failure:interlace_method", pos)
    if width > side:
        return ("limit_exceeded:width", pos)
    if height > side:
        return ("limit_exceeded:height", pos)
    if width * height > pixels:
        return ("limit_exceeded:pixels", pos)
    return None


def _first_walk_refusal(data, verify, options):
    """(refusal, offset) of the first refusal of the chunk walk, or None when the walk reaches IEND."""
    if len(data) < 8 or data[:8] != PNG_SIGNATURE:
        return ("parse_failure:signature", 0)
    side, pixels = _limits(options)
    pos = 8
    ihdr = None
    seen_idat = False
    seen_plte = False
    while True:
        if pos == len(data):
            return ("parse_failure:iend_missing", pos)
        if pos + 8 > len(data):
            return ("parse_failure:chunk_length", pos)
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        if length > INT31_MAX or pos + 12 + length > len(data):
            return ("parse_failure:chunk_length", pos)
        ctype = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        if any(not (65 <= b <= 90 or 97 <= b <= 122) for b in ctype):
            return ("parse_failure:chunk_type", pos)
        crc = struct.unpack(">I", data[pos + 8 + length:pos + 12 + length])[0]
        if verify and (zlib.crc32(ctype + body) & 0xFFFFFFFF) != crc:
            return ("parse_failure:chunk_crc", pos)
        if not (ctype[0] & 0x20) and ctype not in (b"IHDR", b"PLTE", b"IDAT", b"IEND"):
            return ("unsupported:critical_chunk", pos)
        if ctype == b"IHDR":
            if pos != 8:
                return ("parse_failure:chunk_order", pos)
            refusal = _ihdr_refusal(body, pos, side, pixels)
            if refusal is not None:
                return refusal
            ihdr = struct.unpack(">IIBBBBB", body)
        elif ihdr is None:
            return ("parse_failure:chunk_order", pos)
        elif ctype == b"PLTE":
            if seen_idat:
                return ("parse_failure:chunk_order", pos)
            if ihdr[3] in (0, 4) or not body or len(body) % 3 or len(body) > 768 \
                    or len(body) // 3 > (1 << ihdr[2]):
                return ("parse_failure:plte", pos)
            seen_plte = True
        elif ctype == b"IDAT":
            if not seen_idat and ihdr[3] == 3 and not seen_plte:
                return ("parse_failure:plte", pos)
            seen_idat = True
        elif ctype == b"IEND":
            if body:
                return ("parse_failure:iend", pos)
            if not seen_idat:
                return ("parse_failure:image_data_missing", pos)
            return None
        pos += 12 + length


def _chunk_list(data):
    out = []
    pos = 8
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        out.append((data[pos + 4:pos + 8], data[pos + 8:pos + 8 + length]))
        pos += 12 + length
    return out


def _inflate_declared(idat, verify):
    # the walk does not decide what the stream is: here the zlib envelope is opened by hand
    # (raw deflate after the 2-byte header), the output is taken up to the last row, and the
    # Adler-32 is compared only when the record asks for it
    if len(idat) < 2:
        raise KitError("IDAT shorter than the zlib header")
    obj = zlib.decompressobj(-15)
    out = obj.decompress(idat[2:]) + obj.flush()
    if not obj.eof:
        raise KitError("image data ends before the stream does")
    if verify:
        tail = obj.unused_data
        if len(tail) < 4 or struct.unpack(">I", tail[:4])[0] != zlib.adler32(out) & 0xFFFFFFFF:
            raise KitError("Adler-32 does not match")
    return out


def _rgba8_checker(width, height, ct, depth, samples, palette, trns):
    channels = CHANNELS[ct]
    maxv = (1 << depth) - 1
    keys = [k & maxv for k in trns] if trns else None

    def up(value):
        if depth == 16:
            return (value * 510 + 65535) // 131070   # floor(v * 255 / 65535 + 0.5) in integers
        return value * 255 // maxv if depth < 8 else value

    out = bytearray()
    for p in range(width * height):
        s = samples[p * channels:(p + 1) * channels]
        if ct == 3:
            i = s[0]
            alpha = trns[i] if i < len(trns) else 255
            out += bytes([palette[3 * i], palette[3 * i + 1], palette[3 * i + 2], alpha])
            continue
        if ct in (0, 4):
            rgb = [up(s[0])] * 3
        else:
            rgb = [up(v) for v in s[:3]]
        if ct in (4, 6):
            alpha = up(s[-1])
        elif keys is not None:
            alpha = 0 if [v & maxv for v in s] == keys else 255
        else:
            alpha = 255
        out += bytes(rgb + [alpha])
    return bytes(out)


def _decode_declared_values(file_bytes, verify):
    chunks = _chunk_list(file_bytes)
    ihdr = next(body for ctype, body in chunks if ctype == b"IHDR")
    width, height, depth, ct, _, _, _ = struct.unpack(">IIBBBBB", ihdr)
    plte = next((body for ctype, body in chunks if ctype == b"PLTE"), b"")
    trns_chunk = next((body for ctype, body in chunks if ctype == b"tRNS"), None)
    idat = b"".join(body for ctype, body in chunks if ctype == b"IDAT")
    raw = _inflate_declared(idat, verify)
    stride = (width * CHANNELS[ct] * depth + 7) // 8
    needed = height * (stride + 1)
    if len(raw) < needed:
        raise KitError("image data short of the last row")
    raw = raw[:needed]
    rows = _unfilter(raw, width, height, ct, depth)
    samples = _unpack(rows, width, ct, depth)
    trns = []
    if trns_chunk is not None and ct == 3:
        trns = list(trns_chunk)
    elif trns_chunk is not None and ct == 0:
        trns = [struct.unpack(">H", trns_chunk[:2])[0]]
    elif trns_chunk is not None and ct == 2:
        trns = list(struct.unpack(">HHH", trns_chunk[:6]))
    return {"width": width, "height": height, "ct": ct, "bd": depth, "samples": samples,
            "palette": list(plte), "trns": trns, "raw": raw}


def _zlib_concordance(rec_name, refusal, verdict, exceptions):
    if verdict == "-":
        return []
    base = verdict.split(" ")[0]
    if rec_name in exceptions:
        want_refusal, want_base = exceptions[rec_name]
        if (refusal, base) != (want_refusal, want_base):
            return ["exception %s does not hold: refusal %s, zlib %s" % (rec_name, refusal, base)]
        return []
    if refusal.startswith("internal:") or refusal == "parse_failure:zlib_checksum":
        if base in ("error", "incomplete"):
            return []
        return ["zlib verdict %s diverges: refusal %s expects error or incomplete" % (verdict, refusal)]
    if base == "ok":
        return []
    return ["zlib verdict %s diverges: refusal %s expects ok" % (verdict, refusal)]


def _verify_decode(root, lines, exceptions):
    failures = []
    seen = set()
    text = _read(os.path.join(root, DEC_INC_PATH))
    arrays = _parse_arrays(text)
    records = {}
    for match in DEC_REC_RE.finditer(text):
        tokens = [t.strip() for t in match.group(2).split(",")]
        records[match.group(1)] = tokens
    list_match = DEC_LIST_RE.search(text)
    order = [n.strip() for n in list_match.group(1).split(",") if n.strip()] if list_match else []
    zlib_version, rows = _parse_manifest(_read(os.path.join(root, DEC_MANIFEST_PATH)))
    if not zlib_version:
        failures.append("decode manifest: zlib_runtime version missing")
    dec_rows = {}
    for fields in rows:
        if fields[0] == "decode":
            if len(fields) != 13:
                failures.append("decode manifest: row without 13 fields: %r" % fields[1:3])
                continue
            dec_rows[fields[2]] = fields
    encontrados = len(order)
    if encontrados == 0:
        failures.append("piso GL-40: zero decode entries in the .inc")
    if len(dec_rows) != encontrados:
        failures.append("count: decode manifest has %d rows, .inc has %d" % (len(dec_rows), encontrados))
    analisados = 0
    falharam = 0
    for name in order:
        analisados += 1
        bad = []
        try:
            if name not in records:
                raise KitError("record %s listed in k_png_decode_fixtures is not declared" % name)
            tokens = records[name]
            if len(tokens) != 17:
                raise KitError("record %s has %d fields, not 17" % (name, len(tokens)))
            rec_name = tokens[0].strip('"')
            seen.add(rec_name)
            row = dec_rows.get(rec_name)
            if row is None:
                raise KitError("no decode manifest row for %s" % rec_name)
            file_bytes = bytes(_array_values(arrays, tokens[1]))
            width, height, ct, depth = (int(tokens[i]) for i in (2, 3, 4, 5))
            samples = _array_values(arrays, tokens[6])
            palette = _array_values(arrays, tokens[7])
            trns = _array_values(arrays, tokens[8])
            digest = "%016x" % int(tokens[9][2:-3], 16) if tokens[9] != "0ull" else "-"
            group, refusal, offset = tokens[10].strip('"'), tokens[11].strip('"'), int(tokens[12])
            verify = tokens[13] == "true"
            options, label, zlib_verdict = (t.strip('"') for t in tokens[14:17])
            if row[3] != group or row[6] != digest or row[7] != refusal or int(row[8]) != offset \
                    or row[9] != ("verify" if verify else "no_verify") or row[10] != options \
                    or row[11] != label or row[12] != zlib_verdict:
                bad.append("record differs from the manifest row")
            if row[4] != _sha256(file_bytes):
                bad.append("file sha256 differs from the manifest")
            if samples and row[5] != _canonical_source(width, height, ct, depth, samples, palette, trns):
                bad.append("source digest differs from the manifest")
            expected_walk = _first_walk_refusal(file_bytes, verify, options)
            if expected_walk is not None:
                if expected_walk != (refusal, offset):
                    bad.append("walk says %s at %d, manifest says %s at %d"
                               % (expected_walk[0], expected_walk[1], refusal, offset))
            elif refusal.startswith(WALK_CODES):
                bad.append("walk accepts a file the manifest refuses by %s" % refusal)
            elif refusal == "ok" and samples:
                decoded = _decode_declared_values(file_bytes, verify)
                if decoded["samples"] != samples or decoded["palette"] != palette or decoded["trns"] != trns:
                    bad.append("decoded values differ from the record")
                if digest != "-" and digest != "%016x" % _fnv1a64(_rgba8_checker(
                        width, height, ct, depth, decoded["samples"], palette, trns)):
                    bad.append("rgba8 digest differs from the decoded image")
            elif refusal == "ok":
                if label != "-":
                    bad.append("record without samples must carry no label")
            elif refusal == "unsupported:interlace_method":
                if file_bytes[28] != 1:
                    bad.append("interlace refusal but the IHDR interlace byte is not 1")
            elif refusal == "parse_failure:filter_type":
                raw = _inflate_declared(b"".join(b for c, b in _chunk_list(file_bytes) if c == b"IDAT"), False)
                if raw[0] <= 4:
                    bad.append("filter_type refusal but the first filter byte is %d" % raw[0])
            elif refusal == "parse_failure:palette_index":
                plte = next(b for c, b in _chunk_list(file_bytes) if c == b"PLTE")
                entries = len(plte) // 3
                raw = _inflate_declared(b"".join(b for c, b in _chunk_list(file_bytes) if c == b"IDAT"), False)
                first = _unpack([raw[1:]], width, ct, depth)
                if max(first) < entries:
                    bad.append("palette_index refusal but every index is inside the palette")
            elif refusal == "parse_failure:zlib_checksum":
                try:
                    _decode_declared_values(file_bytes, True)
                    bad.append("zlib_checksum refusal but the Adler-32 matches")
                except KitError:
                    pass
            elif refusal.startswith("internal:"):
                if zlib_verdict.split(" ")[0] not in ("ok", "error", "incomplete"):
                    bad.append("internal refusal without an oracle verdict")
            else:
                bad.append("refusal %s is not known to the check" % refusal)
            bad.extend(_zlib_concordance(rec_name, refusal, zlib_verdict, exceptions))
            if label not in ("srgb", "linear", "-"):
                bad.append("label %s is not srgb, linear or -" % label)
        except KitError as exc:
            bad.append(str(exc))
        if bad:
            falharam += 1
            failures.append("decode %s: %s" % (name, "; ".join(bad)))
    for name in exceptions:
        if name not in seen:
            failures.append("zlib exception %s names a fixture the family does not have" % name)
    lines.append("decode: encontrados=%d analisados=%d falharam=%d" % (encontrados, analisados, falharam))
    return failures


def _verify_digests(root, lines):
    failures = []
    zlib_version, rows = _parse_manifest(_read(os.path.join(root, DEC_MANIFEST_PATH)))
    digest_rows = {fields[1]: fields[2] for fields in rows if fields[0] == "digest" and len(fields) == 3}
    png_text = _read(os.path.join(root, PNG_INC))
    png_arrays = _parse_arrays(png_text)
    png_records = {m.group(1): m.groups() for m in PNG_REC_RE.finditer(png_text)}
    png_list = PNG_LIST_RE.search(png_text)
    legacy_order = [n.strip() for n in png_list.group(1).split(",") if n.strip()] if png_list else []
    encontrados = len(legacy_order)
    if encontrados == 0:
        failures.append("piso GL-40: zero legacy digests to check")
    if len(digest_rows) != encontrados:
        failures.append("count: %d digest rows, %d legacy png fixtures" % (len(digest_rows), encontrados))
    analisados = 0
    falharam = 0
    for name in legacy_order:
        analisados += 1
        bad = []
        try:
            _, rec_name, file_arr, width, height, ct, bd, samp_arr, pal_arr, trns_arr = png_records[name]
            decoded = _decode_png(bytes(_array_values(png_arrays, file_arr)))
            digest = "%016x" % _fnv1a64(_rgba8_checker(
                int(width), int(height), int(ct), int(bd), decoded["samples"], decoded["palette"],
                decoded["trns"]))
            if digest_rows.get(rec_name) != digest:
                bad.append("digest row %r differs from the decoded image" % digest_rows.get(rec_name))
        except (KitError, KeyError) as exc:
            bad.append(str(exc))
        if bad:
            falharam += 1
            failures.append("digest %s: %s" % (name, "; ".join(bad)))
    table_match = LEGACY_TABLE_RE.search(_read(os.path.join(root, DEC_INC_PATH)))
    table = dict(LEGACY_ENTRY_RE.findall(table_match.group(1))) if table_match else {}
    if not table:
        failures.append("piso GL-40: zero legacy digests in k_png_legacy_digests")
    if table != digest_rows:
        failures.append("legacy digest table in the .inc differs from the manifest digest rows")
    lines.append("digest: encontrados=%d analisados=%d falharam=%d" % (encontrados, analisados, falharam))
    return failures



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
# FNV-1a 64 of the expected rgba8 of the two legacy selftest images, worked out by hand:
# grey 0x00, 0xff -> (0,0,0,255), (255,255,255,255); grey16 0x1234 -> (18,18,18,255)
_DEC_P0_DIGEST = "d2e73155c2f6ee34"
_DEC_P1_DIGEST = "13bed615691acb9e"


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
    decode_inc = (
        header
        + "inline constexpr std::uint8_t dec_000_file[] = { " + _P0_FILE + " };\n"
        + "inline constexpr std::uint16_t dec_000_samples[] = { 0x0000, 0x00ff };\n"
        + "inline constexpr std::uint8_t dec_001_file[] = { " + _P1_FILE + " };\n"
        + "inline constexpr std::uint16_t dec_001_samples[] = { 0x1234 };\n"
        + "inline constexpr png_decode_fixture dec_000 = { \"dec0\", dec_000_file, 2, 1, 0, 8, dec_000_samples, {}, {}, "
        + "0x" + _DEC_P0_DIGEST + "ull, \"selftest\", \"ok\", 0, true, \"default\", \"srgb\", \"ok\" };\n"
        + "inline constexpr png_decode_fixture dec_001 = { \"dec1\", dec_001_file, 1, 1, 0, 16, dec_001_samples, {}, {}, "
        + "0x" + _DEC_P1_DIGEST + "ull, \"selftest\", \"ok\", 0, true, \"default\", \"srgb\", \"ok\" };\n"
        + "inline constexpr png_decode_fixture k_png_decode_fixtures[] = { dec_000, dec_001 };\n"
        + "inline constexpr png_legacy_digest k_png_legacy_digests[] = {\n"
        + "    { \"p0\", 0x" + _DEC_P0_DIGEST + "ull },\n"
        + "    { \"p1\", 0x" + _DEC_P1_DIGEST + "ull },\n"
        + "};\n"
    )
    decode_manifest = (
        "# SPDX-License-Identifier: AGPL-3.0-or-later\n"
        "zlib_runtime\t" + _ZLIB_VERSION + "\n"
        "decode\t0\tdec0\tselftest\t" + _P0_FILE_SHA + "\t" + _P0_SOURCE_SHA + "\t" + _DEC_P0_DIGEST
        + "\tok\t0\tverify\tdefault\tsrgb\tok\n"
        "decode\t1\tdec1\tselftest\t" + _P1_FILE_SHA + "\t" + _P1_SOURCE_SHA + "\t" + _DEC_P1_DIGEST
        + "\tok\t0\tverify\tdefault\tsrgb\tok\n"
        "digest\tp0\t" + _DEC_P0_DIGEST + "\n"
        "digest\tp1\t" + _DEC_P1_DIGEST + "\n"
    )
    return {
        PNG_INC: png_inc, PNG_MANIFEST: png_manifest,
        INFLATE_INC: inflate_inc, INFLATE_MANIFEST: inflate_manifest,
        DEC_INC_PATH: decode_inc, DEC_MANIFEST_PATH: decode_manifest,
    }


def _write_kit(root, files):
    for rel, text in files.items():
        path = os.path.join(root, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(text)


def _run_case(base, name, expect_ok, mutate=None, crlf=False, expect_count=None, only_reason=None,
              expect_reasons=()):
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
        failures, lines = verify(root, exceptions={})
        passed = not failures
        if expect_count is not None:
            counts_ok = all(expect_count in line for line in lines)
        else:
            counts_ok = True
        if only_reason is not None:
            # the case must fail for this one reason and no other, so it proves the gate it names
            counts_ok = counts_ok and len(failures) == 1 and only_reason in failures[0]
        # every listed reason must be written by some failure: a floor or a count that is rescued
        # by another family's failure would otherwise pass the case without ever biting
        counts_ok = counts_ok and all(any(reason in f for f in failures) for reason in expect_reasons)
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

        def empty_inflate_family(files):
            files[INFLATE_INC] = files[INFLATE_INC].split("inline constexpr inflate_hostile_fixture k_inflate_fixtures")[0] \
                + "inline constexpr inflate_hostile_fixture k_inflate_fixtures[] = {};\n"
            files[INFLATE_MANIFEST] = "zlib_runtime\t" + _ZLIB_VERSION + "\n"
            return files

        def bad_stream_sha(files):
            files[INFLATE_MANIFEST] = files[INFLATE_MANIFEST].replace(_I0_STREAM_SHA, "0" * 64)
            return files

        def short_png_manifest(files):
            files[PNG_MANIFEST] = files[PNG_MANIFEST].replace(
                "png\t1\tp1\t" + _P1_FILE_SHA + "\t" + _P1_SOURCE_SHA + "\n", "")
            return files

        def short_decode_manifest(files):
            files[DEC_MANIFEST_PATH] = "\n".join(
                line for line in files[DEC_MANIFEST_PATH].split("\n") if not line.startswith("decode\t1\t"))
            return files

        results.append(_run_case(base, "positivo: o kit minimo passa", True, expect_count="analisados=2"))
        def lie_digest(files):
            files[DEC_MANIFEST_PATH] = files[DEC_MANIFEST_PATH].replace(_DEC_P0_DIGEST, "0" * 16, 1)
            return files

        def bad_legacy_digest(files):
            files[DEC_MANIFEST_PATH] = files[DEC_MANIFEST_PATH].replace(
                "digest\tp1\t" + _DEC_P1_DIGEST, "digest\tp1\t" + "1" * 16)
            return files

        def empty_decode_family(files):
            files[DEC_INC_PATH] = files[DEC_INC_PATH].split("inline constexpr png_decode_fixture k_png_decode")[0] \
                + "inline constexpr png_decode_fixture k_png_decode_fixtures[] = {};\n"
            files[DEC_MANIFEST_PATH] = "zlib_runtime\t" + _ZLIB_VERSION + "\n"
            return files

        results.append(_run_case(base, "decodificacao: manifesto que mente no resumo rgba8", False, lie_digest))
        def zlib_divergence(files):
            files[DEC_INC_PATH] = files[DEC_INC_PATH].replace('"srgb", "ok" };', '"srgb", "error" };', 1)
            files[DEC_MANIFEST_PATH] = files[DEC_MANIFEST_PATH].replace("\tsrgb\tok\n", "\tsrgb\terror\n", 1)
            return files

        results.append(_run_case(base, "decodificacao: resumo do legado que nao bate", False, bad_legacy_digest,
                                 expect_reasons=(
                                     "digest png_001: digest row '1111111111111111' differs from the decoded image",
                                     "legacy digest table in the .inc differs from the manifest digest rows")))
        results.append(_run_case(base, "decodificacao: veredito do zlib divergente sem nome na lista", False,
                                 zlib_divergence, only_reason="zlib verdict"))
        results.append(_run_case(base, "decodificacao: familia vazia (piso GL-40)", False, empty_decode_family,
                                 expect_reasons=("piso GL-40: zero decode entries in the .inc",
                                                 "piso GL-40: zero legacy digests in k_png_legacy_digests")))
        results.append(_run_case(base, "manifesto que mente no resumo do pixel de origem", False, lie_source))
        results.append(_run_case(base, "amostra do .inc que nao bate com a decodificacao", False, bad_sample))
        results.append(_run_case(base, "sha256 dos bytes errado no manifesto", False, bad_file_sha))
        results.append(_run_case(base, "contagem do .inc diferente do manifesto", False, short_manifest,
                                 expect_reasons=("count: manifest has 1 rows, .inc has 2 entries",)))
        results.append(_run_case(base, "familia vazia (piso GL-40)", False, empty_family,
                                 expect_reasons=("piso GL-40: zero png entries in the .inc",
                                                 "piso GL-40: zero legacy digests to check",
                                                 "count: 2 digest rows, 0 legacy png fixtures")))
        results.append(_run_case(base, "inflate: familia vazia (piso GL-40)", False, empty_inflate_family,
                                 only_reason="piso GL-40: zero inflate entries in the .inc"))
        # the only per-record negative of the inflate family: without it the line that collects the
        # record's failures can be voided and every inflate record check goes unseen
        results.append(_run_case(base, "inflate: sha256 do fluxo errado no manifesto", False, bad_stream_sha,
                                 only_reason="inflate inflate_000: stream sha256 differs from the manifest"))
        results.append(_run_case(base, "png: manifesto com uma linha a menos que o .inc", False, short_png_manifest,
                                 expect_reasons=("count: manifest has 1 rows, .inc has 2 entries",)))
        results.append(_run_case(base, "decodificacao: manifesto com uma linha a menos que o .inc", False,
                                 short_decode_manifest,
                                 expect_reasons=("count: decode manifest has 1 rows, .inc has 2",)))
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
