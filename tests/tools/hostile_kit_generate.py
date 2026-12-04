# SPDX-License-Identifier: AGPL-3.0-or-later
#
# hostile_kit_generate.py - IMG-HOSTILE-KIT: writes the fixture kit that the PNG and
# inflate tests read, as C++ data (.inc) plus a manifest (.txt), both committed as text.
#
# One process, standard library only (GL-07). The compressed streams are produced by a
# deflate writer of this project (bit writer, stored, fixed and dynamic Huffman blocks,
# greedy LZ77, length-limited Huffman by package-merge). The zlib module is used only as
# an oracle: every stream is decompressed with it and the verdict is recorded with the
# zlib runtime version. The fixtures are deterministic: the same generator gives the
# same bytes (a small linear congruential generator with a fixed seed, no hashing of
# dictionaries, no random module).
#
# Usage:
#   hostile_kit_generate.py <raiz-do-repositorio>
#
# The independent check is hostile_kit_check.py, which decodes the PNG files and reads the
# inflate manifest; this generator is not imported by it.

import hashlib
import os
import struct
import sys
import zlib

PNG_DIR = os.path.join("tests", "fixtures", "png")
INFLATE_DIR = os.path.join("tests", "fixtures", "inflate")
SPDX = "// SPDX-License-Identifier: AGPL-3.0-or-later"
MSPDX = "# SPDX-License-Identifier: AGPL-3.0-or-later"
GENERATED_BY = "python3 tests/tools/hostile_kit_generate.py <raiz>"

# Caps written before the generation (plan section 2.1, item 6).
CAP_FIXTURE_BYTES = 2048
CAP_EXPECTED_BYTES = 4096
CAP_PNG_COUNT = 200
CAP_INFLATE_COUNT = 60

# PNG 3 section 5.2: the eight signature bytes
PNG_SIGNATURE = b"\x89PNG\x0d\x0a\x1a\x0a"

CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
PNG_COMBOS = [(0, 1), (0, 2), (0, 4), (0, 8), (0, 16), (2, 8), (2, 16), (3, 1), (3, 2), (3, 4),
              (3, 8), (4, 8), (4, 16), (6, 8), (6, 16)]

LEN_BASE = [3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99,
            115, 131, 163, 195, 227, 258]
LEN_EXTRA = [0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0]
DIST_BASE = [1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025,
             1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577]
DIST_EXTRA = [0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12,
              12, 13, 13]
CL_ORDER = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15]


class GeneratorError(Exception):
    """A fixture the generator itself got wrong; the run stops (a generator bug, not a finding)."""


class Lcg:
    def __init__(self, seed):
        self.state = seed & 0x7FFFFFFF

    def next_value(self, bound):
        self.state = (1103515245 * self.state + 12345) & 0x7FFFFFFF
        return (self.state >> 8) % bound


class BitWriter:
    """LSB-first bit writer (RFC 1951 3.1.1). Huffman codes go through huff(), MSB first."""

    def __init__(self):
        self.out = bytearray()
        self.acc = 0
        self.nbits = 0

    def bits(self, value, count):
        self.acc |= (value & ((1 << count) - 1)) << self.nbits
        self.nbits += count
        while self.nbits >= 8:
            self.out.append(self.acc & 0xFF)
            self.acc >>= 8
            self.nbits -= 8

    def huff(self, code, length):
        reversed_code = 0
        for _ in range(length):
            reversed_code = (reversed_code << 1) | (code & 1)
            code >>= 1
        self.bits(reversed_code, length)

    def align(self):
        if self.nbits:
            self.bits(0, 8 - self.nbits)

    def value(self):
        self.align()
        return bytes(self.out)


def package_merge(freqs, limit):
    # RFC 1951 3.2.7 caps: 15 bits for literal/length and distance codes, 7 bits for the code-length codes
    """Optimal length-limited Huffman code lengths (package-merge). Returns {symbol: length}."""
    syms = sorted(s for s in freqs if freqs[s] > 0)
    count = len(syms)
    if count == 0:
        return {}
    if count == 1:
        return {syms[0]: 1}
    if count > (1 << limit):
        raise GeneratorError("%d symbols cannot fit in %d bits" % (count, limit))
    leaves = sorted(((freqs[s], (s,)) for s in syms), key=lambda t: t[0])
    current = list(leaves)
    for _ in range(limit - 1):
        packages = []
        for i in range(0, len(current) - 1, 2):
            packages.append((current[i][0] + current[i + 1][0], current[i][1] + current[i + 1][1]))
        current = sorted(leaves + packages, key=lambda t: t[0])
    lengths = {s: 0 for s in syms}
    for _, members in current[:2 * count - 2]:
        for s in members:
            lengths[s] += 1
    return lengths


