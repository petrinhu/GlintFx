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


# ------------------------------------------------------------ decode family
# IMG-PNG commit 1 (ordem-img-png-decode, section 3.2): the fixtures the kit above does not
# hold. The expected rgba8 digest comes from the SOURCE samples of this generator, never from
# a decoder. Every zlib verdict is the oracle's, on the exact IDAT bytes. The family is written
# to tests/fixtures/png_decode/, a folder of its own, so the files above stay byte-identical.

DEC_DIR = os.path.join("tests", "fixtures", "png_decode")
DEC_INC = "png_decode_fixtures.inc"
DEC_MANIFEST = "manifest.txt"
CAP_DEC_FILE_BYTES = 65536   # the 4096-IDAT file (about 49 KiB) and the 1 MiB expansion bomb
CAP_DEC_SAMPLES = 65536      # the 256 by 256 grey-16 fixture
CAP_DEC_COUNT = 400
FNV_OFFSET = 0xCBF29CE484222325
FNV_PRIME = 0x100000001B3
MASK64 = (1 << 64) - 1
INT31_MAX = 2147483647
DEFAULT_SIDE = 1 << 24
DEFAULT_PIXELS = 1 << 28
WIDEST = "max_2_31_1"
ADAM7_PASSES = [(0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4),
                (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)]
INTERNAL_RULES = {
    "hostil-btype-11": "block_type_reserved",
    "hostil-len-nlen-divergem": "stored_length_mismatch",
    "hostil-hlit-acima-de-286": "literal_length_count",
    "hostil-hdist-acima-de-30": "distance_count",
    "hostil-repeticao-16-sem-anterior": "repeat_without_previous",
    "hostil-repeticao-passa-de-hlit-hdist": "repeat_past_end",
    "hostil-tabela-de-codigo-sobre-inscrita": "code_oversubscribed",
    "hostil-tabela-incompleta": "code_incomplete",
    "hostil-eob-sem-codigo": "end_of_block_missing",
    "hostil-simbolo-286": "length_symbol_undefined",
    "hostil-simbolo-287": "length_symbol_undefined",
    "hostil-distancia-30": "distance_symbol_undefined",
    "hostil-distancia-31": "distance_symbol_undefined",
    "hostil-distancia-antes-do-inicio": "distance_too_far_back",
    "hostil-284-com-extra-31": "length_symbol_undefined",
    "hostil-zlib-cm-diferente-de-8": "zlib_compression_method",
    "hostil-zlib-cinfo-acima-de-7": "zlib_window_size",
    "hostil-zlib-fcheck-errado": "zlib_header_check",
    "hostil-zlib-fdict-ligado": "zlib_preset_dictionary",
}
DEC_ROWS = []


def fnv1a64(data):
    value = FNV_OFFSET
    for byte in data:
        value = ((value ^ byte) * FNV_PRIME) & MASK64
    return value