def canonical_codes(lengths):
    """RFC 1951 3.2.2: {symbol: (code, length)} from {symbol: length}. Overflow is kept as is."""
    bl_count = [0] * 16
    for length in lengths.values():
        if length:
            bl_count[length] += 1
    next_code = [0] * 16
    code = 0
    for bits in range(1, 16):
        code = (code + bl_count[bits - 1]) << 1
        next_code[bits] = code
    codes = {}
    for sym in sorted(lengths):
        length = lengths[sym]
        if length:
            codes[sym] = (next_code[length], length)
            next_code[length] += 1
    return codes


def fixed_lit_code(sym):
    if sym < 144:
        return 0x30 + sym, 8
    if sym < 256:
        return 0x190 + sym - 144, 9
    if sym < 280:
        return sym - 256, 7
    return 0xC0 + sym - 280, 8


def length_symbol(length):
    index = max(i for i in range(29) if LEN_BASE[i] <= length)
    return 257 + index, length - LEN_BASE[index], LEN_EXTRA[index]


def distance_symbol(distance):
    index = max(i for i in range(30) if DIST_BASE[i] <= distance)
    return index, distance - DIST_BASE[index], DIST_EXTRA[index]


def lz77(data):
    """Greedy LZ77 over the whole block. Overlapping copies are allowed (distance < length)."""
    items = []
    pos = 0
    total = len(data)
    while pos < total:
        best_len = 0
        best_dist = 0
        limit = min(258, total - pos)
        for start in range(pos - 1, max(-1, pos - 32769), -1):
            length = 0
            while length < limit and data[start + length] == data[pos + length]:
                length += 1
            if length > best_len:
                best_len = length
                best_dist = pos - start
                if length == limit:
                    break
        if best_len >= 3:
            lsym, lxv, lxn = length_symbol(best_len)
            dsym, dxv, dxn = distance_symbol(best_dist)
            items.append(("L", lsym, lxv, lxn))
            items.append(("D", dsym, dxv, dxn))
            pos += best_len
        else:
            items.append(("L", data[pos], 0, 0))
            pos += 1
    items.append(("L", 256, 0, 0))
    return items


def rle_encode(seq):
    """Code lengths to the code-length alphabet, using 17 and 18 for zero runs (RFC 1951 3.2.7)."""
    out = []
    i = 0
    n = len(seq)
    while i < n:
        value = seq[i]
        run = 1
        while i + run < n and seq[i + run] == value and run < 138:
            run += 1
        if value == 0 and run >= 11:
            out.append((18, run - 11, 7))
            i += run
        elif value == 0 and run >= 3:
            out.append((17, min(run, 10) - 3, 3))
            i += min(run, 10)
        else:
            out.append((value, 0, 0))
            i += 1
    return out


def write_dynamic(writer, final, hlit_field, hdist_field, cl_lengths, rle, lit_lengths, dist_lengths, items):
    """Writes a dynamic block from explicit fields. Used both by valid and hostile fixtures."""
    writer.bits(1 if final else 0, 1)
    writer.bits(2, 2)
    writer.bits(hlit_field, 5)
    writer.bits(hdist_field, 5)
    last = 0
    for index, sym in enumerate(CL_ORDER):
        if cl_lengths.get(sym, 0):
            last = index
    hclen_count = max(4, last + 1)
    writer.bits(hclen_count - 4, 4)
    for sym in CL_ORDER[:hclen_count]:
        writer.bits(cl_lengths.get(sym, 0), 3)
    cl_codes = canonical_codes(cl_lengths)
    for sym, xv, xn in rle:
        if sym not in cl_codes:
            raise GeneratorError("code-length symbol %d has no code" % sym)
        code, length = cl_codes[sym]
        writer.huff(code, length)
        writer.bits(xv, xn)
    lit_codes = canonical_codes({i: n for i, n in enumerate(lit_lengths)})
    dist_codes = canonical_codes({i: n for i, n in enumerate(dist_lengths)})
    write_items(writer, items, lit_codes, dist_codes)


def write_items(writer, items, lit_codes, dist_codes):
    for kind, sym, xv, xn in items:
        if kind == "X":
            writer.bits(xv, xn)
            continue
        table = lit_codes if kind == "L" else dist_codes
        if sym not in table:
            raise GeneratorError("symbol %d (%s) has no code in this block" % (sym, kind))
        code, length = table[sym]
        writer.huff(code, length)
        writer.bits(xv, xn)


def dynamic_from_lengths(writer, final, lit_lengths, dist_lengths, items):
    """Header and body of a dynamic block from the lengths the caller chooses."""
    lit_used = [i for i, n in enumerate(lit_lengths) if n]
    hlit = max(257, (max(lit_used) + 1) if lit_used else 257)
    dist_used = [i for i, n in enumerate(dist_lengths) if n]
    hdist = max(1, (max(dist_used) + 1) if dist_used else 1)
    seq = list(lit_lengths[:hlit]) + list(dist_lengths[:hdist])
    rle = rle_encode(seq)
    cl_freq = {}
    for sym, _, _ in rle:
        cl_freq[sym] = cl_freq.get(sym, 0) + 1
    cl_lengths = package_merge(cl_freq, 7)
    write_dynamic(writer, final, hlit - 257, hdist - 1, cl_lengths, rle,
                  list(lit_lengths) + [0] * (286 - len(lit_lengths)),
                  list(dist_lengths) + [0] * (30 - len(dist_lengths)), items)


def valid_dynamic_block(writer, final, items):
    lit_freq = {}
    dist_freq = {}
    for kind, sym, _, _ in items:
        if kind == "L":
            lit_freq[sym] = lit_freq.get(sym, 0) + 1
        elif kind == "D":
            dist_freq[sym] = dist_freq.get(sym, 0) + 1
    lit_map = package_merge(lit_freq, 15)
    dist_map = package_merge(dist_freq, 15)
    lit_lengths = [lit_map.get(s, 0) for s in range(286)]
    dist_lengths = [dist_map.get(s, 0) for s in range(30)]
    dynamic_from_lengths(writer, final, lit_lengths, dist_lengths, items)


def write_block(writer, kind, payload, final):
    if kind == "stored":
        writer.bits(1 if final else 0, 1)
        writer.bits(0, 2)
        writer.align()
        writer.bits(len(payload), 16)
        writer.bits(len(payload) ^ 0xFFFF, 16)
        writer.out.extend(payload)
    elif kind == "fixed":
        writer.bits(1 if final else 0, 1)
        writer.bits(1, 2)
        write_fixed_items(writer, lz77(payload))
    elif kind == "dynamic":
        valid_dynamic_block(writer, final, lz77(payload))
    else:
        raise GeneratorError("unknown block kind %s" % kind)


def write_fixed_items(writer, items):
    for kind, sym, xv, xn in items:
        if kind == "X":
            writer.bits(xv, xn)
            continue
        if kind == "L":
            code, length = fixed_lit_code(sym)
        else:
            code, length = sym, 5
        writer.huff(code, length)
        writer.bits(xv, xn)


def deflate_blocks(blocks):
    """blocks: list of (kind, payload); the last one carries BFINAL."""
    writer = BitWriter()
    for index, (kind, payload) in enumerate(blocks):
        write_block(writer, kind, payload, index == len(blocks) - 1)
    return writer.value()


def zlib_wrap(raw_deflate, payload, flg=0x9C, cmf=0x78):
    return bytes([cmf, flg]) + raw_deflate + struct.pack(">I", zlib.adler32(payload) & 0xFFFFFFFF)


def oracle(stream, wrapped):
    """Verdict of zlib as an oracle: ('ok', output) | ('incomplete', consumed) | ('error', text)."""
    obj = zlib.decompressobj(15 if wrapped else -15)
    try:
        output = obj.decompress(stream) + obj.flush()
    except zlib.error as exc:
        return "error", str(exc), None
    extra = " unused=%d" % len(obj.unused_data) if obj.unused_data else ""
    if not obj.eof:
        return "incomplete", "consumed=%d%s" % (len(stream) - len(obj.unused_data), extra), None
    return "ok", "len=%d%s" % (len(output), extra), output


def make_flg(cmf, fdict):
    for flg in range(256):
        if (cmf * 256 + flg) % 31 == 0 and bool(flg & 0x20) == fdict:
            return flg
    raise GeneratorError("no FLG for CMF %02x" % cmf)