def scale_to_8(value, depth):
    # PNG 3 section 13.12 for 16 bits (exact integer form of floor(v*255/65535 + 0.5)); exact for 1, 2, 4
    if depth == 16:
        return (value * 255 + 32767) // 65535
    if depth < 8:
        return value * (255 // ((1 << depth) - 1))
    return value


def expand_rgba8(width, height, ct, depth, samples, palette, trns):
    channels = CHANNELS[ct]
    mask = (1 << depth) - 1
    out = bytearray()
    for pixel in range(width * height):
        s = samples[pixel * channels:(pixel + 1) * channels]
        if ct == 3:
            index = s[0]
            r, g, b = palette[3 * index:3 * index + 3]
            alpha = trns[index] if index < len(trns) else 255
            out += bytes([r, g, b, alpha])
            continue
        if ct in (0, 4):
            colour = [scale_to_8(s[0], depth)] * 3
        else:
            colour = [scale_to_8(v, depth) for v in s[:3]]
        if ct in (4, 6):
            alpha = scale_to_8(s[-1], depth)
        elif trns:
            keyed = [v & mask for v in s] == [k & mask for k in trns]
            alpha = 0 if keyed else 255
        else:
            alpha = 255
        out += bytes(colour + [alpha])
    return bytes(out)


def plain_scan(width, height, ct, depth, samples, filters):
    channels = CHANNELS[ct]
    bpp = max(1, channels * depth // 8)
    per_row = width * channels
    scan = bytearray()
    prev = bytes((width * channels * depth + 7) // 8)
    for y in range(height):
        raw = pack_row(samples[y * per_row:(y + 1) * per_row], width, channels, depth)
        scan.append(filters[y])
        scan += filter_row(filters[y], raw, prev, bpp)
        prev = raw
    return bytes(scan)


def adam7_scan(width, height, ct, depth, samples):
    channels = CHANNELS[ct]
    bpp = max(1, channels * depth // 8)
    scan = bytearray()
    count = 0
    for xs, ys, dx, dy in ADAM7_PASSES:
        pw = 0 if width <= xs else (width - xs + dx - 1) // dx
        ph = 0 if height <= ys else (height - ys + dy - 1) // dy
        if pw == 0 or ph == 0:
            continue
        prev = bytes((pw * channels * depth + 7) // 8)
        for row in range(ph):
            y = ys + row * dy
            row_samples = []
            for col in range(pw):
                base = (y * width + xs + col * dx) * channels
                row_samples += samples[base:base + channels]
            raw = pack_row(row_samples, pw, channels, depth)
            kind = count % 5
            count += 1
            scan.append(kind)
            scan += filter_row(kind, raw, prev, bpp)
            prev = raw
    return bytes(scan)


def zlib_stream(scan, kind):
    stream = zlib_wrap(deflate_blocks([(kind, scan)]), scan)
    verdict, _, output = oracle(stream, True)
    if verdict != "ok" or output != scan:
        raise GeneratorError("oracle does not accept a decode-family stream")
    return stream


def png_chunk(ctype, data, crc=None, length=None):
    body = ctype + data
    size = len(data) if length is None else length
    value = (zlib.crc32(body) & 0xFFFFFFFF) if crc is None else crc
    return struct.pack(">I", size) + body + struct.pack(">I", value)


def ihdr_data(width, height, depth, ct, interlace=0):
    return struct.pack(">IIBBBBB", width, height, depth, ct, 0, 0, interlace)


def assemble_png(parts):
    # parts: (ctype, data) or (ctype, data, {"crc": ..., "length": ...}); returns (file, [(ctype, start)])
    out = bytearray(PNG_SIGNATURE)
    starts = []
    for part in parts:
        options = part[2] if len(part) > 2 else {}
        starts.append((part[0], len(out)))
        out += png_chunk(part[0], part[1], **options)
    return bytes(out), starts


def first_start(starts, ctype):
    for name, offset in starts:
        if name == ctype:
            return offset
    raise GeneratorError("no %r chunk in the fixture" % ctype)


def dec_add(name, group, file_bytes, width, height, ct, depth, *, starts=None, samples=None,
            palette=None, trns=None, stream=None, refusal="ok", offset=0, verify=True,
            options="default", label="-"):
    if stream is not None:
        verdict, detail, _ = oracle(stream, True)
        # the record keeps the oracle's unused_data count when the stream ends before the IDAT bytes do
        verdict = verdict + " " + detail.split(" ")[-1] if "unused=" in detail else verdict
    else:
        verdict = "-"
    if samples is not None:
        digest = "%016x" % fnv1a64(expand_rgba8(width, height, ct, depth, samples, palette or [], trns or []))
    else:
        digest = "-"
    DEC_ROWS.append({
        "name": name, "group": group, "file": file_bytes, "width": width, "height": height,
        "ct": ct, "bd": depth, "samples": list(samples) if samples is not None else [],
        "palette": list(palette or []), "trns": list(trns or []), "digest": digest,
        "refusal": refusal, "offset": offset, "verify": verify, "options": options,
        "label": label, "zlib": verdict,
    })


def decode_valid_scan_stream(width, height, ct, depth, samples, filters, kind):
    scan = plain_scan(width, height, ct, depth, samples, filters)
    return scan, zlib_stream(scan, kind)


def colour_chunks():
    return {
        "cicp_srgb": (b"cICP", bytes([1, 13, 0, 1])),
        "cicp_linear": (b"cICP", bytes([1, 8, 0, 1])),
        "cicp_other": (b"cICP", bytes([1, 1, 0, 1])),
        "srgb": (b"sRGB", b"\x00"),
        "iccp": (b"iCCP", b"profile\x00\x00" + zlib.compress(b"not-an-icc-profile-just-bytes")),
        "chrm": (b"cHRM", struct.pack(">8I", 31270, 32900, 64000, 33000, 30000, 60000, 15000, 6000)),
        "gama_linear": (b"gAMA", struct.pack(">I", 100000)),
        "gama_other": (b"gAMA", struct.pack(">I", 45455)),
    }


def group_interlace_and_walk_winner():
    rng = Lcg(9001)
    samples = [rng.next_value(256) for _ in range(5 * 5 * 4)]
    scan = adam7_scan(5, 5, 6, 8, samples)
    stream = zlib_stream(scan, "fixed")
    parts = [(b"IHDR", ihdr_data(5, 5, 8, 6, 1)), (b"IDAT", stream), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("interlaced-rgba8-5x5-adam7", "P-21", file_bytes, 5, 5, 6, 8, starts=starts,
            samples=samples, stream=stream, refusal="unsupported:interlace_method",
            offset=first_start(starts, b"IHDR"), label="srgb")
    parts = [(b"IHDR", ihdr_data(0, 5, 8, 6, 1)), (b"IDAT", stream), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("walk-vence-entrelacado-width-0", "P-20", file_bytes, 0, 5, 6, 8, starts=starts,
            stream=stream, refusal="parse_failure:width", offset=8)


def group_colour_and_label():
    rng = Lcg(9100)
    samples = [rng.next_value(256) for _ in range(3 * 3 * 3)]
    filters = [0, 1, 2, 3, 4, 0, 1, 2, 3]
    chunks = colour_chunks()
    cases = [
        ("cor-sem-bloco", [], "none", "srgb"),
        ("cor-srgb", [chunks["srgb"]], "srgb_declared", "srgb"),
        ("cor-cicp-srgb", [chunks["cicp_srgb"]], "srgb_declared", "srgb"),
        ("cor-cicp-linear", [chunks["cicp_linear"]], "linear_declared", "linear"),
        ("cor-cicp-outro", [chunks["cicp_other"]], "other_declared", "srgb"),
        ("cor-iccp", [chunks["iccp"]], "other_declared", "srgb"),
        ("cor-chrm-gama-linear", [chunks["chrm"], chunks["gama_linear"]], "linear_declared", "linear"),
        ("cor-chrm-gama-outro", [chunks["chrm"], chunks["gama_other"]], "other_declared", "srgb"),
        ("cor-chrm-sozinho", [chunks["chrm"]], "other_declared", "srgb"),
        ("cor-gama-outro-sozinho", [chunks["gama_other"]], "other_declared", "srgb"),
        ("cor-srgb-vence-chrm-gama", [chunks["srgb"], chunks["chrm"], chunks["gama_linear"]],
         "srgb_declared", "srgb"),
        ("cor-cicp-linear-vence-iccp", [chunks["cicp_linear"], chunks["iccp"]], "linear_declared", "linear"),
    ]
    for index, (name, extra, interp, label) in enumerate(cases):
        stream = zlib_stream(plain_scan(3, 3, 2, 8, samples, filters), ("stored", "fixed", "dynamic")[index % 3])
        parts = [(b"IHDR", ihdr_data(3, 3, 8, 2))] + [(c, d) for c, d in extra] + [(b"IDAT", stream), (b"IEND", b"")]
        file_bytes, starts = assemble_png(parts)
        dec_add(name, "P-03/P-26:" + interp, file_bytes, 3, 3, 2, 8, starts=starts, samples=samples,
                stream=stream, label=label)
    palette = [rng.next_value(256) for _ in range(4 * 3)]
    for ct in (0, 2, 3, 4, 6):
        channels = CHANNELS[ct]
        samples_ct = [rng.next_value(4) if ct == 3 else rng.next_value(256) for _ in range(2 * 2 * channels)]
        if ct == 3:
            bkgd = bytes([0])
            sbit = bytes([8, 8, 8])
        elif ct == 0:
            bkgd, sbit = struct.pack(">H", 0x0080), bytes([8])
        elif ct == 2:
            bkgd, sbit = struct.pack(">HHH", 0x0080, 0x0040, 0x0020), bytes([8, 8, 8])
        elif ct == 4:
            bkgd, sbit = struct.pack(">H", 0x0080), bytes([8, 8])
        else:
            bkgd, sbit = struct.pack(">HHH", 0x0080, 0x0040, 0x0020), bytes([8, 8, 8, 8])
        stream = zlib_stream(plain_scan(2, 2, ct, 8, samples_ct, [0, 1]), "dynamic")
        parts = [(b"IHDR", ihdr_data(2, 2, 8, ct)), (b"sBIT", sbit)]
        if ct == 3:
            parts.append((b"PLTE", bytes(palette)))
        parts += [(b"bKGD", bkgd), (b"IDAT", stream), (b"IEND", b"")]
        file_bytes, starts = assemble_png(parts)
        dec_add("bkgd-sbit-ct%d" % ct, "P-84:ct%d" % ct, file_bytes, 2, 2, ct, 8, starts=starts,
                samples=samples_ct, palette=list(palette) if ct == 3 else None, stream=stream, label="srgb")


def group_trns():
    cases = [
        ("trns16-cinza-chave-no-byte-baixo", 0, 16, 4, 2, [0x1234, 0x1235, 0x1134, 0x0034,
                                                            0x1234, 0x9234, 0x1234, 0xFFFF],
         [0x1234], struct.pack(">H", 0x1234)),
        ("trns16-rgb-chave-no-byte-baixo", 2, 16, 2, 2, [0x1234, 0x5678, 0x9ABC,
                                                         0x1235, 0x5678, 0x9ABC,
                                                         0x1234, 0x5678, 0x9ABD,
                                                         0x1234, 0x5678, 0x9ABC],
         [0x1234, 0x5678, 0x9ABC], struct.pack(">HHH", 0x1234, 0x5678, 0x9ABC)),
        ("trns-cinza-1-bit-bits-altos", 0, 1, 2, 1, [0, 1], [0x0101], struct.pack(">H", 0x0101)),
        ("trns-cinza-2-bits-bits-altos", 0, 2, 4, 1, [0, 1, 2, 3], [0x0006], struct.pack(">H", 0x0006)),
        ("trns-cinza-4-bits-bits-altos", 0, 4, 16, 1, list(range(16)), [0x0050], struct.pack(">H", 0x0050)),
    ]
    for name, ct, depth, width, height, samples, trns, trns_bytes in cases:
        channels = CHANNELS[ct]
        filters = [0] * height
        stream = zlib_stream(plain_scan(width, height, ct, depth, samples, filters), "fixed")
        parts = [(b"IHDR", ihdr_data(width, height, depth, ct)), (b"tRNS", trns_bytes),
                 (b"IDAT", stream), (b"IEND", b"")]
        file_bytes, starts = assemble_png(parts)
        dec_add(name, "P-16", file_bytes, width, height, ct, depth, starts=starts, samples=samples,
                trns=trns, stream=stream, label="srgb")


def group_depth_scale():
    rng = Lcg(9300)
    samples = list(range(65536))
    scan = plain_scan(256, 256, 0, 16, samples, [1] * 256)
    stream = zlib_stream(scan, "dynamic")
    parts = [(b"IHDR", ihdr_data(256, 256, 16, 0)), (b"IDAT", stream), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("grey16-256x256-todos-os-valores", "P-17", file_bytes, 256, 256, 0, 16, starts=starts,
            samples=samples, stream=stream, label="srgb")
    for depth in (1, 2, 4):
        values = list(range(1 << depth))
        width = 1 << depth
        stream = zlib_stream(plain_scan(width, 1, 0, depth, values, [0]), "fixed")
        parts = [(b"IHDR", ihdr_data(width, 1, depth, 0)), (b"IDAT", stream), (b"IEND", b"")]
        file_bytes, starts = assemble_png(parts)
        dec_add("grey%d-todos-os-valores" % depth, "P-18", file_bytes, width, 1, 0, depth, starts=starts,
                samples=values, stream=stream, label="srgb")


def group_filter_byte():
    raw = [10, 20, 30]
    for value in range(256):
        if value <= 4:
            scan = bytes([value]) + filter_row(value, bytes(raw), bytes(3), 1)
            samples = raw
            refusal = "ok"
        else:
            scan = bytes([value]) + bytes(raw)
            samples = None
            refusal = "parse_failure:filter_type"
        stream = zlib_stream(scan, "stored")
        parts = [(b"IHDR", ihdr_data(3, 1, 8, 0)), (b"IDAT", stream), (b"IEND", b"")]
        file_bytes, starts = assemble_png(parts)
        dec_add("filtro-byte-%03d" % value, "P-34", file_bytes, 3, 1, 0, 8, starts=starts,
                samples=samples, stream=stream, refusal=refusal,
                offset=first_start(starts, b"IDAT") if samples is None else 0,
                label="srgb" if samples is not None else "-")


def group_palette_index():
    rng = Lcg(9500)
    for depth, entries in ((1, 1), (2, 3), (4, 10), (8, 255)):
        palette = [rng.next_value(256) for _ in range(entries * 3)]
        for kind, index in (("ultimo-valido", entries - 1), ("igual-as-entradas", entries)):
            samples = [index, 0]
            if kind == "ultimo-valido":
                scan = plain_scan(2, 1, 3, depth, samples, [0])
                stream = zlib_stream(scan, "stored")
                refusal, digest_samples = "ok", samples
            else:
                scan = bytes([0]) + pack_row(samples, 2, 1, depth)
                stream = zlib_stream(scan, "stored")
                refusal, digest_samples = "parse_failure:palette_index", None
            parts = [(b"IHDR", ihdr_data(2, 1, depth, 3)), (b"PLTE", bytes(palette)),
                     (b"IDAT", stream), (b"IEND", b"")]
            file_bytes, starts = assemble_png(parts)
            dec_add("palette-%d-bits-%s" % (depth, kind), "P-35", file_bytes, 2, 1, 3, depth,
                    starts=starts, samples=digest_samples, palette=palette, stream=stream,
                    refusal=refusal, offset=first_start(starts, b"IDAT") if digest_samples is None else 0,
                    label="srgb" if digest_samples is not None else "-")
    palette = [rng.next_value(256) for _ in range(16 * 3)]
    samples = [255, 0]
    scan = bytes([0]) + pack_row(samples, 2, 1, 8)
    stream = zlib_stream(scan, "stored")
    parts = [(b"IHDR", ihdr_data(2, 1, 8, 3)), (b"PLTE", bytes(palette)),
             (b"IDAT", stream), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("palette-8-bits-indice-255", "P-35", file_bytes, 2, 1, 3, 8, starts=starts,
            palette=palette, stream=stream, refusal="parse_failure:palette_index",
            offset=first_start(starts, b"IDAT"), label="-")


def hostile_data_streams():
    """Refusals inside the IDAT. Each stream is rebuilt so that every byte it emits before the fault
    is a legal scanline prefix (filter byte 0), so only the internal rule can refuse it."""
    out = []
    inflate_cases = {name: (stream, wrapped) for name, wrapped, stream, _ in inflate_hostile_cases()}
    for name, rule in INTERNAL_RULES.items():
        if name in ("hostil-distancia-30", "hostil-distancia-31", "hostil-distancia-antes-do-inicio",
                    "hostil-284-com-extra-31"):
            continue
        stream, wrapped = inflate_cases[name]
        out.append((name, rule, stream, wrapped))
    for dist_sym in (30, 31):
        writer = BitWriter()
        writer.bits(1, 1)
        writer.bits(1, 2)
        write_fixed_items(writer, [("L", 0, 0, 0), ("L", 257, 0, 0), ("D", dist_sym, 0, 13), ("L", 256, 0, 0)])
        out.append(("hostil-distancia-%d" % dist_sym, INTERNAL_RULES["hostil-distancia-%d" % dist_sym],
                    writer.value(), False))
    writer = BitWriter()
    writer.bits(1, 1)
    writer.bits(1, 2)
    write_fixed_items(writer, [("L", 0, 0, 0), ("L", 257, 0, 0), ("D", 1, 0, 0), ("L", 256, 0, 0)])
    out.append(("hostil-distancia-antes-do-inicio", "distance_too_far_back", writer.value(), False))
    writer = BitWriter()
    writer.bits(1, 1)
    writer.bits(1, 2)
    write_fixed_items(writer, [("L", 0, 0, 0), ("L", 284, 31, 5), ("D", 0, 0, 0), ("L", 256, 0, 0)])
    out.append(("hostil-284-com-extra-31", "length_symbol_undefined", writer.value(), False))
    return out


def group_data_hostile():
    for name, rule, stream, wrapped in hostile_data_streams():
        if not wrapped:
            # raw deflate inside an IDAT needs the zlib envelope; the adler is the one zlib would compute
            verdict, _, output = oracle(stream, False)
            stream = zlib_wrap(stream, output if verdict == "ok" else b"")
        parts = [(b"IHDR", ihdr_data(1, 1, 8, 0)), (b"IDAT", stream), (b"IEND", b"")]
        file_bytes, starts = assemble_png(parts)
        dec_add(name, "P-33:" + rule, file_bytes, 1, 1, 0, 8, starts=starts, stream=stream,
                refusal="internal:" + rule, offset=first_start(starts, b"IDAT"))
    rng = Lcg(9700)
    scan = plain_scan(3, 2, 0, 8, [1, 2, 3, 4, 5, 6], [0, 0])
    full = zlib_stream(scan, "fixed")
    cut = full[:-5]
    parts = [(b"IHDR", ihdr_data(3, 2, 8, 0)), (b"IDAT", cut), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("dados-cortados-antes-da-ultima-linha", "P-33:need_input", file_bytes, 3, 2, 0, 8, starts=starts,
            stream=cut, refusal="internal:need_input", offset=first_start(starts, b"IDAT"))


def group_adler():
    scan = plain_scan(2, 2, 0, 8, [9, 8, 7, 6], [0, 1])
    good = zlib_stream(scan, "stored")
    bad = good[:-4] + bytes(b ^ 0xFF for b in good[-4:])
    parts = [(b"IHDR", ihdr_data(2, 2, 8, 0)), (b"IDAT", bad), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("adler-errado-verificado", "P-13:B-37", file_bytes, 2, 2, 0, 8, starts=starts, stream=bad,
            refusal="parse_failure:zlib_checksum", offset=first_start(starts, b"IDAT"), verify=True)
    dec_add("adler-errado-sem-pedir", "P-13", file_bytes, 2, 2, 0, 8, starts=starts,
            samples=[9, 8, 7, 6], stream=bad, label="srgb", verify=False)


def group_end_of_stream():
    samples = [5, 6, 7, 8]
    scan = plain_scan(2, 2, 0, 8, samples, [0, 2])
    stream = zlib_stream(scan, "dynamic")
    junk = stream + b"\x55\xaa\x00"
    parts = [(b"IHDR", ihdr_data(2, 2, 8, 0)), (b"IDAT", junk), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("fim-lixo-no-ultimo-idat", "P-28", file_bytes, 2, 2, 0, 8, starts=starts, samples=samples,
            stream=junk, label="srgb")
    parts = [(b"IHDR", ihdr_data(2, 2, 8, 0)), (b"IDAT", stream), (b"IDAT", b"\x12\x34"), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("fim-idat-extra-depois-do-fluxo", "P-29", file_bytes, 2, 2, 0, 8, starts=starts, samples=samples,
            stream=stream + b"\x12\x34", label="srgb")
    long_scan = scan + bytes(64)
    long_stream = zlib_wrap(deflate_blocks([("fixed", long_scan)]), long_scan)
    parts = [(b"IHDR", ihdr_data(2, 2, 8, 0)), (b"IDAT", long_stream), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("fluxo-continua-depois-da-ultima-linha", "P-30", file_bytes, 2, 2, 0, 8, starts=starts,
            samples=samples, stream=long_stream, label="srgb")


def group_work():
    rng = Lcg(9800)
    samples = [rng.next_value(256) for _ in range(3 * 3)]
    stream = zlib_stream(plain_scan(3, 3, 0, 8, samples, [0, 1, 2]), "stored")
    parts = [(b"IHDR", ihdr_data(3, 3, 8, 0))] + [(b"IDAT", b"")] * 4096 + [(b"IDAT", stream), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("4096-idat-vazios-antes-dos-dados", "P-06", file_bytes, 3, 3, 0, 8, starts=starts,
            samples=samples, stream=stream, label="srgb")
    bomb_samples = [rng.next_value(256) for _ in range(8 * 8)]
    scan = plain_scan(8, 8, 0, 8, bomb_samples, [0] * 8)
    items = [("L", b, 0, 0) for b in scan]
    for _ in range(4064):
        items.append(("L", 285, 0, 0))
        items.append(("D", 0, 0, 0))
    items.append(("L", 256, 0, 0))
    writer = BitWriter()
    writer.bits(1, 1)
    writer.bits(1, 2)
    write_fixed_items(writer, items)
    output = scan + bytes([scan[-1]]) * (4064 * 258)
    bomb = zlib_wrap(writer.value(), output)
    verdict, _, produced = oracle(bomb, True)
    if verdict != "ok" or produced != output:
        raise GeneratorError("the bomb is not what it was meant to be")
    parts = [(b"IHDR", ihdr_data(8, 8, 8, 0)), (b"IDAT", bomb), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("bomba-expansao-bloco-fixo-1mib", "P-06", file_bytes, 8, 8, 0, 8, starts=starts,
            samples=bomb_samples, stream=bomb, label="srgb")


def walk_parts(kind):
    """One refused walk per ficha B-01..B-21: returns (file, refusal, offset, verify, parts-start data)."""
    scan = plain_scan(2, 2, 0, 8, [1, 2, 3, 4], [0, 0])
    stream = zlib_stream(scan, "stored")
    good_ihdr = ihdr_data(2, 2, 8, 0)
    ihdr_crc = zlib.crc32(b"IHDR" + good_ihdr) & 0xFFFFFFFF
    return scan, stream, good_ihdr, ihdr_crc


def group_walk():
    scan, stream, good, good_crc = walk_parts("walk")
    grey = [(b"IHDR", good), (b"IDAT", stream), (b"IEND", b"")]
    chunk_ihdr_start = 8
    cases = []
    cases.append(("B-01", PNG_SIGNATURE[:5], None, "parse_failure:signature", 0, True))
    cases.append(("B-02", None, [(b"IHDR", good, {"length": 0x80000000}), (b"IDAT", stream), (b"IEND", b"")],
                  "parse_failure:chunk_length", 8, True))
    cases.append(("B-03", None, [(b"IH\x00R", good), (b"IDAT", stream), (b"IEND", b"")],
                  "parse_failure:chunk_type", 8, True))
    cases.append(("B-04", None, [(b"IHDR", good, {"crc": good_crc ^ 0xFFFF}), (b"IDAT", stream), (b"IEND", b"")],
                  "parse_failure:chunk_crc", 8, True))
    cases.append(("B-05", None, [(b"IHDR", good), (b"CgBI", b"\x00" * 8), (b"IDAT", stream), (b"IEND", b"")],
                  "unsupported:critical_chunk", 33, True))
    cases.append(("B-06", None, [(b"IHDR", ihdr_data(2, 2, 8, 2)), (b"IDAT", stream),
                                 (b"PLTE", bytes([1, 2, 3])), (b"IEND", b"")],
                  "parse_failure:chunk_order", "PLTE", True))
    cases.append(("B-07", None, [(b"IHDR", good[:12]), (b"IDAT", stream), (b"IEND", b"")],
                  "parse_failure:ihdr", 8, True))
    field_cases = [
        ("B-08", struct.pack(">IIBBBBB", 0, 2, 8, 0, 0, 0, 0), "parse_failure:width"),
        ("B-09", struct.pack(">IIBBBBB", 2, 0x80000000, 8, 0, 0, 0, 0), "parse_failure:height"),
        ("B-10", struct.pack(">IIBBBBB", 2, 2, 8, 1, 0, 0, 0), "parse_failure:color_type"),
        ("B-11", struct.pack(">IIBBBBB", 2, 2, 3, 0, 0, 0, 0), "parse_failure:bit_depth"),
        ("B-12", struct.pack(">IIBBBBB", 2, 2, 8, 0, 1, 0, 0), "parse_failure:compression_method"),
        ("B-13", struct.pack(">IIBBBBB", 2, 2, 8, 0, 0, 1, 0), "parse_failure:filter_method"),
        ("B-14", struct.pack(">IIBBBBB", 2, 2, 8, 0, 0, 0, 2), "parse_failure:interlace_method"),
        ("B-15", struct.pack(">IIBBBBB", 16777217, 1, 8, 0, 0, 0, 0), "limit_exceeded:width"),
        ("B-16", struct.pack(">IIBBBBB", 1, 16777217, 8, 0, 0, 0, 0), "limit_exceeded:height"),
        ("B-17", struct.pack(">IIBBBBB", 65536, 65536, 8, 0, 0, 0, 0), "limit_exceeded:pixels"),
    ]
    for ficha, data_ihdr, refusal in [(n, d, r) for n, d, r in field_cases]:
        cases.append((ficha, None, [(b"IHDR", data_ihdr), (b"IDAT", stream), (b"IEND", b"")], refusal, 8, True))
    cases.append(("B-18", None, [(b"IHDR", ihdr_data(2, 2, 8, 3)), (b"PLTE", b""), (b"IDAT", stream),
                                 (b"IEND", b"")], "parse_failure:plte", "PLTE", True))
    cases.append(("B-19", None, [(b"IHDR", good), (b"IDAT", stream), (b"IEND", b"\x00")],
                  "parse_failure:iend", "IEND", True))
    cases.append(("B-20", None, [(b"IHDR", good), (b"IEND", b"")],
                  "parse_failure:image_data_missing", "IEND", True))
    cases.append(("B-21", None, [(b"IHDR", good), (b"IDAT", stream)],
                  "parse_failure:iend_missing", "END", True))
    for ficha, raw_file, parts, refusal, offset, verify in cases:
        if raw_file is not None:
            file_bytes, starts, idat = raw_file, [], None
            declared = 0
        else:
            file_bytes, starts = assemble_png(parts)
            declared = offset
            if offset == "PLTE":
                declared = first_start(starts, b"PLTE")
            elif offset == "IEND":
                declared = first_start(starts, b"IEND")
            elif offset == "END":
                declared = len(file_bytes)
        width = 2 if ficha not in ("B-15", "B-16", "B-17") else (16777217 if ficha == "B-15" else
                                                                  (1 if ficha == "B-16" else 65536))
        height = 2 if ficha not in ("B-15", "B-16", "B-17") else (1 if ficha == "B-15" else
                                                                   (16777217 if ficha == "B-16" else 65536))
        ct = 3 if ficha == "B-18" else (2 if ficha == "B-06" else 0)
        dec_add("walk-" + ficha.lower(), ficha, file_bytes, width, height, ct, 8, starts=starts,
                refusal=refusal, offset=declared, verify=verify)


def group_largest_ihdr():
    stored_empty = zlib_wrap(deflate_blocks([("stored", b"")]), b"")
    parts = [(b"IHDR", ihdr_data(INT31_MAX, INT31_MAX, 8, 6)), (b"IDAT", stored_empty), (b"IEND", b"")]
    file_bytes, starts = assemble_png(parts)
    dec_add("ihdr-maior-limites-padrao", "P-71", file_bytes, INT31_MAX, INT31_MAX, 6, 8, starts=starts,
            stream=stored_empty, refusal="limit_exceeded:width", offset=8, options="default")
    dec_add("ihdr-maior-limites-maximos", "P-71", file_bytes, INT31_MAX, INT31_MAX, 6, 8, starts=starts,
            stream=stored_empty, refusal="ok", offset=0, options=WIDEST)


def build_decode_rows():
    DEC_ROWS.clear()
    group_interlace_and_walk_winner()
    group_colour_and_label()
    group_trns()
    group_depth_scale()
    group_filter_byte()
    group_palette_index()
    group_data_hostile()
    group_adler()
    group_end_of_stream()
    group_work()
    group_walk()
    group_largest_ihdr()
    if len(DEC_ROWS) > CAP_DEC_COUNT:
        raise GeneratorError("decode family above the count cap")
    if len({row["name"] for row in DEC_ROWS}) != len(DEC_ROWS):
        raise GeneratorError("duplicate decode fixture name")
    biggest = max(len(row["file"]) for row in DEC_ROWS)
    if biggest > CAP_DEC_FILE_BYTES:
        raise GeneratorError("decode file of %d bytes above the cap" % biggest)
    most = max(len(row["samples"]) for row in DEC_ROWS)
    if most > CAP_DEC_SAMPLES:
        raise GeneratorError("decode samples above the cap")
    return DEC_ROWS


def legacy_digest_rows(png):
    return [(fx["name"], "%016x" % fnv1a64(expand_rgba8(fx["width"], fx["height"], fx["ct"], fx["bd"],
                                                        fx["samples"], fx["palette"], fx["trns"])))
            for fx in png]


def render_decode_inc(rows, legacy):
    parts = [SPDX, "// Generated by " + GENERATED_BY + ". Do not edit by hand.",
             "// Record type: tests/harness/png_decode_fixture.hpp.", ""]
    names = []
    for index, row in enumerate(rows):
        ident = "dec_%03d" % index
        names.append(ident)
        parts.append(array_text(8, ident + "_file", list(row["file"])))
        samples_name = ident + "_samples" if row["samples"] else "{}"
        if row["samples"]:
            parts.append(array_text(16, ident + "_samples", row["samples"]))
        palette_name = ident + "_palette" if row["palette"] else "{}"
        if row["palette"]:
            parts.append(array_text(8, ident + "_palette", row["palette"]))
        trns_name = ident + "_trns" if row["trns"] else "{}"
        if row["trns"]:
            parts.append(array_text(16, ident + "_trns", row["trns"]))
        digest = "0x%sull" % row["digest"] if row["digest"] != "-" else "0ull"
        parts.append(
            'inline constexpr png_decode_fixture %s = { "%s", %s_file, %d, %d, %d, %d, %s, %s, %s, %s, '
            '"%s", "%s", %d, %s, "%s", "%s", "%s" };\n'
            % (ident, row["name"], ident, row["width"], row["height"], row["ct"], row["bd"],
               samples_name, palette_name, trns_name, digest, row["group"], row["refusal"],
               row["offset"], "true" if row["verify"] else "false", row["options"], row["label"], row["zlib"]))
    parts.append("inline constexpr png_decode_fixture k_png_decode_fixtures[] = { %s };\n" % ", ".join(names))
    table = ["inline constexpr png_legacy_digest k_png_legacy_digests[] = {"]
    for name, digest in legacy:
        table.append("    { \"%s\", 0x%sull }," % (name, digest))
    table.append("};\n")
    parts.append("\n".join(table))
    return "\n".join(parts)


def render_decode_manifest(rows, legacy, zlib_version):
    lines = [MSPDX, "# Generated by " + GENERATED_BY + ". Do not edit by hand.",
             "zlib_runtime\t" + zlib_version]
    for index, row in enumerate(rows):
        source = png_source_digest(row) if row["samples"] else "-"
        file_sha = hashlib.sha256(row["file"]).hexdigest()
        lines.append("decode\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s" % (
            index, row["name"], row["group"], file_sha, source, row["digest"], row["refusal"],
            row["offset"], "verify" if row["verify"] else "no_verify", row["options"], row["label"],
            row["zlib"]))
    for name, digest in legacy:
        lines.append("digest\t%s\t%s" % (name, digest))
    return "\n".join(lines) + "\n"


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
    decode = build_decode_rows()
    if sum(len(row["file"]) for row in decode) == 0:
        raise GeneratorError("empty decode family")
    write_text(os.path.join(root, DEC_DIR, DEC_INC), render_decode_inc(decode, legacy_digest_rows(png)))
    write_text(os.path.join(root, DEC_DIR, DEC_MANIFEST),
               render_decode_manifest(decode, legacy_digest_rows(png), zlib_version))
    valid = sum(1 for fx in inflate if fx["rule"].startswith("valido"))
    print("png: fixtures=%d maior_arquivo_bytes=%d cap=%d" % (len(png), biggest_png, CAP_FIXTURE_BYTES))
    print("inflate: fixtures=%d validas=%d hostis=%d maior_fluxo_bytes=%d maior_saida_bytes=%d"
          % (len(inflate), valid, len(inflate) - valid, biggest_inflate, expected_max))
    print("decode: fixtures=%d maior_arquivo_bytes=%d digests_legados=%d"
          % (len(decode), max(len(row["file"]) for row in decode), len(png)))
    print("zlib oracle: %s" % zlib_version)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv))
    except GeneratorError as exc:
        print("hostile_kit_generate: FALHOU: %s" % exc, file=sys.stderr)
        sys.exit(1)