# ----------------------------------------------------------------- PNG family

def pack_row(samples, width, channels, bd):
    out = bytearray()
    if bd == 16:
        for value in samples:
            out += struct.pack(">H", value)
        return bytes(out)
    if bd == 8:
        return bytes(samples)
    bits_per_byte = 8 // bd
    per = [samples[i:i + bits_per_byte] for i in range(0, len(samples), bits_per_byte)]
    for group in per:
        byte = 0
        for k, value in enumerate(group):
            byte |= value << (8 - bd * (k + 1))
        out.append(byte)
    return bytes(out)


def paeth(a, b, c):
    # PNG 3 section 9.4: the predictor closest to a + b - c, ties in the order a, b, c
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def filter_row(kind, raw, prev, bpp):
    # PNG 3 section 9.2 (Sub), 9.3 (Up), 9.4 (Average uses >>1, Paeth as above); 0 = None
    out = bytearray(len(raw))
    for i, x in enumerate(raw):
        left = raw[i - bpp] if i >= bpp else 0
        up = prev[i]
        upleft = prev[i - bpp] if i >= bpp else 0
        if kind == 0:
            predicted = 0
        elif kind == 1:
            predicted = left
        elif kind == 2:
            predicted = up
        elif kind == 3:
            predicted = (left + up) >> 1
        else:
            predicted = paeth(left, up, upleft)
        out[i] = (x - predicted) & 0xFF
    return bytes(out)


def png_file(width, height, ct, bd, samples, filters, palette, trns, deflate_kind, split):
    channels = CHANNELS[ct]
    bpp = max(1, channels * bd // 8)
    per_row = width * channels
    scan = bytearray()
    prev = bytes((width * channels * bd + 7) // 8)
    for y in range(height):
        row_samples = samples[y * per_row:(y + 1) * per_row]
        raw = pack_row(row_samples, width, channels, bd)
        scan.append(filters[y])
        scan += filter_row(filters[y], raw, prev, bpp)
        prev = raw
    stream = zlib_wrap(deflate_blocks([(deflate_kind, bytes(scan))]), bytes(scan))
    verdict, _, output = oracle(stream, True)
    if verdict != "ok" or output != bytes(scan):
        raise GeneratorError("oracle does not accept a PNG stream of this generator")
    if split:
        # a 1-byte IDAT and a 0-length IDAT in the middle of the stream
        middle = len(stream) // 2
        pieces = [stream[:middle], stream[middle:middle + 1], b"", stream[middle + 1:]]
    else:
        pieces = [stream]

    def chunk(ctype, data):
        body = ctype + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    out = PNG_SIGNATURE + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, bd, ct, 0, 0, 0))
    if palette is not None:
        out += chunk(b"PLTE", bytes(palette))
    if trns is not None:
        if ct == 3:
            out += chunk(b"tRNS", bytes(trns))
        elif ct == 0:
            out += chunk(b"tRNS", struct.pack(">H", trns[0]))
        else:
            out += chunk(b"tRNS", struct.pack(">HHH", trns[0], trns[1], trns[2]))
    for piece in pieces:
        out += chunk(b"IDAT", piece)
    out += chunk(b"IEND", b"")
    return out


def png_fixture(index, width, height, ct, bd, filter_mode, extra_trns=False, split=False):
    rng = Lcg(7000 + index)
    channels = CHANNELS[ct]
    if ct == 3:
        entries = 1 << bd
        max_value = entries - 1
    else:
        entries = 0
        max_value = (1 << bd) - 1
    total = width * height * channels
    samples = [rng.next_value(max_value + 1) for _ in range(total)]
    samples[0] = 0
    samples[1] = max_value
    palette = None
    if ct == 3:
        palette = [rng.next_value(256) for _ in range(entries * 3)]
    trns = None
    if extra_trns:
        if ct == 3:
            trns = [rng.next_value(256) for _ in range(4)]
        elif ct == 0:
            trns = [samples[0]]
        else:
            trns = samples[0:3]
    if filter_mode == "mixed":
        filters = [y % 5 for y in range(height)]
    else:
        filters = [filter_mode] * height
    deflate_kind = ("stored", "fixed", "dynamic")[index % 3]
    file_bytes = png_file(width, height, ct, bd, samples, filters, palette, trns, deflate_kind, split)
    name = "%03d-ct%d-bd%d-w%d-h%d-filtro-%s-%s" % (index, ct, bd, width, height, filter_mode, deflate_kind)
    if extra_trns:
        name += "-trns"
    if split:
        name += "-idat-dividido"
    return {
        "name": name, "file": file_bytes, "width": width, "height": height, "ct": ct, "bd": bd,
        "samples": samples, "palette": palette or [], "trns": trns or [],
    }


def png_fixtures():
    fixtures = []
    for ct, bd in PNG_COMBOS:
        for mode in (0, 1, 2, 3, 4, "mixed"):
            fixtures.append((ct, bd, 3, 5, mode, False, False))
    for bd in (1, 2, 4):
        for width in range(1, 10):
            if width == 3:
                continue  # width 3 in these depths is already in PNG_COMBOS (mixed filter)
            fixtures.append((0, bd, width, 5, "mixed", False, False))
            fixtures.append((3, bd, width, 5, "mixed", False, False))
    fixtures.append((0, 8, 3, 5, "mixed", True, False))
    fixtures.append((2, 8, 3, 5, "mixed", True, False))
    fixtures.append((3, 8, 3, 5, "mixed", True, False))
    fixtures.append((6, 8, 3, 5, "mixed", False, True))
    out = []
    if len({spec for spec in fixtures}) != len(fixtures):
        raise GeneratorError("duplicate PNG fixture specification")
    for index, spec in enumerate(fixtures):
        ct, bd, width, height, mode, extra_trns, split = spec
        out.append(png_fixture(index, width, height, ct, bd, mode, extra_trns, split))
    return out


def png_source_digest(fixture):
    parts = [
        struct.pack(">IIBB", fixture["width"], fixture["height"], fixture["ct"], fixture["bd"]),
        struct.pack(">%dH" % len(fixture["samples"]), *fixture["samples"]),
        struct.pack(">I", len(fixture["palette"])),
        bytes(fixture["palette"]),
        struct.pack(">I", len(fixture["trns"])),
        struct.pack(">%dH" % len(fixture["trns"]), *fixture["trns"]),
    ]
    return hashlib.sha256(b"".join(parts)).hexdigest()


# ------------------------------------------------------------ inflate family

def inflate_valid_cases():
    cases = []

    def add(name, wrapped, blocks, rule):
        stream = deflate_blocks(blocks)
        if wrapped:
            payload = b"".join(payload for _, payload in blocks)
            stream = zlib_wrap(stream, payload)
        cases.append((name, wrapped, stream, "valido: " + rule))

    add("valido-armazenado-comprimento-0", False, [("stored", b"")],
        "bloco armazenado de comprimento 0 (RFC 1951 3.2.4)")
    add("valido-fixo-so-literais", False, [("fixed", b"abc")],
        "bloco fixo, so literais (RFC 1951 3.2.6)")
    add("valido-fixo-copia-distancia-1", False, [("fixed", b"a" * 10)],
        "bloco fixo, copia com sobreposicao, distancia 1 (RFC 1951 3.2.3)")
    add("valido-fixo-comprimento-3", False, [("fixed", b"abcabc")],
        "bloco fixo, comprimento 3 (RFC 1951 3.2.5)")
    add("valido-fixo-comprimento-258", False, [("fixed", b"a" * 259)],
        "bloco fixo, comprimento 258 (RFC 1951 3.2.5)")
    add("valido-dinamico-texto", False,
        [("dynamic", b"the quick brown fox jumps over the lazy dog. " * 3)],
        "bloco dinamico com comprimentos de codigo (RFC 1951 3.2.7)")
    add("valido-dinamico-um-codigo-de-distancia", False, [("dynamic", b"ab" * 40)],
        "bloco dinamico com um unico codigo de distancia de 1 bit (RFC 1951 3.2.7)")
    add("valido-dinamico-sem-codigo-de-distancia", False, [("dynamic", bytes(range(40)))],
        "bloco dinamico sem nenhum codigo de distancia, so literais (RFC 1951 3.2.7)")
    add("valido-tres-blocos-bfinal-so-no-ultimo", False,
        [("stored", b"ab"), ("fixed", b"cdcdcd"), ("dynamic", b"efefefefef")],
        "tres blocos, BFINAL so no ultimo (RFC 1951 3.2.3)")
    add("valido-zlib-dinamico", True, [("dynamic", b"hello hello hello")],
        "envelope zlib com bloco dinamico (RFC 1950 2.2)")
    return cases


def bits_stream(parts):
    writer = BitWriter()
    for value, count in parts:
        writer.bits(value, count)
    return writer.value()


def inflate_hostile_cases():
    cases = []
    payload_hi = deflate_blocks([("fixed", b"hi")])

    def add(name, wrapped, stream, rule):
        cases.append((name, wrapped, stream, "hostil: " + rule))

    add("hostil-btype-11", False, bytes([0x07]), "RFC 1951 3.2.3, BTYPE 11 e reservado")

    writer = BitWriter()
    writer.bits(1, 1)
    writer.bits(0, 2)
    writer.align()
    writer.bits(2, 16)
    writer.bits(0x0000, 16)
    writer.out.extend(b"ab")
    add("hostil-len-nlen-divergem", False, writer.value(),
        "RFC 1951 3.2.4, NLEN e o complemento de LEN")

    add("hostil-hlit-acima-de-286", False,
        bits_stream([(1, 1), (2, 2), (30, 5), (0, 5), (0, 4), (0, 12)]),
        "RFC 1951 3.2.7, HLIT ate 286 (o campo 30 da 287)")
    add("hostil-hdist-acima-de-30", False,
        bits_stream([(1, 1), (2, 2), (0, 5), (31, 5), (0, 4), (0, 12)]),
        "RFC 1951 3.2.7, HDIST ate 30 (o campo 31 da 32)")

    writer = BitWriter()
    write_dynamic(writer, True, 0, 0, {16: 1, 18: 1}, [(16, 0, 2)],
                  [0] * 286, [0] * 30, [])
    add("hostil-repeticao-16-sem-anterior", False, writer.value(),
        "RFC 1951 3.2.7, codigo 16 sem comprimento anterior")

    writer = BitWriter()
    write_dynamic(writer, True, 0, 0, {17: 1, 18: 1}, [(18, 127, 7), (18, 127, 7)],
                  [0] * 286, [0] * 30, [])
    add("hostil-repeticao-passa-de-hlit-hdist", False, writer.value(),
        "RFC 1951 3.2.7, repeticao ultrapassa HLIT + HDIST")

    writer = BitWriter()
    write_dynamic(writer, True, 0, 0, {0: 1, 1: 1, 2: 1}, [], [0] * 286, [0] * 30, [])
    add("hostil-tabela-de-codigo-sobre-inscrita", False, writer.value(),
        "RFC 1951 3.2.2, soma de Kraft acima de 1")

    lit_incomplete = [0] * 257
    lit_incomplete[65] = 1
    lit_incomplete[256] = 2
    writer = BitWriter()
    dynamic_from_lengths(writer, True, lit_incomplete, [0], [])
    add("hostil-tabela-incompleta", False, writer.value(),
        "RFC 1951 3.2.7, tabela incompleta fora das duas excecoes")

    lit_no_eob = [0] * 286
    lit_no_eob[65] = 1
    lit_no_eob[66] = 1
    writer = BitWriter()
    dynamic_from_lengths(writer, True, lit_no_eob, [0], [("L", 65, 0, 0)])
    add("hostil-eob-sem-codigo", False, writer.value(),
        "RFC 1951 3.2.7, simbolo 256 (fim de bloco) sem codigo")

    for sym in (286, 287):
        writer = BitWriter()
        writer.bits(1, 1)
        writer.bits(1, 2)
        write_fixed_items(writer, [("L", sym, 0, 0), ("L", 256, 0, 0)])
        add("hostil-simbolo-%d" % sym, False, writer.value(),
            "RFC 1951 3.2.5, simbolo %d nao e codigo valido" % sym)

    for dist_sym in (30, 31):
        writer = BitWriter()
        writer.bits(1, 1)
        writer.bits(1, 2)
        write_fixed_items(writer, [("L", 97, 0, 0), ("L", 257, 0, 0), ("D", dist_sym, 0, 13),
                                   ("L", 256, 0, 0)])
        add("hostil-distancia-%d" % dist_sym, False, writer.value(),
            "RFC 1951 3.2.5, codigo de distancia %d nao e valido" % dist_sym)

    writer = BitWriter()
    writer.bits(1, 1)
    writer.bits(1, 2)
    write_fixed_items(writer, [("L", 97, 0, 0), ("L", 257, 0, 0), ("D", 1, 0, 0), ("L", 256, 0, 0)])
    add("hostil-distancia-antes-do-inicio", False, writer.value(),
        "RFC 1951 3.2.3, distancia 2 antes do inicio da saida")

    writer = BitWriter()
    writer.bits(1, 1)
    writer.bits(1, 2)
    write_fixed_items(writer, [("L", 97, 0, 0), ("L", 284, 31, 5), ("D", 0, 0, 0), ("L", 256, 0, 0)])
    add("hostil-284-com-extra-31", False, writer.value(),
        "RFC 1951 3.2.5 recusa o 284 com extra 31 (a tabela vai de 227 a 257, extra de 5 bits); "
        "a D-W8-1876 manda recusar, e o veredito do oraculo zlib fica ao lado (divergencia registrada)")

    add("hostil-zlib-cm-diferente-de-8", True,
        zlib_wrap(payload_hi, b"hi", flg=make_flg(0x79, False), cmf=0x79),
        "RFC 1950 2.2, CM diferente de 8")
    add("hostil-zlib-cinfo-acima-de-7", True,
        zlib_wrap(payload_hi, b"hi", flg=make_flg(0x88, False), cmf=0x88),
        "RFC 1950 2.2, CINFO acima de 7")
    add("hostil-zlib-fcheck-errado", True,
        zlib_wrap(payload_hi, b"hi", flg=0x00, cmf=0x78),
        "RFC 1950 2.2, FCHECK nao divisivel por 31")
    fdict_flg = make_flg(0x78, True)
    add("hostil-zlib-fdict-ligado", True,
        bytes([0x78, fdict_flg]) + b"\x00\x00\x00\x01" + payload_hi
        + struct.pack(">I", zlib.adler32(b"hi") & 0xFFFFFFFF),
        "RFC 1950 2.2, FDICT ligado sem dicionario")
    good = zlib_wrap(payload_hi, b"hi")
    add("hostil-zlib-adler32-errado", True, good[:-4] + bytes(b ^ 0xFF for b in good[-4:]),
        "RFC 1950 2.3, Adler-32 nao confere")
    return cases


def inflate_fixtures():
    out = []
    for name, wrapped, stream, rule in inflate_valid_cases() + inflate_hostile_cases():
        verdict, detail, output = oracle(stream, wrapped)
        if rule.startswith("valido") and verdict != "ok":
            raise GeneratorError("valid fixture %s refused by the oracle: %s" % (name, detail))
        out.append({
            "name": name, "wrapped": wrapped, "stream": stream, "verdict": verdict,
            "detail": detail, "rule": rule, "output": output,
        })
    return out


# ------------------------------------------------------------------ rendering

def array_text(ctype, name, values):
    width = 2 if ctype == 16 else 1
    lines = []
    for start in range(0, len(values), 16):
        chunk = values[start:start + 16]
        lines.append("    " + ", ".join(("0x%0" + str(2 * width) + "x") % v for v in chunk) + ",")
    body = "\n".join(lines)
    return "inline constexpr std::uint%d_t %s[] = {\n%s\n};\n" % (ctype, name, body)


def render_png_inc(fixtures):
    parts = [SPDX, "// Generated by " + GENERATED_BY + ". Do not edit by hand.", ""]
    names = []
    for index, fx in enumerate(fixtures):
        ident = "png_%03d" % index
        names.append(ident)
        parts.append(array_text(8, ident + "_file", list(fx["file"])))
        parts.append(array_text(16, ident + "_samples", fx["samples"]))
        pal = ident + "_palette" if fx["palette"] else "{}"
        if fx["palette"]:
            parts.append(array_text(8, ident + "_palette", fx["palette"]))
        trns = ident + "_trns" if fx["trns"] else "{}"
        if fx["trns"]:
            parts.append(array_text(16, ident + "_trns", fx["trns"]))
        parts.append(
            'inline constexpr png_hostile_fixture %s = { "%s", %s_file, %d, %d, %d, %d, %s_samples, %s, %s };\n'
            % (ident, fx["name"], ident, fx["width"], fx["height"], fx["ct"], fx["bd"], ident, pal, trns))
    parts.append("inline constexpr png_hostile_fixture k_png_fixtures[] = { %s };\n" % ", ".join(names))
    return "\n".join(parts)


def render_inflate_inc(fixtures):
    parts = [SPDX, "// Generated by " + GENERATED_BY + ". Do not edit by hand.", ""]
    names = []
    for index, fx in enumerate(fixtures):
        ident = "inflate_%03d" % index
        names.append(ident)
        parts.append(array_text(8, ident + "_stream", list(fx["stream"])))
        accepted = fx["verdict"] == "ok"
        expected = "{}"
        if accepted and fx["output"]:
            parts.append(array_text(8, ident + "_expected", list(fx["output"])))
            expected = ident + "_expected"
        parts.append(
            'inline constexpr inflate_hostile_fixture %s = { "%s", %s_stream, %s, %s, %s };\n'
            % (ident, fx["name"], ident, "true" if fx["wrapped"] else "false",
               "true" if accepted else "false", expected))
    parts.append("inline constexpr inflate_hostile_fixture k_inflate_fixtures[] = { %s };\n" % ", ".join(names))
    return "\n".join(parts)


def render_png_manifest(fixtures, zlib_version):
    lines = [MSPDX, "# Generated by " + GENERATED_BY + ". Do not edit by hand.",
             "zlib_runtime\t" + zlib_version]
    for index, fx in enumerate(fixtures):
        lines.append("png\t%d\t%s\t%s\t%s" % (index, fx["name"], hashlib.sha256(fx["file"]).hexdigest(),
                                              png_source_digest(fx)))
    return "\n".join(lines) + "\n"


def render_inflate_manifest(fixtures, zlib_version):
    lines = [MSPDX, "# Generated by " + GENERATED_BY + ". Do not edit by hand.",
             "zlib_runtime\t" + zlib_version]
    for index, fx in enumerate(fixtures):
        expected_sha = hashlib.sha256(fx["output"]).hexdigest() if fx["verdict"] == "ok" else "-"
        lines.append("inflate\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s" % (
            index, fx["name"], "zlib" if fx["wrapped"] else "raw",
            hashlib.sha256(fx["stream"]).hexdigest(), fx["verdict"], fx["detail"], fx["rule"], expected_sha))
    return "\n".join(lines) + "\n"


def write_text(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def main(argv):
    if len(argv) != 2:
        print("uso: hostile_kit_generate.py <raiz>", file=sys.stderr)
        return 2
    root = argv[1]
    png = png_fixtures()
    inflate = inflate_fixtures()
    if len(png) > CAP_PNG_COUNT or len(inflate) > CAP_INFLATE_COUNT:
        raise GeneratorError("fixture count above the cap")
    if len({fx["name"] for fx in png}) != len(png) or len({fx["name"] for fx in inflate}) != len(inflate):
        raise GeneratorError("duplicate fixture name")
    biggest_png = max(len(fx["file"]) for fx in png)
    if biggest_png > CAP_FIXTURE_BYTES:
        raise GeneratorError("PNG file of %d bytes above the cap" % biggest_png)
    biggest_inflate = max(len(fx["stream"]) for fx in inflate)
    if biggest_inflate > CAP_FIXTURE_BYTES:
        raise GeneratorError("inflate stream of %d bytes above the cap" % biggest_inflate)
    expected_max = max((len(fx["output"]) for fx in inflate if fx["output"]), default=0)
    if expected_max > CAP_EXPECTED_BYTES:
        raise GeneratorError("expected output above the cap")
    zlib_version = zlib.ZLIB_RUNTIME_VERSION
    write_text(os.path.join(root, PNG_DIR, "png_fixtures.inc"), render_png_inc(png))
    write_text(os.path.join(root, PNG_DIR, "manifest.txt"), render_png_manifest(png, zlib_version))
    write_text(os.path.join(root, INFLATE_DIR, "inflate_fixtures.inc"), render_inflate_inc(inflate))
    write_text(os.path.join(root, INFLATE_DIR, "manifest.txt"), render_inflate_manifest(inflate, zlib_version))
    valid = sum(1 for fx in inflate if fx["rule"].startswith("valido"))
    print("png: fixtures=%d maior_arquivo_bytes=%d cap=%d" % (len(png), biggest_png, CAP_FIXTURE_BYTES))
    print("inflate: fixtures=%d validas=%d hostis=%d maior_fluxo_bytes=%d maior_saida_bytes=%d"
          % (len(inflate), valid, len(inflate) - valid, biggest_inflate, expected_max))
    print("zlib oracle: %s" % zlib_version)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except GeneratorError as exc:
        print("hostile_kit_generate: FALHOU: %s" % exc, file=sys.stderr)
        sys.exit(1)
