<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->
<!-- Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md -->

# Auditoria de API: IMG-PNG-API, a leitura de PNG das ondas W-PNG-1 e W-PNG-2

**Natureza:** RASCUNHO do redator, os ajustes finais da segunda rodada: o texto da segunda rodada com as decisões tomadas sobre a revisão R2. Não há terceira rodada do ataque (GL-12): o líder mandou corrigir a frase do I-1 e aceitar, e o revisor confere só os trechos que mudaram (D-WP1-0040; a lista está na §11, tabela R2). Fica fora do repositório até o commit, que é de outro agente (ordem, §3 e §7).
**Redator:** `software-architect`, modelo `opus`, effort `max`. Revisor e quem fecha: ordem, §0.
**Ordens:** a régua, `.trabalho/wpng1/ordem-img-png-api.md` (CTO, 28/11/26 23:55); a errata, a seção R1 de `.trabalho/wpng1/api-png/decisao-cto-div.md` (CTO, 29/11/26 07:25); os ajustes finais, a seção R2 do mesmo arquivo (CTO, 29/11/26 08:17); a correção da ponte com lado zero, a seção R3 do mesmo arquivo (CTO, 29/11/26 16:44, D-WP1-0044); o rótulo, o passo e a ordem inteira da ponte, a seção R3b do mesmo arquivo (CTO, 29/11/26 17:19, D-WP1-0045); a errata R4, `.trabalho/wpng1/decisao-cto-fecho-api.md` (CTO, 03/12/26 21:47); a errata N4, `.trabalho/wpng1/errata-n4-api-png.md` (CTO, 04/12/26 09:03). **Molde:** `docs/auditoria-api-texture.md`.
**Insumos desta rodada:** a revisão `.trabalho/wpng1/api-png/revisao-r2.md` (REPROVADO na segunda rodada, por um IMPORTANTE residual, o I-1, e um COSMÉTICO); a seção R2 de `decisao-cto-div.md` (DIV-09 a DIV-12, e a retirada da justificativa do I-1); as respostas do líder D-WP1-0040 e D-WP1-0041, em `.trabalho/wpng1/decisoes-pos-0036.md`. Os insumos da segunda rodada continuam aplicados: `revisao-r1.md`, as seções DIV-02, DIV-06, DIV-07, DIV-08 e R1 de `decisao-cto-div.md`, e as decisões D-WP1-0037 e D-WP1-0038. O texto da segunda rodada está em `.trabalho/wpng1/api-png/auditoria-api-png.r2.md`, e o da primeira, em `auditoria-api-png.r1.md`. **Insumos da correção da ponte:** a conferência dos trechos, `revisao-r3-trechos.md` (NÃO ACEITO por um IMPORTANTE, o item 3a), e a seção R3 de `decisao-cto-div.md`; o texto de antes da correção está em `auditoria-api-png.r3.md`. **Insumos da R3b:** a conferência estreita da correção, `revisao-r3b.md`, que levou ao CTO o DIV-13 e o DIV-14, e a seção R3b de `decisao-cto-div.md`; o texto de antes está em `auditoria-api-png.r3b-antes.md`.
**Árvore lida:** `6bb46114` (ramo `onda-wpng1-png`). Desde o `91c0d71a`, que a segunda rodada leu, nada mudou em `include/`, `src/` nem `tests/`. Desde o `914fedf5`, da primeira rodada, `include/` e `tests/tools/` não mudaram, e o `42b8bf0e` mudou dois arquivos internos, `src/compression/deflate_format.hpp` e `tests/compression_format_test.cpp`, que o texto proposto não cita (§8, F1).
**Carimbos medidos:** [29/11/26 - 16:02:51] no início destes ajustes; [29/11/26 - 16:21:17] no fim da passada dos portões de colisão, de citação e de `noexcept` (`date` no início; o fim é a hora do último arquivo de saída, por `stat`). Na correção da ponte: [29/11/26 - 17:00:54] no início, por `date`; [29/11/26 - 17:04:20] no fim das provas sobre os cabeçalhos, a hora que o próprio script gravou (`r3bgates/inicio.txt`). Os portões da A3 rodaram depois, sobre o arquivo final (§8, F22). Na R3b: [29/11/26 - 17:27:26] no início, por `date`; [29/11/26 - 17:41:17] no fim das provas sobre os cabeçalhos, a hora que o próprio script gravou (`r3cgates/inicio.txt`). Os portões da A3 rodaram depois, sobre o arquivo final (§8, F23). Na errata R4: [03/12/26 - 22:06:03] no início, por `date`. Na errata N4: [04/12/26 - 11:24:57] no início, por `date`.

**Como este rascunho foi feito.** Os cabeçalhos da §2 são arquivos numa pasta de sonda fora do repositório, copiados para cá por script. O texto desta página é, byte a byte, o que passou pela compilação só de sintaxe, pelo `clang-format` da casa e pelos portões da §8. Uma fonte só, com marcas de fatia, gera as versões que importam: a que a `IMG-PNG-CHUNKS` publica, a de depois da `IMG-PNG`, a da W-PNG-1 completa e a da W-PNG-2. As referências `arquivo:NN` apontam para a linha do texto proposto da W-PNG-1 completa, salvo quando dizem W-PNG-2. Todas foram regeradas nesta rodada (§8, F17).

---

## 1. Veredito

Pendente da conferência do revisor sobre os trechos que mudaram nestes ajustes (§11, tabela R2). A segunda rodada reprovou por um IMPORTANTE residual (`revisao-r2.md`), e o líder escolheu corrigir a frase e aceitar, sem terceira rodada (D-WP1-0040). Nessa conferência, o revisor não aceitou um trecho, a ponte que aceitava lado zero (`revisao-r3-trechos.md`, item 3a). O CTO decidiu que ela recusa (`decisao-cto-div.md`, seção R3), e a conferência que falta é só desse trecho (§11, a correção da ponte). A conferência estreita da correção (`revisao-r3b.md`) achou mais duas recusas que `create_texture()` faz e a ponte não fazia, e uma ordem escrita sem caso que a provasse inteira. O CTO decidiu as duas na opção (A) (`decisao-cto-div.md`, seção R3b; §7.1, DIV-13 e DIV-14). Pela mesma seção, o main confere esse trecho por `grep`, e depois disso o texto fecha, sem rodada nova (GL-12). O veredito é do revisor (ordem, §3, item 1).

---

## 2. Texto proposto

Os seis cabeçalhos públicos e o acréscimo em `err_code.hpp`. O sexto cabeçalho, `png_text.hpp`, entrega o texto embutido no arquivo, por escolha do líder (D-WP1-0037, DIV-01): a escolha dele supera a contagem de cinco cabeçalhos da D-W8-1890. Para cada um: primeiro o texto que sai na W-PNG-1, inteiro; depois, em bloco separado, o **Acréscimo da W-PNG-2**, como diferença unificada contra o texto da W-PNG-1. Linha com `+` entra; linha com `-` sai. As únicas linhas que saem são as do entrelaçado, porque a recusa vira sucesso (D-W8-1874; resposta P2 do líder). Pela D-API-1, nenhum valor da W-PNG-2 é declarado antes da W-PNG-2.

**Quem publica cada linha.** Cada fatia publica só linhas verdadeiras no commit dela: nenhuma cita função que ainda não existe, nem teste que ainda não nasceu (D-W8-374). Toda fatia seguinte só acrescenta linhas inteiras; nenhuma linha publicada é reescrita dentro da W-PNG-1. A tabela de faixas abaixo de cada cabeçalho diz que linhas cada fatia publica. Com as opções em `png_info.hpp` (DIV-02, decisão do CTO), `png_decode.hpp` sai em duas fatias, e não mais em três.

| Fatia | Cabeçalhos que ela publica ou cresce |
|---|---|
| `IMG-PNG-CHUNKS` | `err_code.hpp` (o acréscimo inteiro); `png_color.hpp` e `png_text.hpp` (inteiros); `png_info.hpp`, menos as faixas das fatias abaixo |
| `IMG-PNG` | `png_decode.hpp`, menos uma faixa da `IMG-PNG-LOAD` e uma da `IMG-FUZZ`; três faixas de `png_info.hpp` |
| `IMG-PNG-LOAD` | `png_decode_owned.hpp` e `png_file.hpp` (inteiros); a faixa THE ONE-CALL FORMS de `png_decode.hpp` |
| `IMG-FUZZ` | uma frase em `png_decode.hpp` (ANY BYTES) e uma em `png_info.hpp` (WHATEVER THE BYTES): o fuzzer também alimenta as chamadas (K-2). Antes desta fatia o fuzzer não existe, e a frase seria falsa (D-W8-374). Por decisão do CTO (DIV-12, que supera a ordem, §3, item 4), a fatia sai em dois commits: o primeiro traz o fuzzer e é enviado; as duas frases entram só no segundo, depois que o fuzzer rodou ao menos uma vez no servidor, no CI real. O fuzzer prova a promessa de bytes quaisquer (Apêndice A, P-05) |
| `IMG-PNG-ADAM7`, `IMG-PNG-OUTPUTS` | os acréscimos da W-PNG-2 |

O apêndice "manifesto do texto público congelado" do molde não entra aqui: ele é gerado por `tools/auditoria_manifesto.py` no commit de fechamento da onda, sobre os cabeçalhos que então existirem.

### 2.1 `include/glintfx/image/png_decode.hpp` (novo)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/export.hpp>
#include <glintfx/image/png_info.hpp>

// image/png_decode.hpp - how this library decodes a PNG file that is already
// in memory into memory the caller owns, and hands the result to the
// texture.
//
// TWO CALLS, AND NO MEMORY ASKED FOR ON SUCCESS: first ask how much memory
// the image needs (gltfx_png_decode_sizes), then give that memory and decode
// into it (gltfx_png_decode). No call of this header asks for memory when it
// succeeds. An image larger than the limits is refused by the first call,
// before anyone gives it memory. On a refusal, the returned gltfx_err may
// ask for memory to carry its context (rejected_value() and byte_offset());
// without that memory it degrades to the code alone, and the call still
// returns (docs/api-conventions.md R3). No call ends the process. One
// exception, in a Debug build of the Microsoft library only (its iterator
// debugging on, the default of its Debug configuration): building that
// context can itself ask for memory inside a function that promised not to
// throw, and without that memory the process ends. It is a known defect of
// this library, the same for every refusal that carries a context
// (docs/api-conventions.md R3; ESCOPO.md, decisions 13 and 15).
// Proved by: png_decode_no_alloc_test (the global allocator is replaced and
// counts zero calls through every successful call of this header).
//
//     // `file` is the whole PNG file, as bytes.
//     const auto sizes = gltfx_png_decode_sizes(file, gltfx_png_output_format::rgba8);
//     if (sizes.has_error()) { /* see the refusals of each call below */ }
//     std::vector<std::byte> pixels(sizes.value().min_pixels_bytes);
//     std::vector<std::byte> scratch(sizes.value().min_scratch_bytes);
//     const gltfx_png_destination destination{
//         .output_format = gltfx_png_output_format::rgba8,
//         .pixels = pixels,
//         .bytes_per_row = sizes.value().min_bytes_per_row,
//         .scratch = scratch,
//     };
//     const auto decoded = gltfx_png_decode(file, destination);
//     if (decoded.has_value()) {
//         const auto view = gltfx_png_texture_view(decoded.value(), pixels);
//         // view.value() is the gltfx_image_view that create_texture() reads.
//     }
//
// THE COLOUR IS NEVER CHANGED: no gamma, no colour profile and no colour
// conversion is ever applied. Each pixel is only expanded to the output form
// (gltfx_png_output_format), and the label of gltfx_png_decoded says what
// the file declares about the bytes. What the file declares about colour,
// and which declaration decides, is read by image/png_color.hpp.
//
// ANY BYTES: whatever `file` holds, every call of this header ends in a
// success or in a refusal. It never reads outside `file`, never writes a
// byte the destination does not give it (gltfx_png_destination), and never
// ends the process (except as TWO CALLS says, in a Debug build of the
// Microsoft library). "Whatever `file` holds" is tested on many files, never
// on every one: the fixtures below, cut and changed byte by byte.
// A fuzzer, on the project's server, also feeds these calls files a machine
// makes.
// Proved by: png_hostile_sweep_test (every fixture cut at every byte, and
// each of its bytes replaced by fixed values, through every call of this
// header, under the address and undefined-behaviour sanitizers too).
//
// THE WORK of a call is at most proportional to the bytes of `file` plus the
// bytes the call writes, whatever the file holds: a long run of empty IDAT
// chunks costs its bytes and nothing more, and compressed data that would
// expand past the image is never decompressed.
// Proved by: png_decode_work_test (a work counter the library keeps for its
// tests, on hostile files).
//
// THE SAME EVERYWHERE: the same file, options and destination give the same
// bytes and the same result, or the same refusal, on every platform this
// library supports.
// Proved by: png_decode_parity_test (each fixture's output digest is written
// in the test, and the test runs on every target of the project's CI).
//
// THE ONE-CALL FORMS: image/png_decode_owned.hpp asks for the memory on your
// side of the library and decodes into it; platform/asset/png_file.hpp also
// reads the file from disk first.

// THREADS: the calls of this library that read a PNG (this header,
// image/png_info.hpp, image/png_color.hpp and image/png_text.hpp) keep no
// state between calls and share none. That is proved by construction, never
// by a test: no global or static variable that changes, a CRC table built at
// compile time, and all the state of a call on its stack or in the memory
// its caller gives it. So several may run at the same time on different
// threads, on the same `file` too, as long as no two of them are given
// memory to write that overlaps (pixels or scratch).

// Several threads that read and decode the same file at once each get the
// answer one thread alone gets.
// Proved by: png_decode_concurrent_test (one file read and decoded at once
// by several threads, each answer against the expected one).

namespace glintfx::image {

// The form in which gltfx_png_decode() writes each pixel.
//
// APPEND-ONLY (GODS_LAWS.md GL-26): a value is never renumbered nor reused,
// and later versions add values after the last one. Do not write a `switch`
// over this enum without a default: a value this build does not know is
// refused by name, never read as undefined behaviour
// (docs/api-conventions.md R4).
enum class gltfx_png_output_format : std::uint8_t {
    // Not a form. It is the value of a destination that does not say its
    // form, and it is refused by name (invalid_argument, rejected_value()
    // "output_format").
    unspecified = 0,
    // Four bytes per pixel, from any PNG: red, green, blue and alpha, in
    // that order, 8 bits each, alpha straight (not multiplied into the
    // colour). Each PNG becomes rgba8 so:
    //   - greyscale: red, green and blue all take the grey sample;
    //   - truecolour: red, green and blue as stored;
    //   - indexed: the PLTE entry the index names;
    //   - alpha: the stored alpha sample; for an image without an alpha
    //     channel, 255, except where the tRNS chunk says otherwise: in an
    //     indexed image, the alpha it gives each palette entry (255 for the
    //     entries it does not reach); in a greyscale or truecolour image,
    //     0 on every pixel whose stored samples equal the ones tRNS names
    //     (masked to the bit depth), compared before any rescaling. The
    //     colour of such a pixel is kept;
    //   - a 16-bit sample becomes 8 bits by the rounding formula of PNG 3,
    //     section 13.12: floor(sample * 255 / 65535 + 0.5);
    //   - a 1-, 2- or 4-bit sample is scaled to 0..255 exactly (times 255,
    //     85 or 17);
    //   - bKGD and sBIT change no pixel: the image is never drawn over the
    //     background (image/png_info.hpp), and every sample is rescaled
    //     from its full bit depth, never from the bits sBIT names
    //     (image/png_color.hpp).
    // Proved by: png_decode_parity_test (every colour type, bit depth and
    // filter, pixel by pixel against the pixels the fixture generator chose).
    // Proved by: png_depth_scale_test (every value of a 16-bit sample, and of
    // the 1-, 2- and 4-bit samples, against the formula).
    rgba8 = 1,
};

// The memory one decode needs, for one image in one output form. Each
// number is the SMALLEST that gltfx_png_decode() accepts; more is accepted.
struct gltfx_png_sizes {
    // Size of the image in pixels, as its IHDR chunk declares it.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Bytes of one row of output: width times the bytes of one pixel of
    // the output form (gltfx_png_output_format says how many). A destination
    // may use longer rows.
    std::size_t min_bytes_per_row = 0;
    // Bytes the pixels need at that row length: height * min_bytes_per_row.
    // With longer rows, they need height * bytes_per_row.
    std::size_t min_pixels_bytes = 0;
    // Bytes of working memory the decode needs (gltfx_png_destination).
    // Take it from here every time: what it holds, and so how many bytes it
    // takes, is the library's own business and can change between versions.
    std::size_t min_scratch_bytes = 0;
};

// Walks `file` (the whole PNG file) as image/png_info.hpp says (THE CHUNK
// WALK) and answers how much memory gltfx_png_decode() needs to write the
// image in `output_format`. Reads `file` only during this call and keeps
// nothing. The refusals, the first that applies wins (an argument refusal
// attaches no byte_offset(), which then reads 0, docs/api-conventions.md R4):
//   - every refusal of the chunk walk, with `options`;
//   - invalid_argument, rejected_value() "output_format": `output_format`
//     is unspecified, or a value this build does not know;
//   - unsupported, rejected_value() "interlace_method", byte_offset() at
//     IHDR: the image is interlaced (Adam7). This version decodes only
//     images that are not.
//   - limit_exceeded, rejected_value() "pixels": a byte count of the image
//     in this form does not fit in std::size_t.
// Proved by: png_decode_sizes_test (each refusal a file can reach, by name
// and in this order; the sizes of every colour type and bit depth) and
// png_byte_count_seam_test (the byte count that does not fit in std::size_t,
// on the count both calls share).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_sizes>
gltfx_png_decode_sizes(std::span<const std::byte> file, gltfx_png_output_format output_format,
                       const gltfx_png_read_options &options = {}) noexcept;

// Where gltfx_png_decode() writes, and in which form. The library writes
// into this memory only during the call and keeps no pointer to it.
struct gltfx_png_destination {
    // No default on purpose: the field must be written. `unspecified` is
    // refused by name.
    gltfx_png_output_format output_format = gltfx_png_output_format::unspecified;
    // The image, row after row from the top, each row from the left: row r
    // starts at byte r * bytes_per_row. At least height * bytes_per_row
    // bytes, sharing no byte with `file`.
    std::span<std::byte> pixels{};
    // Bytes from the start of one row to the start of the next, at least
    // min_bytes_per_row (gltfx_png_sizes). Of each row, only the first
    // min_bytes_per_row bytes are written; the rest of each row, and every
    // byte past height * bytes_per_row, are never written.
    std::size_t bytes_per_row = 0;
    // Working memory, at least min_scratch_bytes (gltfx_png_sizes), with any
    // alignment, sharing no byte with `file` nor with `pixels`. What it holds
    // before and after the call means nothing, so the same memory may serve
    // one decode after another.
    std::span<std::byte> scratch{};
};

// What a successful gltfx_png_decode() wrote.
struct gltfx_png_decoded {
    // Size of the image in pixels.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // As given in the destination.
    std::size_t bytes_per_row = 0;
    gltfx_png_output_format output_format = gltfx_png_output_format::unspecified;
    // For an rgba8 image, what the deciding colour declaration says of its
    // colour bytes (core/image_view.hpp): rgba8_linear_straight when the
    // colour chunk that decides declares linear light (image/png_color.hpp,
    // linear_declared), and rgba8_srgb_straight in every other case, a file
    // that declares nothing included. The label is read from the file; the
    // pixels are never converted to make it true.
    // Proved by: png_decode_label_test (each interpretation of
    // image/png_color.hpp, and the label it gives).
    gltfx_pixel_format pixel_format = gltfx_pixel_format::unspecified;
    // true: the checksum of the image data (Adler-32) was read and matched.
    // false: it was not checked, for one of two reasons: verify_checksums
    // was false, or the compressed data went on after the last row (the
    // decode stops at the last row, never decompresses the rest, and so
    // never reaches the checksum). Refuse the image yourself on false if
    // you need the check.
    bool zlib_checksum_checked = false;
};

// Decodes `file` (the whole PNG file) into `destination`, in the form
// destination.output_format. Reads `file` only during this call and keeps
// nothing. A success writes every row, from the top.
//
// THE IMAGE DATA is the content of the IDAT chunks, one after the other: a
// single zlib stream (RFC 1950) around deflate data (RFC 1951). Bytes after
// the end of that stream, in its last IDAT chunk or in IDAT chunks after it,
// are ignored (PNG 3, section 11.2.3); their checksums are still checked.
// When the stream holds more data after the last row, the decode stops at
// the last row, never decompresses the rest, and says so in
// zlib_checksum_checked.
//
// THE REFUSALS, the first that applies wins (an argument refusal attaches
// no byte_offset(), which then reads 0):
//   - every refusal of the chunk walk (image/png_info.hpp), with `options`;
//   - invalid_argument, rejected_value() "output_format": as in
//     gltfx_png_decode_sizes();
//   - unsupported, rejected_value() "interlace_method": as in
//     gltfx_png_decode_sizes();
//   - limit_exceeded, rejected_value() "pixels": as in
//     gltfx_png_decode_sizes();
//   - invalid_argument, rejected_value() "bytes_per_row": shorter than
//     min_bytes_per_row;
//   - invalid_argument, rejected_value() "pixels": shorter than
//     height * bytes_per_row, counted so that the product never wraps (a
//     bytes_per_row large enough to wrap it is refused too), or sharing a
//     byte with `file`;
//   - invalid_argument, rejected_value() "scratch": shorter than
//     min_scratch_bytes, or sharing a byte with `file` or with `pixels`;
//   - parse_failure, for the image data, with byte_offset() at the start of
//     the first IDAT chunk:
//       "zlib_header": the first two bytes break RFC 1950, section 2.2;
//       "zlib_dictionary": they ask for a preset dictionary, which PNG 3,
//         section 10.1, forbids;
//       "deflate_block_type": a block of the reserved type 3;
//       "deflate_stored_length": a stored block whose length and its
//         one's complement disagree;
//       "deflate_code_lengths": more than 286 literal/length or 30 distance
//         codes, a repeat with no code length before it or past the last one,
//         or a Huffman code that is over-full, incomplete outside the one case
//         RFC 1951 allows, or with no end-of-block code;
//       "deflate_symbol": a length code 286 or 287, or 284 with extra bits 31;
//       "deflate_distance": a distance code RFC 1951 does not define (30
//         and 31), or a distance that reaches back before the first byte;
//       "image_data_truncated": the data ends before the last row;
//       "filter_type": a row whose filter type is above 4 (PNG 3,
//         section 9.2);
//       "palette_index": an index of an indexed image at or past the end
//         of the palette (PNG 3, section 11.2.2);
//       "zlib_checksum": the stream ends with the last row and its
//         checksum does not match, while verify_checksums is true.
// After a refusal, no part of the destination is the image: rows may be
// partly written, and `scratch` means nothing. The bytes the call never
// writes (gltfx_png_destination) stay as they were, whatever happens.
// Proved by: png_byte_count_seam_test (the byte count that does not fit in
// std::size_t, on the count both calls share).
// Proved by: png_decode_arguments_test (each argument refusal by name and in
// this order, a height of 2 with a bytes_per_row of 2^63 and an empty
// `pixels` among them, and the bytes never written left as they were).
// Proved by: png_image_data_test (each image-data refusal, the ignored
// trailing bytes and the stream that goes on, each fixture with the verdict
// of an independent zlib decoder next to it).
// Proved by: png_stride_test (rows longer than the smallest, for every
// colour type and bit depth: the bytes past each row stay as they were).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_decoded>
gltfx_png_decode(std::span<const std::byte> file, const gltfx_png_destination &destination,
                 const gltfx_png_read_options &options = {}) noexcept;

// The bridge to the texture: a gltfx_image_view (core/image_view.hpp) of
// the pixels gltfx_png_decode() wrote, the form create_texture() of the 2D
// renderer reads. `pixels` is the destination's pixels; the view covers its
// first height * bytes_per_row bytes and carries the label of `decoded`.
// Nothing is copied: the view points into `pixels`, which must outlive it.
// The refusals, the first that applies wins:
//   - invalid_argument, rejected_value() "width" or "height": a side of
//     `decoded` is zero, refused by name in that order, as create_texture()
//     refuses it;
//   - invalid_argument, rejected_value() "output_format": `decoded` is not
//     rgba8, the only form a texture reads;
//   - invalid_argument, rejected_value() "pixel_format": the label of
//     `decoded` is unspecified, or a value this build does not know;
//   - invalid_argument, rejected_value() "bytes_per_row": shorter than
//     width * 4, the row of rgba8;
//   - invalid_argument, rejected_value() "pixels": `pixels` is shorter than
//     height * bytes_per_row, counted so that the product never wraps.
// Proved by: png_texture_view_test (the view of a decode is the one the
// texture accepts; each refusal by name and in this order, for every two
// refusals that one input can carry at once, a zero side, and a height of 2
// with a bytes_per_row of 2^63 and an empty `pixels` among them).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_image_view>
gltfx_png_texture_view(const gltfx_png_decoded &decoded,
                       std::span<const std::byte> pixels) noexcept;

} // namespace glintfx::image
```

**Faixas por fatia** (linhas do bloco acima):

- `IMG-PNG`: linhas 1 a 62, 65 a 80, 85 a 323.
- `IMG-PNG-LOAD`: linhas 81 a 84.
- `IMG-FUZZ`: linhas 63 a 64, no segundo commit da fatia, depois que o fuzzer rodou ao menos uma vez no servidor (DIV-12).

**Marca da B-32, fechada pela errata N4 (DIV-07, reserva do CTO):** a `IMG-INFLATE` mediu a cláusula "284 with the extra bits 31" da ficha "deflate_symbol" contra o oráculo, e o oráculo aceita: a fixture `hostil-284-com-extra-31` do kit sai `ok len=259` no `zlib` 1.3.1.zlib-ng (`tests/fixtures/inflate/manifest.txt`). O líder decidiu recusar, pelo texto estrito da RFC 1951 (D-WP1-0073): a tabela da §3.2.5 dá ao 284 os comprimentos de 227 a 257, e 227 mais 31 passa dela. A cláusula fica na ficha, agora em uma linha (`png_decode.hpp:271`), e o inflate recusa o código como "deflate_symbol". É o único caso do kit em que o oráculo aceita e nós recusamos: a divergência está declarada pelo nome no teste do kit e contada (D-WP1-0068). Recusar pode virar aceitar depois sem quebrar consumidor; o contrário quebraria. Nenhuma linha publicada foi reescrita.

**Acréscimo da W-PNG-2** (`IMG-PNG-OUTPUTS` acrescenta os formatos, a recusa de forma impossível e a exceção nomeada de THE SAME EVERYWHERE; `IMG-PNG-ADAM7` tira a recusa do entrelaçado e acrescenta a frase que o substitui):

```diff
--- a/include/glintfx/image/png_decode.hpp
+++ b/include/glintfx/image/png_decode.hpp
@@ -78,6 +78,13 @@
 // library supports.
 // Proved by: png_decode_parity_test (each fixture's output digest is written
 // in the test, and the test runs on every target of the project's CI).
+// The exception is the 16-bit forms (rgba16, gray16 and gray_alpha16): there
+// the sample values are the same everywhere, but each 16-bit value is in the
+// byte order of the machine, so the bytes are the same only between machines
+// of the same byte order.
+// Proved by: png_decode_parity_test (the 16-bit forms compared as
+// std::uint16_t values read on the machine, never as a digest of their raw
+// bytes).
 //
 // THE ONE-CALL FORMS: image/png_decode_owned.hpp asks for the memory on your
 // side of the library and decodes into it; platform/asset/png_file.hpp also
@@ -137,6 +144,36 @@
     // Proved by: png_depth_scale_test (every value of a 16-bit sample, and of
     // the 1-, 2- and 4-bit samples, against the formula).
     rgba8 = 1,
+    // Eight bytes per pixel, from any PNG: red, green, blue and alpha, 16
+    // bits each, in the byte order of the machine that runs the program (not
+    // the big-endian order the file stores), alpha straight. Each PNG becomes
+    // rgba16 as it becomes rgba8, except for the depth: a 16-bit sample is
+    // kept as stored, and a sample of fewer bits is scaled up by the formula
+    // of PNG 3, section 13.12, floor(sample * 65535 / largest + 0.5), where
+    // largest is the largest value of its depth (8 bits: times 257 exactly).
+    rgba16 = 2,
+    // One byte per pixel: the grey sample, rescaled as for rgba8. Only for a
+    // greyscale image, with or without alpha; neither the alpha channel nor
+    // tRNS is written.
+    gray8 = 3,
+    // Two bytes per pixel: the grey sample in 16 bits, in the byte order of
+    // the machine, scaled up as for rgba16. Only for a greyscale image; no
+    // alpha is written.
+    gray16 = 4,
+    // Two bytes per pixel: grey, then alpha, 8 bits each, the alpha straight
+    // and found as for rgba8 (the alpha channel, or tRNS). Only for a
+    // greyscale image.
+    gray_alpha8 = 5,
+    // Four bytes per pixel: grey, then alpha, 16 bits each, in the byte
+    // order of the machine, scaled as for rgba16. Only for a greyscale image.
+    gray_alpha16 = 6,
+    // One byte per pixel: the palette index as stored, widened to 8 bits
+    // when the file stores fewer. Only for an indexed image; the palette is
+    // in gltfx_png_info (image/png_info.hpp).
+    // Proved by: png_outputs_test (each form from every colour type and bit
+    // depth it accepts, against the pixels the generator chose; the byte
+    // order read from the target itself, never assumed).
+    index8 = 7,
 };
 
 // The memory one decode needs, for one image in one output form. Each
@@ -166,15 +203,21 @@
 //   - every refusal of the chunk walk, with `options`;
 //   - invalid_argument, rejected_value() "output_format": `output_format`
 //     is unspecified, or a value this build does not know;
-//   - unsupported, rejected_value() "interlace_method", byte_offset() at
-//     IHDR: the image is interlaced (Adam7). This version decodes only
-//     images that are not.
+//   - invalid_argument, rejected_value() "output_format": a form this image
+//     cannot take: gray8, gray16, gray_alpha8 or gray_alpha16 for an image
+//     that is not greyscale, or index8 for an image that is not indexed;
 //   - limit_exceeded, rejected_value() "pixels": a byte count of the image
 //     in this form does not fit in std::size_t.
+// An interlaced image (Adam7, PNG 3, section 8.1) is decoded like any other:
+// the destination receives the whole image, row after row from the top,
+// never the passes.
 // Proved by: png_decode_sizes_test (each refusal a file can reach, by name
 // and in this order; the sizes of every colour type and bit depth) and
 // png_byte_count_seam_test (the byte count that does not fit in std::size_t,
 // on the count both calls share).
+// Proved by: png_adam7_test (every size from 1 x 1 to 33 x 33, in every
+// colour type and bit depth: the same pixels as the image stored without
+// interlacing).
 [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_sizes>
 gltfx_png_decode_sizes(std::span<const std::byte> file, gltfx_png_output_format output_format,
                        const gltfx_png_read_options &options = {}) noexcept;
@@ -217,6 +260,11 @@
     // pixels are never converted to make it true.
     // Proved by: png_decode_label_test (each interpretation of
     // image/png_color.hpp, and the label it gives).
+    // For any other form, unspecified: none of them is a form a texture
+    // reads, and image/png_color.hpp says what the file declares of their
+    // colour.
+    // Proved by: png_outputs_test (no label on the forms a texture does not
+    // read).
     gltfx_pixel_format pixel_format = gltfx_pixel_format::unspecified;
     // true: the checksum of the image data (Adler-32) was read and matched.
     // false: it was not checked, for one of two reasons: verify_checksums
@@ -244,8 +292,8 @@
 //   - every refusal of the chunk walk (image/png_info.hpp), with `options`;
 //   - invalid_argument, rejected_value() "output_format": as in
 //     gltfx_png_decode_sizes();
-//   - unsupported, rejected_value() "interlace_method": as in
-//     gltfx_png_decode_sizes();
+//   - invalid_argument, rejected_value() "output_format", for a form this
+//     image cannot take: as in gltfx_png_decode_sizes();
 //   - limit_exceeded, rejected_value() "pixels": as in
 //     gltfx_png_decode_sizes();
 //   - invalid_argument, rejected_value() "bytes_per_row": shorter than
```

### 2.2 `include/glintfx/image/png_info.hpp` (novo)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

// image/png_info.hpp - what a PNG file says about its image, read without
// decoding a pixel: size, bit depth, colour type, interlacing, animation,
// background colour, the physical size of a pixel, and how many chunks the
// library dropped or did not read; and the options every call of this
// library that reads a PNG takes (gltfx_png_read_options).
//
// THE CHUNK WALK. Every call of this library that reads a PNG first walks
// the whole file the same way, chunk after chunk, from the signature to the
// IEND chunk, with the options it was given (gltfx_png_read_options), and
// stops at the first refusal. The walk reads no image data (the compressed
// rows of the IDAT chunks).
// The same file with the same options gets the same refusal from each of
// those calls (gltfx_png_read_info, gltfx_png_read_color,
// gltfx_png_read_text, gltfx_png_decode_sizes and gltfx_png_decode): the
// same code, the same rejected_value() and the same byte_offset().
// Proved by: png_walk_parity_test (each hostile fixture through every call
// that reads a PNG: the same refusal from each).
//
// THE REFUSALS OF THE WALK, in the order the walk meets them. byte_offset()
// is the start of the chunk at fault (the first byte of its length field)
// unless said otherwise.
//   - parse_failure, "signature": `file` is shorter than 8 bytes, or does
//     not start with the PNG signature (PNG 3, section 5.2). byte_offset()
//     is 0, which reads the same as no byte_offset() attached
//     (docs/api-conventions.md R4); the code and "signature" together say
//     which refusal it is.
//   Then, for each chunk in file order:
//   - parse_failure, "chunk_length": its length is above 2147483647 (PNG 3,
//     section 5.3), or the chunk (12 bytes plus its length) does not fit in
//     what is left of `file`;
//   - parse_failure, "chunk_type": a byte of its type is not an ASCII letter
//     (PNG 3, section 5.3);
//   - parse_failure, "chunk_crc": it is critical and its checksum is wrong,
//     while verify_checksums is true;
//   - unsupported, "critical_chunk": it is critical (the first letter of its
//     type is upper case) and it is not IHDR, PLTE, IDAT nor IEND, so the
//     image holds information this library cannot interpret (PNG 3, section
//     13.1). The CgBI chunk some Apple tools write is such a chunk;
//   - parse_failure, "chunk_order": a chunk out of its place (PNG 3, section
//     5.6): the first chunk is not IHDR, even an ancillary one with a wrong
//     checksum; a second IHDR or PLTE; a PLTE after an IDAT; an IDAT after a
//     run of IDAT chunks that another chunk ended;
//   - for IHDR (PNG 3, section 11.2.1), in this order: parse_failure "ihdr"
//     (its data is not 13 bytes), "width" then "height" (0, or above
//     2147483647), "color_type" (not 0, 2, 3, 4 nor 6), "bit_depth" (a depth
//     that colour type does not allow), "compression_method" then
//     "filter_method" (not 0), "interlace_method" (neither 0 nor 1); then
//     limit_exceeded "width", then "height", then "pixels" (above max_width,
//     max_height or max_pixels of gltfx_png_read_options);
//   - parse_failure, "plte" (PNG 3, section 11.2.2): its data is empty or
//     not a multiple of 3 bytes; it holds more than 256 entries, or, in an
//     indexed image, more than its bit depth can index; it appears in a
//     greyscale image; or an indexed image reaches its first IDAT with no
//     PLTE before it (byte_offset() is then that IDAT);
//   - parse_failure, "iend": the IEND chunk carries data;
//   - parse_failure, "image_data_missing": IEND comes before any IDAT
//     (byte_offset() is IEND).
//   And when `file` ends:
//   - parse_failure, "iend_missing": `file` ends after the signature or a
//     whole chunk and IEND was never met; byte_offset() is the size of `file`.
// Nothing after IEND is read.
// Proved by: png_chunk_walk_test (each refusal of the walk, by code,
// rejected_value() and byte_offset(); the signature wrong at each byte).
// Proved by: png_ihdr_test (every pair of colour type and bit depth byte
// values: exactly the combinations PNG 3 allows pass, and each other pair is
// refused by the right name).
//
// ANCILLARY CHUNKS (the first letter of the type is lower case) never refuse
// the file (PNG 3, section 13.1), unless one comes before IHDR ("chunk_order",
// above). Each one is kept, dropped or not read, and each one that is dropped
// or not read counts once, in one counter of gltfx_png_info:
//   - dropped because its checksum is wrong, while verify_checksums is true:
//     ancillary_dropped_bad_crc;
//   - not read, because this version does not read its type, known to
//     PNG 3 or not: ancillary_not_read. This version reads tRNS, bKGD, pHYs,
//     the colour chunks of image/png_color.hpp (cICP, iCCP, sRGB, gAMA,
//     cHRM, sBIT, mDCV and cLLI), the text chunks of image/png_text.hpp
//     (tEXt, zTXt and iTXt), acTL, and the fcTL chunk that comes before the
//     first IDAT after an acTL that was kept. It reads no frame: an fcTL
//     after the first IDAT, and an fdAT, that keep their rules below are
//     counted here too;
//   - dropped because it breaks a rule below, one of image/png_color.hpp for
//     the colour chunks, or one of image/png_text.hpp for the text chunks:
//     out of its place, a repeat of a chunk that may appear once, or a
//     length or content PNG 3 does not allow: ancillary_dropped_malformed.
// A dropped chunk is read as if it were not in the file.
//   - tRNS (PNG 3, section 11.3.1.1): once, before the first IDAT and,
//     when the file has a PLTE, after it; never in an image with an alpha
//     channel; in an indexed image, 1 byte per palette entry, no more than
//     the palette holds; in a greyscale image, 2 bytes, in a truecolour one,
//     6. The bits of a sample above the bit depth are set to 0 before use.
//   - bKGD (PNG 3, section 11.3.4.1): once, before the first IDAT and, when
//     the file has a PLTE, after it; in an indexed image, 1 byte, an index
//     below the number of PLTE entries; in a greyscale image, with or
//     without alpha, 2 bytes; in a truecolour one, with or without alpha, 6.
//     The bits of a sample above the bit depth are set to 0, as for tRNS.
//   - pHYs (PNG 3, section 11.3.4.3): once, before the first IDAT, 9 bytes,
//     with the unit 0 or 1; the pixels per unit are kept as stored, 0
//     included.
//   - acTL (PNG 3, section 11.3.6.1): once, before the first IDAT, 8 bytes,
//     declaring at least one frame.
//   - fcTL before the first IDAT (PNG 3, section 11.3.6.2): once, 26 bytes,
//     sequence number 0, the width and height of IHDR, offsets 0, a dispose
//     operation from 0 to 2 and a blend operation 0 or 1.
//   - fcTL after the first IDAT (PNG 3, section 11.3.6.2): only after an
//     acTL that was kept; 26 bytes; a dispose operation from 0 to 2 and a
//     blend operation 0 or 1; the frame inside the image IHDR declares: its
//     x offset plus its width at most the width of IHDR, and its y offset
//     plus its height at most the height of IHDR, summed without wrapping.
//   - fdAT (PNG 3, section 11.3.6.3): only after the first IDAT and after
//     an acTL that was kept; at least 4 bytes, its sequence number.
// This version does not check the sequence numbers of fcTL and fdAT, nor
// the frames against the number acTL declares.
// Proved by: png_ancillary_test (each rule broken once: dropped and counted
// in the right counter; the tRNS before PLTE and the tRNS longer than the
// palette among them; each checksum damaged once).
//
// WHATEVER THE BYTES: gltfx_png_read_info(), gltfx_png_read_color()
// (image/png_color.hpp) and gltfx_png_read_text() (image/png_text.hpp) end
// in a success or in a refusal whatever `file` holds. They never read
// outside `file` and never end the process, and their work is at most
// proportional to the bytes of `file`. On success they ask for no memory; on
// a refusal, the returned gltfx_err may ask for memory to carry its context
// (rejected_value() and byte_offset()), and without that memory it degrades
// to the code alone (docs/api-conventions.md R3). One exception, in a Debug
// build of the Microsoft library only (its iterator debugging on, the
// default of its Debug configuration): building that context can itself ask
// for memory inside a function that promised not to throw, and without that
// memory the process ends. It is a known defect of this library, the same
// for every refusal that carries a context (docs/api-conventions.md R3;
// ESCOPO.md, decisions 13 and 15). The same file and options give the same
// answer on every platform this library supports.
// "Whatever `file` holds" is tested on many files, never on every one: the
// fixtures below, cut and changed byte by byte.
// A fuzzer, on the project's server, also feeds them files a machine makes.
// Proved by: png_hostile_sweep_test (every fixture cut at every byte, and
// each of its bytes replaced by fixed values, under the address and
// undefined-behaviour sanitizers too).
// Proved by: png_read_no_alloc_test (the global allocator is replaced and
// counts zero calls through every successful read).
// Proved by: png_chunk_walk_test (a work counter on a long run of empty
// chunks; the expected answers are written in the test, which runs on every
// target of the project's CI).

namespace glintfx::image {

// THE DEFAULT LIMITS. A PNG may declare up to 2147483647 pixels per side
// (PNG 3, section 11.2.1). Unless told otherwise, every call of this library
// that reads a PNG refuses an image wider or taller than
// gltfx_png_default_max_side (2^24), or with more pixels in total than
// gltfx_png_default_max_pixels (2^28: 16384 x 16384, which is 1 GiB of
// 8-bit RGBA). The limits guard the memory of whoever decodes: this library
// asks for none, but whoever decodes does, and a file of a few bytes can
// declare an enormous image.
inline constexpr std::uint32_t gltfx_png_default_max_side = 16777216U;
inline constexpr std::uint64_t gltfx_png_default_max_pixels = 268435456U;

// How every call of this library that reads a PNG reads it. No value of
// these fields is refused: max_width 0, for instance, refuses every image.
// The limits are checked as soon as the IHDR chunk is read, before the rest
// of the file.
// Proved by: png_read_options_test (the defaults, and each limit at its
// value and one past it).
struct gltfx_png_read_options {
    // Widest image accepted, in pixels. A wider one is refused as
    // limit_exceeded, rejected_value() "width". A value above 2147483647
    // works as 2147483647, the widest a PNG can be.
    std::uint32_t max_width = gltfx_png_default_max_side;
    // Tallest image accepted, the same way: rejected_value() "height".
    std::uint32_t max_height = gltfx_png_default_max_side;
    // Most pixels in total, width x height, counted in 64 bits so that it
    // never wraps: rejected_value() "pixels".
    std::uint64_t max_pixels = gltfx_png_default_max_pixels;
    // true: the checksum of every chunk (CRC-32, PNG 3 section 5.3) is
    // checked. A wrong one in a critical chunk (IHDR, PLTE, IDAT, IEND)
    // refuses the file as parse_failure, rejected_value() "chunk_crc"; in an
    // ancillary chunk, that chunk is dropped and counted (ANCILLARY CHUNKS,
    // above).
    // The decode checks the checksum of the image data too (Adler-32,
    // RFC 1950): a wrong one refuses it ("zlib_checksum").
    // false: no checksum is checked, which is faster, and a damaged chunk is
    // read as it is.
    bool verify_checksums = true;
};

// The colour type of IHDR. Each value is the byte the file stores (PNG 3,
// section 11.2.1).
enum class gltfx_png_color_type : std::uint8_t {
    // Greyscale: one grey sample per pixel.
    gray = 0,
    // Truecolour: red, green and blue samples.
    rgb = 2,
    // Indexed-colour: one index per pixel into the palette (PLTE).
    indexed = 3,
    // Greyscale with alpha.
    gray_alpha = 4,
    // Truecolour with alpha.
    rgba = 6,
};

// The interlace method of IHDR. Each value is the byte the file stores.
enum class gltfx_png_interlace : std::uint8_t {
    // Rows stored from the top, one after the other.
    none = 0,
    // Adam7: the rows stored in seven passes (PNG 3, section 8.1).
    adam7 = 1,
};

// bKGD as stored (PNG 3, section 11.3.4.1), at the bit depth of the image,
// never rescaled; the bits above the bit depth are set to 0. Only the
// fields of the colour type are written; the others stay 0. This library
// never draws the image over it: no pixel it writes depends on it.
struct gltfx_png_background {
    // Colour types 0 and 4.
    std::uint16_t gray = 0;
    // Colour types 2 and 6.
    std::uint16_t red = 0;
    std::uint16_t green = 0;
    std::uint16_t blue = 0;
    // Colour type 3: the palette entry.
    std::uint8_t palette_index = 0;
};

// The unit of pHYs (PNG 3, section 11.3.4.3). Each value is the byte the
// file stores.
enum class gltfx_png_physical_unit : std::uint8_t {
    // Only the aspect ratio is known.
    unknown = 0,
    metre = 1,
};

// pHYs as stored: how many pixels fit in one unit, along x and along y.
struct gltfx_png_physical_dimensions {
    std::uint32_t pixels_per_unit_x = 0;
    std::uint32_t pixels_per_unit_y = 0;
    gltfx_png_physical_unit unit = gltfx_png_physical_unit::unknown;
};

// LAYOUT IS THE CONTRACT (GODS_LAWS.md GL-19): later versions add fields
// only at the end of this struct, and adding one changes its size, an ABI
// change. Before 1.0 (SOVERSION 0, GODS_LAWS.md GL-26) that is allowed and
// is announced by the version.
struct gltfx_png_info {
    // Size of the image in pixels: 1 to 2147483647 each.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Bits per sample as stored: 1, 2, 4, 8 or 16. In an indexed image,
    // the bits of each index; the palette itself has 8 bits per channel.
    std::uint8_t bit_depth = 0;
    gltfx_png_color_type color_type = gltfx_png_color_type::gray;
    gltfx_png_interlace interlace = gltfx_png_interlace::none;
    // ANIMATION (APNG, PNG 3, section 4.9). This version decodes only the
    // static image, the one in the IDAT chunks, and reads no frame.
    // true: an acTL chunk was kept before the first IDAT, so the file is an
    // animated PNG.
    bool is_animated = false;
    // true: an fcTL chunk was kept before the first IDAT, so the static image
    // is also the first frame of the animation (PNG 3, section 4.9.1).
    // false: the static image is not part of the animation, or the file is
    // not animated.
    bool static_image_is_first_frame = false;
    // The number of frames the acTL chunk declares; 0 when the file is not
    // animated. This version does not check the frames against it.
    std::uint32_t animation_frame_count = 0;
    // bKGD and pHYs, each when kept (ANCILLARY CHUNKS, above). has_...
    // false: the chunk was absent or dropped, and the field after it stays
    // zero. No pixel this library writes depends on either.
    bool has_background = false;
    gltfx_png_background background{};
    bool has_physical_dimensions = false;
    gltfx_png_physical_dimensions physical_dimensions{};
    // THE COUNTERS (ANCILLARY CHUNKS, above). Whoever needs every chunk
    // intact refuses the file when one of them is not 0.
    std::uint64_t ancillary_dropped_bad_crc = 0;
    std::uint64_t ancillary_dropped_malformed = 0;
    std::uint64_t ancillary_not_read = 0;
};

// Walks `file` (the whole PNG file), as THE CHUNK WALK above says, and
// answers what it says about the image. Reads `file` only during this call
// and keeps nothing. Refused exactly as the walk refuses.
// A success does not promise that the decode succeeds: the image data is
// read only by gltfx_png_decode(). With the same options, the decode can
// only add refusals of its output form, of its destination and of the image
// data.
// This version also refuses an interlaced image there (image/png_decode.hpp).
// Proved by: png_info_test (each field read back from fixtures whose values
// the generator chose, bKGD in each colour type and pHYs in both units among
// them; the layout of the struct pinned field by field).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_info>
gltfx_png_read_info(std::span<const std::byte> file,
                    const gltfx_png_read_options &options = {}) noexcept;

} // namespace glintfx::image
```

**Faixas por fatia:**

- `IMG-PNG-CHUNKS`: linhas 1 a 21, 28 a 144, 146 a 188, 191 a 291, 297 a 304.
- `IMG-PNG`: linhas 22 a 27, 189 a 190, 292 a 296.
- `IMG-FUZZ`: linha 145, no segundo commit da fatia, depois que o fuzzer rodou ao menos uma vez no servidor (DIV-12).

**Acréscimo da W-PNG-2** (`IMG-PNG-OUTPUTS` acrescenta a paleta no fim da informação, depois dos contadores; `IMG-PNG-ADAM7` tira a frase do entrelaçado):

```diff
--- a/include/glintfx/image/png_info.hpp
+++ b/include/glintfx/image/png_info.hpp
@@ -1,10 +1,12 @@
 // SPDX-License-Identifier: AGPL-3.0-or-later
 #pragma once
 
+#include <array>
 #include <cstddef>
 #include <cstdint>
 #include <span>
 
+#include <glintfx/core/color.hpp>
 #include <glintfx/core/err.hpp>
 #include <glintfx/export.hpp>
 
@@ -284,6 +286,16 @@
     std::uint64_t ancillary_dropped_bad_crc = 0;
     std::uint64_t ancillary_dropped_malformed = 0;
     std::uint64_t ancillary_not_read = 0;
+    // THE PALETTE: the PLTE entries in order, for an image that has a PLTE
+    // (an indexed one, or a truecolour one with a suggested palette);
+    // palette_entries is 0 for the others. The alpha of each entry comes
+    // from tRNS in an indexed image (255 for the entries tRNS does not
+    // reach), and is 255 in the others. An index8 decode
+    // (image/png_decode.hpp) writes indexes into this palette.
+    // Proved by: png_palette_info_test (palettes of every length the bit
+    // depths allow, with tRNS shorter than, and as long as, the palette).
+    std::uint32_t palette_entries = 0;
+    std::array<gltfx_rgba8, 256> palette{};
 };
 
 // Walks `file` (the whole PNG file), as THE CHUNK WALK above says, and
@@ -293,7 +305,6 @@
 // read only by gltfx_png_decode(). With the same options, the decode can
 // only add refusals of its output form, of its destination and of the image
 // data.
-// This version also refuses an interlaced image there (image/png_decode.hpp).
 // Proved by: png_info_test (each field read back from fixtures whose values
 // the generator chose, bKGD in each colour type and pHYs in both units among
 // them; the layout of the struct pinned field by field).
```

### 2.3 `include/glintfx/image/png_color.hpp` (novo)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>
#include <glintfx/image/png_info.hpp>

// image/png_color.hpp - what a PNG file declares about its colour, and which
// declaration decides. This library never converts colour: this header says
// what the file declares, so that you can convert the pixels yourself, or
// refuse the file.
//
// THE COLOUR CHUNKS this version reads are cICP, iCCP, sRGB, gAMA and cHRM
// (PNG 3, section 11.3.2). When more than one is kept, the one with the
// lowest priority number decides (PNG 3, section 4.3): cICP (1), iCCP (2),
// sRGB (3), then cHRM and gAMA together (4). The others stay readable here
// and decide nothing. It also reads sBIT, mDCV and cLLI (PNG 3, sections
// 11.3.2.4, 11.3.2.7 and 11.3.2.8), which decide nothing: they never change
// deciding_chunk, interpretation nor the label of the pixels, and no pixel
// this library writes depends on them. Each one is kept only when it comes
// before PLTE and before the first IDAT, appears once, and keeps its rule
// below; otherwise it is dropped and counted (image/png_info.hpp, ANCILLARY
// CHUNKS).
//   - cICP (section 11.3.2.6): 4 bytes; matrix coefficients 0, since RGB is
//     the only colour model of PNG; video full range flag 0 or 1, the only
//     values it defines (another one is unexpected, section 13.2).
//   - iCCP (section 11.3.2.3): a profile name of 1 to 79 bytes, each a
//     printable Latin-1 character or a space, with no space at either end
//     and no two spaces in a row; then a zero byte; then compression method
//     0; then the compressed profile, to the end of the chunk.
//   - sRGB (section 11.3.2.5): 1 byte, a rendering intent from 0 to 3.
//   - gAMA (section 11.3.2.2): 4 bytes.
//   - cHRM (section 11.3.2.1): 32 bytes.
//   - sBIT (section 11.3.2.4): 1 byte in a greyscale image, 2 in a greyscale
//     one with alpha, 3 in a truecolour or an indexed one, 4 in a truecolour
//     one with alpha; each from 1 to the sample depth, which is 8 in an
//     indexed image.
//   - mDCV (section 11.3.2.7): 24 bytes. It is also dropped when no cICP
//     was kept by the first IDAT, since PNG 3 says a cICP chunk must
//     accompany it; a cICP dropped by its own rule takes the mDCV with it.
//   - cLLI (section 11.3.2.8): 8 bytes; a value 0, which PNG 3 reads as
//     unknown, is kept as stored.
// Nothing is decompressed: the colour profile of iCCP is handed over as the
// file stores it.
// Proved by: png_color_test (every colour chunk alone, and every pair of
// them: which one decides and what it means; sBIT, mDCV and cLLI read back
// with the values the generator chose; each rule above broken once, dropped
// and counted).

namespace glintfx::image {

// Which colour chunk decides (PNG 3, section 4.3).
enum class gltfx_png_color_chunk : std::uint8_t {
    // No colour chunk was kept.
    none = 0,
    // cICP decides (priority 1).
    cicp = 1,
    // iCCP decides (priority 2).
    iccp = 2,
    // sRGB decides (priority 3).
    srgb = 3,
    // cHRM, gAMA, or the two together, decide (they share priority 4).
    chrm_and_gama = 4,
};

// What the deciding chunk declares, read by this library. It is a reading
// of the file, never a conversion of the pixels.
enum class gltfx_png_color_interpretation : std::uint8_t {
    // No colour chunk was kept. PNG 3 names no default (section 6.1 calls
    // such samples device-dependent); this library reads them as sRGB.
    srgb_assumed = 0,
    // sRGB decides; or cICP decides with colour primaries 1, transfer
    // function 13, matrix coefficients 0 and video full range flag 1, the
    // sRGB code points of ITU-T H.273.
    srgb_declared = 1,
    // The light is linear: cICP decides with transfer function 8 (linear,
    // ITU-T H.273); or cHRM and gAMA decide and gAMA is kept with the value
    // 100000 (a gamma of 1.0).
    linear_declared = 2,
    // Any other declaration: iCCP decides (this library does not open the
    // profile); cICP decides with other code points; cHRM decides without
    // gAMA; gAMA decides with another value.
    other_declared = 3,
};

// The rendering intent of the sRGB chunk (PNG 3, section 11.3.2.5).
enum class gltfx_png_rendering_intent : std::uint8_t {
    perceptual = 0,
    relative_colorimetric = 1,
    saturation = 2,
    absolute_colorimetric = 3,
};

// The four bytes of cICP, as stored: code points of ITU-T H.273.
struct gltfx_png_cicp {
    std::uint8_t color_primaries = 0;
    std::uint8_t transfer_function = 0;
    std::uint8_t matrix_coefficients = 0;
    std::uint8_t video_full_range_flag = 0;
};

// The iCCP chunk, as stored. Both views point into `file` and are valid
// only while the bytes of `file` are.
struct gltfx_png_iccp {
    // The profile name: Latin-1 bytes as stored, without the zero byte that
    // ends it.
    std::string_view profile_name{};
    // The ICC profile, still compressed (zlib, RFC 1950): the library never
    // decompresses it. Whoever decompresses it caps the size of the result:
    // a few compressed bytes can expand to a very large profile.
    std::span<const std::byte> compressed_profile{};
};

// The cHRM chunk, as stored: each value is a CIE 1931 x or y chromaticity
// times 100000 (PNG 3, section 11.3.2.1).
struct gltfx_png_chromaticities {
    std::uint32_t white_point_x = 0;
    std::uint32_t white_point_y = 0;
    std::uint32_t red_x = 0;
    std::uint32_t red_y = 0;
    std::uint32_t green_x = 0;
    std::uint32_t green_y = 0;
    std::uint32_t blue_x = 0;
    std::uint32_t blue_y = 0;
};

// sBIT as stored (PNG 3, section 11.3.2.4): how many bits of each sample
// were significant in the source. 0 for a channel the colour type does not
// have. In an indexed image, red, green and blue are those of the palette.
// No sample this library writes is rescaled by it: it rescales from the
// full bit depth.
struct gltfx_png_significant_bits {
    std::uint8_t gray = 0;
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    std::uint8_t alpha = 0;
};

// mDCV as stored (PNG 3, section 11.3.2.7). The scale is in each name,
// because it is not the scale of cHRM.
struct gltfx_png_mastering_display {
    std::uint16_t red_x_times_50000 = 0;
    std::uint16_t red_y_times_50000 = 0;
    std::uint16_t green_x_times_50000 = 0;
    std::uint16_t green_y_times_50000 = 0;
    std::uint16_t blue_x_times_50000 = 0;
    std::uint16_t blue_y_times_50000 = 0;
    std::uint16_t white_point_x_times_50000 = 0;
    std::uint16_t white_point_y_times_50000 = 0;
    // cd/m2 times 10000.
    std::uint32_t max_luminance_times_10000 = 0;
    std::uint32_t min_luminance_times_10000 = 0;
};

// cLLI as stored (PNG 3, section 11.3.2.8): cd/m2 times 10000; 0 means
// unknown, as PNG 3 says.
struct gltfx_png_content_light_level {
    std::uint32_t max_content_light_level_times_10000 = 0;
    std::uint32_t max_frame_average_light_level_times_10000 = 0;
};

// What the file declares about colour. LAYOUT IS THE CONTRACT, as for
// gltfx_png_info (image/png_info.hpp): fields are only added at the end.
struct gltfx_png_color {
    gltfx_png_color_chunk deciding_chunk = gltfx_png_color_chunk::none;
    gltfx_png_color_interpretation interpretation = gltfx_png_color_interpretation::srgb_assumed;
    // Each colour chunk that was kept, and what it holds. has_... false: the
    // chunk was absent or dropped, and the field after it stays zero.
    bool has_cicp = false;
    gltfx_png_cicp cicp{};
    bool has_iccp = false;
    gltfx_png_iccp iccp{};
    bool has_srgb = false;
    gltfx_png_rendering_intent srgb_rendering_intent = gltfx_png_rendering_intent::perceptual;
    bool has_gama = false;
    // gAMA as stored: the gamma times 100000 (PNG 3, section 11.3.2.2).
    std::uint32_t gamma_times_100000 = 0;
    bool has_chrm = false;
    gltfx_png_chromaticities chromaticities{};
    // sBIT, mDCV and cLLI, the same way. They decide nothing, and no pixel
    // this library writes depends on them.
    bool has_sbit = false;
    gltfx_png_significant_bits significant_bits{};
    bool has_mdcv = false;
    gltfx_png_mastering_display mastering_display{};
    bool has_clli = false;
    gltfx_png_content_light_level content_light_level{};
};

// Walks `file` (the whole PNG file) as THE CHUNK WALK of image/png_info.hpp
// says, and answers what it declares about colour. Reads `file` only during
// this call; the views in `iccp` point into `file` and are valid only while
// its bytes are. Refused exactly as the walk refuses. Memory, work and
// hostile bytes: as image/png_info.hpp says (WHATEVER THE BYTES).
// Proved by: png_color_test (which chunk decides, and what it declares).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_color>
gltfx_png_read_color(std::span<const std::byte> file,
                     const gltfx_png_read_options &options = {}) noexcept;

} // namespace glintfx::image
```

**Faixas por fatia:**

- `IMG-PNG-CHUNKS`: linhas 1 a 206.

**Acréscimo da W-PNG-2:** nenhum.

### 2.4 `include/glintfx/image/png_text.hpp` (novo)

O texto da opção (a) do DIV-01, que o líder escolheu (*"Contar, reservar e receber (Recomendado)"*), com uma troca: o `#include` passa de `png_decode.hpp` a `png_info.hpp` (DIV-02, item 5 do que o redator muda).

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>
#include <glintfx/image/png_info.hpp>

// image/png_text.hpp - the text a PNG file carries (tEXt, zTXt and iTXt,
// PNG 3, section 11.3.3), handed over as the file stores it. Nothing is
// decompressed and nothing is converted: compressed text stays compressed,
// and Latin-1 stays Latin-1. Every view points into `file` and is valid only
// while the bytes of `file` are.
//
// A text chunk is kept when it keeps the rules of PNG 3, section 11.3.3: a
// keyword of 1 to 79 bytes, each a printable Latin-1 character or a space,
// with no space at either end and no two spaces in a row, then a zero byte;
// for zTXt, compression method 0, then the compressed text;
// for iTXt, a compression flag 0 or 1, compression method 0, and a language
// tag and a translated keyword, each ended by a zero byte. Otherwise it is
// dropped and counted (image/png_info.hpp, ANCILLARY CHUNKS). Text chunks may
// come anywhere between IHDR and IEND, as many as the file holds.
// Proved by: png_text_test (each kind of text chunk read back as stored;
// each rule broken once, dropped and counted; the two-call count).

namespace glintfx::image {

// How the bytes of gltfx_png_text::text are to be read.
enum class gltfx_png_text_encoding : std::uint8_t {
    // tEXt: Latin-1 (ISO 8859-1), not compressed.
    latin1 = 1,
    // zTXt: Latin-1, compressed (zlib, RFC 1950).
    latin1_compressed = 2,
    // iTXt with compression flag 0: UTF-8, not compressed.
    utf8 = 3,
    // iTXt with compression flag 1: UTF-8, compressed (zlib, RFC 1950).
    utf8_compressed = 4,
};

// One text chunk, as stored.
struct gltfx_png_text {
    gltfx_png_text_encoding encoding = gltfx_png_text_encoding::latin1;
    // Latin-1 bytes, without the zero byte that ends them.
    std::string_view keyword{};
    // iTXt only, empty otherwise: the language tag and the translated
    // keyword (UTF-8), as stored, without their zero bytes.
    std::string_view language_tag{};
    std::string_view translated_keyword{};
    // The text as stored, compressed or not as `encoding` says. Whoever
    // decompresses it caps the size of the result.
    std::span<const std::byte> text{};
    // Where the chunk starts in `file` (the first byte of its length field).
    std::uint64_t chunk_offset = 0;
};

// Walks `file` (the whole PNG file) as THE CHUNK WALK of image/png_info.hpp
// says, and writes its text chunks, in file order, into the first entries of
// `out`. Answers how many text chunks were kept, even when `out` holds fewer:
// call it once with an empty `out` to count, give an `out` that long, and
// call it again. Reads `file` only during this call. Refused exactly as the
// walk refuses. Memory, work and hostile bytes: as image/png_info.hpp says
// (WHATEVER THE BYTES).
[[nodiscard]] GLINTFX_API gltfx_rslt<std::size_t>
gltfx_png_read_text(std::span<const std::byte> file, std::span<gltfx_png_text> out,
                    const gltfx_png_read_options &options = {}) noexcept;

} // namespace glintfx::image
```

**Faixas por fatia:**

- `IMG-PNG-CHUNKS`: linhas 1 a 71.

**Acréscimo da W-PNG-2:** nenhum.

### 2.5 `include/glintfx/image/png_decode_owned.hpp` (novo)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/image/png_decode.hpp>

// image/png_decode_owned.hpp - the one-call form of image/png_decode.hpp: it
// asks for the memory itself, decodes into it, and hands the memory over.
//
// HEADER-ONLY, ON PURPOSE (docs/api-conventions.md R5(b)): every byte this
// form asks for is asked for, and given back, by code compiled on YOUR side
// of the library, never inside it. On Windows, memory taken by one C runtime
// and given back to another corrupts the heap. The library itself still asks
// for nothing (image/png_decode.hpp).
// Proved by: png_decode_owned_test (the allocator is replaced in the test
// executable, never inside the library: on success it sees exactly two
// requests, of min_pixels_bytes and of min_scratch_bytes; the working memory
// is given back before the call returns; the pixels are given back by the
// executable's delete[] when the gltfx_png_owned_image dies. On Windows with
// the library built shared, that allocator sees a request only when the
// request runs on your side of the library. On the other targets one
// allocator serves the whole process: the test checks the requests and their
// sizes there, not the side).
//
// MEMORY: the pixels, at the smallest row length (min_pixels_bytes of
// gltfx_png_sizes), and, during the call only, the working memory
// (min_scratch_bytes). Above the limits of `options` it asks for nothing: the
// image is refused first. Within them it asks for the pixels the file
// declares, whatever the size of `file`: a file of a few hundred bytes may
// declare 16384 x 16384 pixels, which is 1 GiB at the default limits. When
// the memory is not there, the call returns out_of_memory, with
// rejected_value() "pixels" or "scratch" as its context: each request is
// made inside a try whose catch takes the failure, and the pixels are owned
// by a std::unique_ptr, which a move never makes ask for memory. One
// exception, in a Debug build of the Microsoft library only (its iterator
// debugging on, the default of its Debug configuration): building that
// context can itself ask for memory inside a function that promised not to
// throw, and without that memory the process ends. It is a known defect of
// this library, the same for every refusal that carries a context
// (docs/api-conventions.md R3; ESCOPO.md, decisions 13 and 15).
// Proved by: png_decode_owned_test (a small file that declares an image
// above the limits asks for nothing; one within them asks for the pixels it
// declares; each request, failed on purpose, comes back as out_of_memory by
// its name).

namespace glintfx::image {

// An image decoded by gltfx_png_decode_owned(): its pixels, and what was
// written. Rows are decoded.bytes_per_row bytes long, which here is the
// smallest, min_bytes_per_row. It can be moved, not copied.
struct gltfx_png_owned_image {
    std::unique_ptr<std::byte[]> pixels{};
    // Bytes `pixels` holds: decoded.height * decoded.bytes_per_row.
    std::size_t pixels_bytes = 0;
    gltfx_png_decoded decoded{};
};

// Decodes `file` (the whole PNG file) in `output_format` into memory this
// call asks for, and hands it over. Reads `file` only during this call.
// The refusals, the first that applies wins:
//   - every refusal of gltfx_png_decode_sizes();
//   - out_of_memory, rejected_value() "pixels": the pixels could not be had;
//   - out_of_memory, rejected_value() "scratch": the working memory could
//     not be had;
//   - every refusal of gltfx_png_decode() for the image data.
// On a refusal nothing is handed over, and everything asked for is given
// back before the call returns.
[[nodiscard]] inline gltfx_rslt<gltfx_png_owned_image>
gltfx_png_decode_owned(std::span<const std::byte> file, gltfx_png_output_format output_format,
                       const gltfx_png_read_options &options = {}) noexcept {
    using owned_result = gltfx_rslt<gltfx_png_owned_image>;
    const gltfx_rslt<gltfx_png_sizes> sizes = gltfx_png_decode_sizes(file, output_format, options);
    if (sizes.has_error()) {
        return owned_result::err(sizes.err());
    }
    gltfx_png_owned_image image{};
    std::unique_ptr<std::byte[]> working_memory{};
    try {
        image.pixels = std::unique_ptr<std::byte[]>(new std::byte[sizes.value().min_pixels_bytes]);
    } catch (...) {
        return owned_result::err(
            gltfx_err(gltfx_err_code::out_of_memory).with_rejected_value("pixels"));
    }
    try {
        working_memory =
            std::unique_ptr<std::byte[]>(new std::byte[sizes.value().min_scratch_bytes]);
    } catch (...) {
        return owned_result::err(
            gltfx_err(gltfx_err_code::out_of_memory).with_rejected_value("scratch"));
    }
    image.pixels_bytes = sizes.value().min_pixels_bytes;
    const gltfx_png_destination destination{
        .output_format = output_format,
        .pixels = std::span<std::byte>(image.pixels.get(), image.pixels_bytes),
        .bytes_per_row = sizes.value().min_bytes_per_row,
        .scratch = std::span<std::byte>(working_memory.get(), sizes.value().min_scratch_bytes),
    };
    const gltfx_rslt<gltfx_png_decoded> decoded = gltfx_png_decode(file, destination, options);
    if (decoded.has_error()) {
        return owned_result::err(decoded.err());
    }
    image.decoded = decoded.value();
    return owned_result::ok(std::move(image));
}

} // namespace glintfx::image
```

**Faixas por fatia:**

- `IMG-PNG-LOAD`: linhas 1 a 112.

**Acréscimo da W-PNG-2:** nenhum. Os formatos novos passam pelo mesmo atalho, sem linha nova.

### 2.6 `include/glintfx/platform/asset/png_file.hpp` (novo)

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/image/png_decode.hpp>
#include <glintfx/image/png_decode_owned.hpp>
#include <glintfx/platform/asset/file.hpp>

// platform/asset/png_file.hpp - a PNG file on disk to decoded pixels, in one
// call: gltfx_load_file_bytes() (file.hpp) reads the whole file into memory,
// and gltfx_png_decode_owned() (image/png_decode_owned.hpp) decodes it.
//
// MEMORY: the whole file is read first, whatever its size, and stays in
// memory until the decode ends. The limits of `options` bound the pixels,
// never the file: load only files whose size you accept, or read the file
// yourself and call image/png_decode.hpp.
//
// HEADER-ONLY, for the reason file.hpp and image/png_decode_owned.hpp give
// (docs/api-conventions.md R5(b)): every byte this call asks for is asked
// for, and given back, on your side of the library.
//
// A DEBUG BUILD OF THE MICROSOFT LIBRARY: the file is read by
// gltfx_load_file_bytes(), which hands its bytes over in a std::vector. With
// the iterator debugging of that library on (the default of its Debug
// configuration), moving a std::vector can ask for memory inside a function
// that promised not to throw, and without that memory the process ends. The
// read of file.hpp is a known site of that kind, tracked by the project in
// tests/noexcept_alloc_family_a_baseline.txt (docs/api-conventions.md R3;
// ESCOPO.md, decisions 13 and 15), and this call inherits it. The decode
// that follows asks for its memory as image/png_decode_owned.hpp says.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the compatibility contracts described in README.md ("Versioning and
// compatibility"): its functions and types may change, or be removed,
// in any later release, without a MAJOR version bump. See README.md,
// "Status".

namespace glintfx::asset {

// Reads the file at `path` and decodes it in `output_format`. The refusals,
// the first that applies wins:
//   - every refusal of gltfx_load_file_bytes() (file.hpp): not_found,
//     invalid_argument, io_failure, out_of_memory;
//   - every refusal of gltfx_png_decode_owned().
// Every error carries `path` in path(), the PNG ones too, attached at best
// (docs/api-conventions.md R3).
// Proved by: png_load_file_test (a real file in a scratch folder: a success,
// a missing file, a damaged PNG with its path, a file that declares an image
// above the limits, refused before the pixels are asked for, and the request
// for the pixels failed on purpose, back as out_of_memory "pixels" with the
// path).
[[nodiscard]] inline gltfx_rslt<image::gltfx_png_owned_image>
gltfx_png_load_file(std::string_view path, image::gltfx_png_output_format output_format,
                    const image::gltfx_png_read_options &options = {}) noexcept {
    using owned_result = gltfx_rslt<image::gltfx_png_owned_image>;
    const gltfx_rslt<std::vector<std::byte>> file_bytes = gltfx_load_file_bytes(path);
    if (file_bytes.has_error()) {
        gltfx_err failure = file_bytes.err();
        failure.with_path(path);
        return owned_result::err(std::move(failure));
    }
    owned_result decoded =
        image::gltfx_png_decode_owned(file_bytes.value(), output_format, options);
    if (decoded.has_error()) {
        gltfx_err failure = decoded.err();
        failure.with_path(path);
        return owned_result::err(std::move(failure));
    }
    return decoded;
}

} // namespace glintfx::asset
```

**Faixas por fatia:**

- `IMG-PNG-LOAD`: linhas 1 a 77.

**Acréscimo da W-PNG-2:** nenhum.

### 2.7 `include/glintfx/core/err_code.hpp` (acréscimo, `IMG-PNG-CHUNKS`)

Diferença contra o arquivo do HEAD `6bb46114`, igual ao de `914fedf5` (§8, F2). Os gêmeos que mudam no mesmo commit, como na entrada de `no_free_space` (D-W8-920): a linha da tabela em `src/core/err_code.cpp`, o caso em `tests/err_code_test.cpp`, a lista de enumeradores da auditoria de colisão em `docs/api-conventions.md` e `docs/wiki/API-Core.md`. O comentário de `limit_exceeded` aponta `png_info.hpp` (DIV-02) e cobre o teto de `std::size_t` (C-1): sem isso, a frase "um teto mais alto deixa passar" seria falsa para a recusa de contagem que não cabe. O alargamento do sentido é o DIV-11: o CTO manteve o comentário como está, inteiro na `IMG-PNG-CHUNKS`, com a ficha "pixels" para os dois tetos (`decisao-cto-div.md`, seção R2, DIV-11), e o líder ratificou (D-WP1-0040). O terceiro teto define o sentido do código e não cita função nem teste de fatia seguinte, e o "First user" só nomeia `png_info.hpp`, que existe nessa fatia (D-W8-374).

```diff
--- a/include/glintfx/core/err_code.hpp
+++ b/include/glintfx/core/err_code.hpp
@@ -72,11 +72,12 @@
 // missed the first time - `error`, `error_code`, `error_condition`,
 // `result`, `expected`. `gltfx_err_code`, `unknown`, `out_of_memory`,
 // `io_failure`, `not_found`, `invalid_argument`, `parse_failure`,
-// `unsupported`, `platform_failure`, `no_free_space` and
-// `gltfx_err_code_name` match none of either list (`no_free_space`
-// checked when it was added, R2D-TEXTURE: no system macro and no
-// standard-library name has that spelling, and the
-// public_name_collision gate scans it with every other name here).
+// `unsupported`, `platform_failure`, `no_free_space`, `limit_exceeded`
+// and `gltfx_err_code_name` match none of either list (`no_free_space`
+// checked when it was added, R2D-TEXTURE, and `limit_exceeded` when it
+// was added, IMG-PNG-CHUNKS: no system macro and no standard-library
+// name has either spelling, and the public_name_collision gate scans
+// them with every other name here).
 
 namespace glintfx {
 
@@ -111,6 +112,18 @@
     // "atlas_full". Appended in R2D-TEXTURE; adding a value is
     // compatible (APPEND-ONLY CONTRACT above).
     no_free_space = 8,
+
+    // The input is larger than a ceiling: one the caller set, the
+    // default the library sets in the caller's place, or the largest
+    // byte count the platform can hold (std::size_t). Raising either of
+    // the first two lets it pass, and the input is refused before any
+    // memory is asked for it. Not a shortage of process memory (that is
+    // out_of_memory), and not a malformed input (that is parse_failure).
+    // First user: the PNG reader (image/png_info.hpp,
+    // gltfx_png_read_options), rejected_value() "width", "height" or
+    // "pixels". Appended in IMG-PNG-CHUNKS; adding a value is compatible
+    // (APPEND-ONLY CONTRACT above).
+    limit_exceeded = 9,
 };
 
 // Returns the IDENTIFIER of `code` (e.g. "out_of_memory"), not a
```

**Acréscimo da W-PNG-2:** nenhum.

---

## 3. R1 a R10 de `docs/api-conventions.md`, uma a uma

Cada regra: como o texto proposto a cumpre, com a linha, ou por que não se aplica.

- **R1 (retorno único `gltfx_rslt<T>`): cumprida.** Toda função que pode falhar devolve `gltfx_rslt<T>`: `png_decode.hpp:178`, `:294`, `:319`; `png_info.hpp:300`; `png_color.hpp:202`; `png_text.hpp:67`; `png_decode_owned.hpp:74`; `png_file.hpp:57`. Nenhuma devolve `bool` com parâmetro de saída nem ponteiro nulo. A chamada de tamanhos devolve os tamanhos dentro do envelope, nunca um zero que signifique erro; a do texto devolve a contagem do mesmo jeito.
- **R2 (`[[nodiscard]]` estrutural): cumprida.** O atributo já mora em `gltfx_rslt`; as declarações levam também `[[nodiscard]]`, como as da casa (`renderer_2d.hpp`, `create_texture`). Não há função sem valor de retorno.
- **R3 (`noexcept` medido; falha interna degrada): cumprida.**
  - Toda função pública é `noexcept`. As exportadas não pedem memória no sucesso (`png_decode.hpp:17-32`, `png_info.hpp:128-153`); a recusa pode pedir memória para o contexto do `gltfx_err` e degrada sem ela (D-API-2; `png_decode.hpp:21-24`). A exceção é a depuração da Microsoft, em que montar o contexto pode encerrar o processo; os três cabeçalhos que prometem que a chamada volta dizem isso (DIV-10, abaixo).
  - O atalho que aloca está no degrau 2 (capturar e converter): dois `try` com `catch` efetivo, um por pedido (`png_decode_owned.hpp:84-96`). O pedido tem a forma `std::unique_ptr<std::byte[]>(new std::byte[n])`, que o `check_noexcept_alloc.py` reconhece (K-1). Medido nesta rodada, sem mudar o portão: com os cabeçalhos plantados, o portão aprova; com o `try` dos pixels tirado numa cópia de sabotagem, ele reprova e aponta o `new` do atalho e o atalho de arquivo, que herda o pedido (§8, F9).
  - **A família A do MSVC, separada por atalho (I-1), e a ressalva do contexto do erro (DIV-10).** O atalho de memória, `gltfx_png_decode_owned()`, não constrói contêiner da biblioteca padrão: os pixels são de um `std::unique_ptr<std::byte[]>`, cujo construtor e cujo movimento não pedem memória. Mas o caminho da falta de memória anexa a ficha por `gltfx_err::with_rejected_value()` (`err.hpp:288`, exportada), que constrói o `err_context`, com dois `std::string` por membro (`src/core/err.cpp:51-56`, construído por `new (std::nothrow)` na linha 117). O `ESCOPO.md`, linha 1461, registra esse tipo como sítio real da família A por composição, que o portão não vê (§8, F19). Logo a frase "a falta de memória nunca derruba o programa, nem na depuração da Microsoft" não vale por inteiro nem para o atalho de memória, e nenhum cabeçalho a diz. O parágrafo MEMORY já não diz "and the process goes on" (I-1 da R2, D-WP1-0040; `png_decode_owned.hpp:36-40`). Por decisão do CTO (DIV-10, opção (a), estendida aos gêmeos), os três cabeçalhos que prometem que a chamada volta, ou que o processo não termina, levam a mesma ressalva, uma vez cada, no primeiro parágrafo que faz a promessa: `png_info.hpp:135-141` (WHATEVER THE BYTES), `png_decode.hpp:24-30` (TWO CALLS, com a remissão curta de ANY BYTES em `:60-61`) e `png_decode_owned.hpp:40-46` (MEMORY). O atalho de arquivo, `gltfx_png_load_file()`, herda além disso a leitura de `gltfx_load_file_bytes()`, cuja cadeia já está na linha de base da família A (`tests/noexcept_alloc_family_a_baseline.txt`, linhas 58 e 59, `read_stream_bytes`), e diz isso no próprio cabeçalho (`png_file.hpp:27-35`), que agora cita a R3 e as Decisões 13 e 15 (`:33-34`). O portão, rodado com os cabeçalhos plantados, não acha sítio novo da família A (§8, F9). O que fazer com a herança, o líder decidiu: as funções de PNG esperam o conserto geral da Decisão 15 (D-WP1-0040; §12, item 1).
- **R4 (campo ou código desconhecido nunca é comportamento indefinido): cumprida.**
  - Valor desconhecido de `gltfx_png_output_format` é recusado por nome (`png_decode.hpp:102-113`, `:167-168`).
  - Na ponte, um rótulo de `decoded` que esta versão não conhece também sai por nome, "pixel_format" (`png_decode.hpp:309-310`; DIV-13).
  - Campo ausente lê zero: `png_color.hpp:173-174` e `:186-187`; `png_info.hpp:275-277`.
  - As recusas de argumento não anexam `byte_offset()`, que então lê 0 (`png_decode.hpp:164-165`, `:242-243`).
  - O `byte_offset()` 0 da ficha "signature" não se distingue de "não anexado" pela convenção da R4. O próprio cabeçalho diz isso agora, e diz que o par de código e ficha distingue o caso (`png_info.hpp:32-36`, K-5).
- **R5 (alocação e liberação do mesmo lado): cumprida.**
  - As funções exportadas recebem e devolvem só valores trivialmente copiáveis e vistas (`std::span`, `std::string_view`) na memória do chamador.
  - Os dois atalhos que pedem memória ficam inteiros no cabeçalho, técnica (b) (`png_decode_owned.hpp:16-29`, `png_file.hpp:23-25`).
  - **A prova deixa de ser de desenho (DIV-08, decisão do CTO).** Prova o `png_decode_owned_test`, com o alocador substituído no executável de teste (`png_decode_owned.hpp:21-29`). No Windows com a biblioteca compartilhada, esse alocador só vê o pedido que roda do lado do consumidor: um corpo movido para dentro da DLL deixa o caso vermelho. Nos outros alvos, o teste prova os pedidos e os tamanhos, não o lado, e isso fica escrito no cabeçalho e no Apêndice A (P-62).
  - O gêmeo em `docs/api-conventions.md`, R5, é da `IMG-PNG-LOAD`: uma frase dizendo que os atalhos de PNG têm prova por teste no Windows compartilhado. A frase atual, que diz que a prova é ler o arquivo, continua verdadeira para `gltfx_err_fields()`.
  - Os três atalhos que já existem (`gltfx_err_fields`, `gltfx_gfss_tokenize`, `gltfx_load_file_bytes`) ficam fora desta API, sem item novo (DIV-08, item 6 do que o redator muda).
- **R6 (nome sem colisão): cumprida no Linux; a perna Windows do catálogo fica como limite declarado (K-6).**
  - Todos os nomes novos estão na §6.
  - O portão sai com zero colisão real nas quatro versões (§6).
  - Os nomes que o portão não extrai foram procurados nos cabeçalhos do sistema por busca calibrada, sem achado (§8, F8).
  - **Limite declarado:** a perna Windows do portão não rodou aqui, e o catálogo (a) da R6 para o SDK do Windows foi conferido à mão (§6). A R6 pede os alvos todos; nos alvos Linux, o portão mede, e no Windows a conferência é de leitura.
- **R7 (vocabulário de ficha, nunca frase): cumprida.** Toda ficha do Apêndice B é uma palavra fixa em `snake_case`, sem espaço. Nenhum campo novo leva texto livre da biblioteca; as vistas de texto (`profile_name`, `keyword`, `language_tag`, `translated_keyword`) são bytes do arquivo, entregues como vieram.
- **R8 (callback de ponteiro e contexto): não se aplica.** Nenhum callback.
- **R9 (evento de log é identificador mais campos): não se aplica.** Nenhum evento novo: o que um evento diria, os contadores da informação dizem por valor (`png_info.hpp:282-286`).
- **R10 (callbacks entregues à biblioteca): não se aplica.**

**Citação de comentário público (regra de abertura de `docs/api-conventions.md`):** todo bloco com alegação do vocabulário fechado leva `Proved by:` no mesmo bloco, ou "by construction" contado à parte. Os nomes citados são os propostos no Apêndice A e não existem ainda no inventário; cada um nasce na fatia que publica a linha que o cita (D-W8-374). A tabela de faixas da §2 garante isso por versão: §8, F5.

**A promessa de threads (I-2) é "by construction", contada à parte.** O parágrafo THREADS (`png_decode.hpp:86-93`) é um bloco de comentário próprio, separado por linha em branco, sem teste citado. Assim o portão de citação o conta como "por construcao" e não o dobra numa citação de teste: a contagem sobe de 2 para 3 na versão de depois da `IMG-PNG` (§8, F15). O teste de concorrência fica citado só para o que ele mede, num bloco seguinte (`png_decode.hpp:95-98`).

---

## 4. As respostas do líder e as decisões aplicadas

Uma linha por resposta e por decisão, com a linha do texto proposto onde ela aparece. As decisões desta rodada estão no fim da tabela.

| Origem | O que diz | Onde está no texto proposto |
|---|---|---|
| **P1** (D-WP1-0022, *"Quem usa entrega (Recomendado)"*), D-W8-1875 | duas chamadas, tamanho e depois decodificação no espaço de quem chama; um atalho que reserva do lado do consumidor | `png_decode.hpp:17-49`, `:142-180`, `:182-202`, `:230-296`; `png_decode_owned.hpp:13-112` |
| **P2** (*"Recusar agora, ler na W-PNG-2 (Recomendado)"*), D-W8-1874 | entrelaçado recusado por nome na W-PNG-1, lido na W-PNG-2 | `png_decode.hpp:169-171`, `:247-248`; `png_info.hpp:296`; Acréscimo da W-PNG-2 de `png_decode.hpp` |
| **P3** (*"Sai RGBA 8 bits agora (Recomendado)"*), D-W8-1886 | as 15 combinações entram; a saída é `rgba8` | `png_info.hpp:53-59` (o IHDR aceita toda combinação da norma); `png_decode.hpp:109-140` (uma forma, `rgba8`, de qualquer PNG) |
| **P4** (*"Não mudar a cor, só informar (Recomendado)"*), D-W8-1880 | nunca transformar; rotular e informar | `png_decode.hpp:51-55`, `:212-220`; `png_color.hpp:13-53`, `:71-89` |
| **P5a**, primeira metade (*"Ignorar o quebrado..."*), D-W8-1883 e 1884 | bloco auxiliar quebrado é ignorado e contado; crítico desconhecido recusa por nome | `png_info.hpp:45-48`, `:78-126`, `:282-286`; `png_color.hpp:18-28`; `png_text.hpp:19-26` |
| **P5a**, segunda metade (*"...entregar sem abrir"*), perfil de cor | o iCCP sai com o nome e o trecho comprimido, sem abrir | `png_color.hpp:48-49`, `:107-117` |
| **P5a**, segunda metade, texto | fechado pelo líder: D-WP1-0037, DIV-01, *"Contar, reservar e receber (Recomendado)"* | `png_text.hpp` inteiro (§2.4); a lista de tipos lidos, `png_info.hpp:84-91` |
| **P5b** (*"Mostrar a imagem parada e avisar (Recomendado)"*), D-W8-1885 | a imagem estática é decodificada; a informação diz se há animação e se a estática é o primeiro quadro | `png_info.hpp:110-123`, `:262-274` |
| **P6a** (*"Esses limites, com código próprio (Recomendado)"*), D-W8-1877 e 1878 | 2^24 por lado, 2^28 no total, `limit_exceeded` | `png_info.hpp:157-183`; `png_info.hpp:53-59`; `err_code.hpp` (acréscimo, §2.7) |
| **P6b** (*"Ligada, com opção de desligar (Recomendado)"*), D-W8-1879 | somas conferidas por padrão, com opção de desligar | `png_info.hpp:184-193`; `png_info.hpp:43-44`, `:82-83`; `png_decode.hpp:221-227`, `:279-280` |
| **P7** (D-WP1-0023, *"Nesta onda, antes da versão (Recomendado)"*), D-W8-1888 | o fuzzer nasce na W-PNG-1 | as frases da `IMG-FUZZ` (`png_decode.hpp:63-64`, `png_info.hpp:145`), no segundo commit da fatia (DIV-12); Apêndice A, P-05 |
| **P10** (*"Manter as duas ondas (Recomendado)"*), D-W8-1872 | duas ondas | a própria divisão da §2: texto da W-PNG-1 e Acréscimo da W-PNG-2 |
| **P11** e **P12** (D-WP1-0023, D-WP1-0028) | revisão do `DRAW2D-IMPL-SPLIT`; uma linha de fechamento por parte | não tocam API (fora deste texto) |
| D-W8-1873 | camadas puras `compression` (interna) e `image` (pública) | os cabeçalhos em `include/glintfx/image/` só incluem `core/` e `image/` (`png_decode.hpp:4-11`, `png_info.hpp:4-9`, `png_color.hpp:4-11`, `png_text.hpp:4-11`, `png_decode_owned.hpp:4-11`); nenhum inclui `platform/` nem `draw2d/` |
| D-W8-1876 (e D-API-4) | inflate interno; recusas da RFC ao pé da letra, também onde o oráculo aceita: o 284 com extra 31 (D-WP1-0073; marca da §2.1) | nenhum tipo de `src/compression/` no texto; as recusas do inflate viram fichas públicas: `png_decode.hpp:259-280` |
| D-W8-1877 | vocabulário de erro e lista inicial de fichas | Apêndice B; as mudanças contra a lista inicial estão na decisão do DIV-07 |
| D-W8-1878 | limites em pixels, contas em 64 bits, recusa antes de qualquer pedido | `png_info.hpp:157-183`; `png_info.hpp:53-59` |
| D-W8-1879 | CRC crítico recusa, auxiliar descarta e conta; Adler conferido; uma opção desliga as três | `png_info.hpp:184-193`; `png_info.hpp:82-83` |
| D-W8-1880 | rótulo `rgba8_linear_straight` ou `rgba8_srgb_straight`; os blocos achados; quem venceu; interpretação nomeada | `png_decode.hpp:212-220`; `png_color.hpp:57-89`, `:168-194` |
| D-W8-1881 | 16 para 8 pela §13.12; profundidades pequenas por escala exata; tRNS na profundidade cheia | `png_decode.hpp:120-130` |
| D-W8-1882 | índice de paleta fora da faixa recusado | `png_decode.hpp:277-278` |
| D-W8-1883, caso 1 (faltam dados) | `image_data_truncated` | `png_decode.hpp:274` |
| D-W8-1883, caso 2 (fluxo termina com a imagem) | Adler conferido; sobra no último IDAT ignorada | `png_decode.hpp:234-237`, `:279-280`; os IDAT inteiros depois do fim: D-WP1-0037, DIV-04, abaixo |
| D-W8-1883, caso 3 (fluxo continua) | para na última linha; `zlib_checksum_checked = false`; CRC dos IDAT restantes conferido | `png_decode.hpp:221-227`, `:238-240` |
| D-W8-1883, caso 4 (blocos depois dos dados) | percurso até o IEND; falta de IEND recusa; nada depois do IEND é lido | `png_info.hpp:17-21`, `:65-71` |
| D-W8-1883, caso 5 (fora de ordem) | auxiliar fora de ordem, repetido ou malformado é ignorado e contado; crítico fora de ordem recusa, e qualquer bloco antes do IHDR também (D-WP1-0173) | `png_info.hpp:49-52`, `:92-121`. O tRNS de imagem truecolour seguido de um PLTE sugerido também sai, porque a Tabela 7 da §5.6 pede o tRNS depois do PLTE |
| D-W8-1884 | crítico desconhecido e CgBI: `unsupported`, `critical_chunk` | `png_info.hpp:45-48` |
| D-W8-1885 | APNG: estática sempre; animação informada; acTL, fcTL e fdAT validados como auxiliares | `png_info.hpp:84-91`, `:110-123`, `:262-274`; o fdAT e todo fcTL: I-4, abaixo |
| D-W8-1886 (e D-API-1) | `unspecified = 0` recusado; `rgba8` agora; os outros no fim, na W-PNG-2 | `png_decode.hpp:102-140`; Acréscimo da W-PNG-2 |
| D-W8-1890 | espaço `glintfx::image`, prefixo `gltfx_png_`, um cabeçalho por assunto | os cabeçalhos da §2; a função de arquivo mora em `glintfx::asset`, como `file.hpp` (`png_file.hpp:43`). A contagem de cabeçalhos passa a seis pela escolha do líder no DIV-01 |
| D-W8-1891 | esta revisão antes de qualquer linha pública | este documento |
| D-API-2 | "no allocation on success" e o caminho de erro que pode alocar | `png_decode.hpp:17-24`; `png_info.hpp:128-144` |
| D-API-3 | toda função em até quatro parâmetros | três no máximo: `png_decode.hpp:179-180`, `:295-296`; `png_text.hpp:68-69` |
| D-API-5 | a ponte só aceita `rgba8` e não inclui `draw2d/` | `png_decode.hpp:298-321`; só inclui `core/image_view.hpp` |
| D-API-6 | o texto comprimido | `png_text.hpp` (DIV-01, fechado pelo líder) |
| D-WP1-0029 | `include/glintfx/image` registrada na `IMG-PNG-CHUNKS`, junto do primeiro cabeçalho público | a tabela de faixas da §2: a `IMG-PNG-CHUNKS` publica os primeiros cabeçalhos dessa pasta |
| **D-WP1-0037, DIV-01** (*"Contar, reservar e receber (Recomendado)"*) | o texto do arquivo, contado e entregue como está, sem abrir | §2.4, `png_text.hpp:13-69`; `png_info.hpp:84-95`; Apêndice A, P-89 a P-92 |
| **D-WP1-0037, DIV-03** (*"Um dono simples da memória (Recomendado)"*) | os pixels do atalho num `std::unique_ptr<std::byte[]>` | `png_decode_owned.hpp:54-62`; o escopo da frase da depuração da Microsoft: I-1 e DIV-10, abaixo |
| **D-WP1-0037, DIV-04** (*"Ignorar, se estiverem íntegros (Recomendado)"*) | os IDAT inteiros depois do fim do fluxo são ignorados, com a soma conferida | `png_decode.hpp:234-237`; Apêndice A, P-29 |
| **D-WP1-0037, DIV-05** (*"Só quando o arquivo declara sRGB (Recomendado)"*) | `srgb_declared` só para o sRGB e para o cICP com os códigos exatos do sRGB | `png_color.hpp:77-80` |
| D-WP1-0038, DIV-02 (CTO; ratificada pelo líder, D-WP1-0041) | as opções moram em `png_info.hpp`; `png_decode.hpp` e `png_color.hpp` incluem `png_info.hpp` | `png_info.hpp:157-194`; `png_decode.hpp:11`, `png_color.hpp:11`, `png_text.hpp:11`; o título de `png_info.hpp:11-15` e o de `png_decode.hpp:13-15`; `err_code.hpp:122-123` |
| D-WP1-0038, DIV-06 (CTO; ratificada pelo líder, D-WP1-0040) | sBIT, mDCV e cLLI em `png_color.hpp`; bKGD e pHYs em `png_info.hpp`; crus, com as regras de cada um. Restaura o item 5 da `IMG-PNG-CHUNKS` no plano de 20/11 (`plano-pos-w8-png.md:259`): *"mais sBIT, bKGD, pHYs, mDCV, cLLI crus"* | `png_color.hpp:22-28`, `:39-47`, `:132-166`, `:186-193`; `png_info.hpp:102-109`, `:219-247`, `:275-281`; `png_decode.hpp:131-134`; Apêndice A, P-77 a P-84 |
| D-WP1-0038, DIV-07 (CTO; ratificada pelo líder, D-WP1-0040) | as seis mudanças nas fichas; a emenda da D-W8-1877 (o primeiro IDAT); a reserva sobre a B-32 | Apêndice B; `png_decode.hpp:259-280`; a marca da B-32 abaixo do bloco da §2.1 |
| D-WP1-0038, DIV-08 (CTO; ratificada pelo líder, D-WP1-0041) | a prova de que os atalhos não cruzam a fronteira sai do `png_decode_owned_test` | `png_decode_owned.hpp:21-29`; `png_file.hpp:52-56`; Apêndice A, P-62 e P-67 |
| R1 do CTO, C-1 | recusa do destino e da ponte sem dar a volta; contagem que não cabe em `std::size_t` recusada já na W-PNG-1 | `png_decode.hpp:172-173`, `:249-256`, `:286-288`, `:313-318`; `err_code.hpp:116-121`; Apêndice A, P-31, P-37 e P-71 |
| R1 do CTO, I-1 | a frase da depuração da Microsoft vale só para o atalho de memória; o atalho de arquivo herda a catraca | nenhum cabeçalho diz a frase, porque ela não vale por inteiro nem para o atalho de memória (DIV-10); o MEMORY de `png_decode_owned.hpp` já não diz "and the process goes on" (I-1 da R2, D-WP1-0040; `:36-40`); `png_file.hpp:27-35` declara a herança; §12, item 1 |
| R1 do CTO, I-2 | THREADS é "by construction", e o teste fica para o que ele mede | `png_decode.hpp:86-98`; Apêndice A, P-08 e P-76 |
| R1 do CTO, I-3 | THE SAME EVERYWHERE ganha exceção nomeada para as formas de 16 bits, na W-PNG-2 | Acréscimo da W-PNG-2 de `png_decode.hpp`; Apêndice A, P-94 |
| R1 do CTO, I-4 | o fdAT e todo fcTL validados; o válido conta em `ancillary_not_read` | `png_info.hpp:84-91`, `:115-123`; Apêndice A, P-85 a P-88 |
| R1 do CTO, K-1 a K-6 | os cosméticos | §11, uma linha por achado |
| R2 do CTO, DIV-09 (`decisao-cto-div.md`, seção R2) | a recusa de `std::size_t` provada por um teste de seam da conta que as duas chamadas dividem, com dois nomes novos; a citação vale antes e depois da `IMG-PNG-OUTPUTS`, sem reescrita | `png_decode.hpp:174-177`, `:284-285`; Apêndice A, P-71; Apêndice B, B-17; §6, os nomes de teste |
| R2 do CTO, DIV-10 (idem) | a ressalva da depuração da Microsoft, uma forma só, uma vez por cabeçalho, nos três que prometem que a chamada volta; o atalho de arquivo passa a citar a R3 e as Decisões 13 e 15 | `png_info.hpp:135-141`; `png_decode.hpp:24-30` e a remissão de `:60-61`; `png_decode_owned.hpp:40-46`; `png_file.hpp:33-34`; Apêndice A, P-95 |
| R2 do CTO, DIV-11 (idem; ratificada pelo líder, D-WP1-0040) | o comentário de `limit_exceeded` fica como está, inteiro na `IMG-PNG-CHUNKS`, com a ficha "pixels" para os dois tetos | `err_code.hpp:116-126`; §2.7; Apêndice A, P-68 |
| R2 do CTO, DIV-12 (idem) | a `IMG-FUZZ` publica as duas frases do fuzzer, só no segundo commit, depois que o fuzzer rodou no servidor | a tabela de fatias da §2 e as faixas de `png_decode.hpp` e `png_info.hpp`; `png_decode.hpp:63-64`, `png_info.hpp:145`; Apêndice A, P-05 |
| **D-WP1-0040** (líder): a família A no PNG, *"Esperar o conserto geral (Recomendado)"* | as funções de PNG seguem a Decisão 15 de 18/09, e o cabeçalho avisa do defeito herdado | `png_file.hpp:27-35`; §12, item 1 |
| **D-WP1-0040** (líder): DIV-07 e DIV-06, *"Ratifico as duas (Recomendado)"*; DIV-11, *"Ratifico (Recomendado)"* | a emenda da D-W8-1877 e a tolerância do mDCV; o sentido de `limit_exceeded` | as linhas DIV-06, DIV-07 e DIV-11 acima; §12, item 2 |
| **D-WP1-0040** (líder): o I-1 residual da R2, *"Corrigir a frase e aceitar (Recomendado)"* | sai "and the process goes on" do `png_decode_owned.hpp`, e o revisor confere só os trechos que mudaram | `png_decode_owned.hpp:36-40`; §11, tabela R2 |
| **D-WP1-0041** (líder): DIV-02 e DIV-08, *"Ratifico as duas (Recomendado)"* | as opções em `png_info.hpp`; a prova dos atalhos pelo `png_decode_owned_test` | as linhas DIV-02 e DIV-08 acima; §12, item 2 |

**Escolhas do redator que os insumos não dão e que ficam no texto** (todas na direção que se desfaz sem quebrar, salvo onde dito):
- As recusas de buffer que se sobrepõe ao arquivo ou a outro buffer (`png_decode.hpp:253-258`). Recusar a mais se afrouxa depois sem quebrar ninguém.
- A área de trabalho aceita qualquer alinhamento (`png_decode.hpp:197-201`). É a promessa mais larga, e a biblioteca sempre pode cumpri-la, porque alinha por dentro e o tamanho pedido já inclui a folga.
- Os limites são lidos também pela leitura da informação, da cor e do texto (`png_info.hpp:53-59`), como o `stbi_info` e o `spng_get_ihdr` fazem (plano de 20/11, §2.2) e como a linha da `IMG-PNG-CHUNKS` pede (critério (g)).
- A forma de saída é conferida depois da caminhada (`png_decode.hpp:166-168`, `:244-246`). Assim a mesma recusa sai de toda chamada que lê um PNG (`png_info.hpp:22-27`), sem exceção para a forma.
- Nenhum tamanho mínimo para o tRNS nem para o perfil comprimido do iCCP, porque a norma não dá nenhum. Um tRNS vazio não muda pixel nenhum, e um perfil vazio sai vazio.
- **Nesta rodada:** a posição da recusa de `std::size_t` na lista, a última da chamada de tamanhos (`png_decode.hpp:172-173`) e a quarta da decodificação (`:249-250`). Na W-PNG-2 ela já era a última; assim a ordem não muda entre as ondas, e o acréscimo da W-PNG-2 só troca as linhas do entrelaçado.
- **Nesta rodada:** a chamada do texto entra na frase de mesma recusa (`png_info.hpp:22-27`) e no parágrafo WHATEVER THE BYTES (`png_info.hpp:128-153`). O texto do DIV-01 já dizia "Refused exactly as the walk refuses" e remetia a WHATEVER THE BYTES (`png_text.hpp:60-66`); sem as duas linhas, a remissão apontaria para um parágrafo que não a nomeia.
- **Nesta rodada:** a soma "sem dar a volta" do fcTL depois do IDAT (`png_info.hpp:115-119`). "No máximo a largura do IHDR" só é verdade se a soma do deslocamento com a largura não estourar 32 bits.

---

## 5. Achados por classe

Vazio. É do revisor (ordem, §3, item 5).

---

## 6. Sonda de colisão (R6)

**Os nomes.** Uma linha por nome público novo das duas ondas: tipo, função, enumerador, membro, constante, parâmetro, variável de corpo `inline` (o portão as lê também, porque um corpo de cabeçalho é texto que o pré-processador do consumidor vê) e o espaço de nomes. A linha de um nome da W-PNG-2 é a do texto da W-PNG-2. A coluna "portão" diz se o `check_public_name_collision.py` extrai aquele nome do texto (função `enumerate_names_in_text()`, rodada sobre os cabeçalhos propostos, §8, F7). Para todos os nomes da tabela, e não só para os que o portão não extrai, a prova é também a busca calibrada de `#define` em todos os diretórios de cabeçalho do compilador (§8, F8): zero linhas, e o controle positivo achou `major`, `bytes` e `info`.

**Os dois catálogos da R6, à mão:**
- **(a) macros de função conhecidas.** Nenhum nome da tabela é `min`, `max`, `interface`, `small`, `near`, `far`, `IN`, `OUT`, `CONST`, `VOID`, `TRUE`, `FALSE`, `ERROR`, `DELETE`, `STRICT`, `major`, `minor`, `makedev`, `stdin`, `stdout`, `stderr`, `unix`, `linux` nem `errno`. O `rgb` minúsculo não é o `RGB` do Windows, e o pré-processador distingue caixa. O `out` minúsculo, parâmetro de `gltfx_png_read_text()`, não é o `OUT` do Windows, pela mesma razão. Esta conferência é de leitura: a perna Windows do portão não rodou (K-6, limite declarado na R6 da §3).
- **(b) nomes da biblioteca padrão.** Nenhum nome da tabela é `error`, `error_code`, `error_condition`, `result` nem `expected`. Alguns coincidem com nomes da biblioteca padrão fora da lista, e não colidem:
  - o parâmetro `path` é o mesmo de `gltfx_load_file_bytes()` (`file.hpp:306`), e o `std::filesystem::path` só existe qualificado;
  - a variável local `failure` coincide com `std::ios_base::failure`, que também só existe qualificada; a casa já usa o nome no parâmetro de `gltfx_rslt<T>::err()` (`err.hpp:350`);
  - o enumerador `unknown` de `gltfx_png_physical_unit` tem a grafia do `unknown` de `gltfx_err_code`; os dois são de `enum class` e só existem qualificados.

| # | Nome | Espécie | Onde nasce | Onda | Portão extrai |
|---|---|---|---|---|---|
| N-001 | `image` | espaço de nomes | `png_info.hpp:155` | W-PNG-1 | não |
| N-002 | `gltfx_png_default_max_side` | constante | `png_info.hpp:165` | W-PNG-1 | sim |
| N-003 | `gltfx_png_default_max_pixels` | constante | `png_info.hpp:166` | W-PNG-1 | sim |
| N-004 | `gltfx_png_read_options` | tipo (struct) | `png_info.hpp:174` | W-PNG-1 | sim |
| N-005 | `max_width` | membro | `png_info.hpp:178` | W-PNG-1 | sim |
| N-006 | `max_height` | membro | `png_info.hpp:180` | W-PNG-1 | sim |
| N-007 | `max_pixels` | membro | `png_info.hpp:183` | W-PNG-1 | sim |
| N-008 | `verify_checksums` | membro | `png_info.hpp:193` | W-PNG-1 | sim |
| N-009 | `gltfx_png_output_format` | tipo (enum) | `png_decode.hpp:109` | W-PNG-1 | sim |
| N-010 | `unspecified` | enumerador | `png_decode.hpp:113` | W-PNG-1 | sim |
| N-011 | `rgba8` | enumerador | `png_decode.hpp:139` | W-PNG-1 | sim |
| N-012 | `gltfx_png_sizes` | tipo (struct) | `png_decode.hpp:144` | W-PNG-1 | sim |
| N-013 | `width` | membro | `png_decode.hpp:146` | W-PNG-1 | sim |
| N-014 | `height` | membro | `png_decode.hpp:147` | W-PNG-1 | sim |
| N-015 | `min_bytes_per_row` | membro | `png_decode.hpp:151` | W-PNG-1 | sim |
| N-016 | `min_pixels_bytes` | membro | `png_decode.hpp:154` | W-PNG-1 | sim |
| N-017 | `min_scratch_bytes` | membro | `png_decode.hpp:158` | W-PNG-1 | sim |
| N-018 | `gltfx_png_decode_sizes` | função | `png_decode.hpp:179` | W-PNG-1 | não |
| N-019 | `gltfx_png_destination` | tipo (struct) | `png_decode.hpp:184` | W-PNG-1 | sim |
| N-020 | `output_format` | membro e parâmetro | `png_decode.hpp:187` | W-PNG-1 | sim |
| N-021 | `pixels` | membro e parâmetro | `png_decode.hpp:191` | W-PNG-1 | não |
| N-022 | `bytes_per_row` | membro | `png_decode.hpp:196` | W-PNG-1 | sim |
| N-023 | `scratch` | membro | `png_decode.hpp:201` | W-PNG-1 | não |
| N-024 | `gltfx_png_decoded` | tipo (struct) | `png_decode.hpp:205` | W-PNG-1 | sim |
| N-025 | `pixel_format` | membro | `png_decode.hpp:220` | W-PNG-1 | sim |
| N-026 | `zlib_checksum_checked` | membro | `png_decode.hpp:227` | W-PNG-1 | sim |
| N-027 | `gltfx_png_decode` | função | `png_decode.hpp:295` | W-PNG-1 | não |
| N-028 | `gltfx_png_texture_view` | função | `png_decode.hpp:320` | W-PNG-1 | não |
| N-029 | `file` | parâmetro | `png_info.hpp:301` | W-PNG-1 | não |
| N-030 | `options` | parâmetro | `png_info.hpp:302` | W-PNG-1 | sim |
| N-031 | `destination` | parâmetro | `png_decode.hpp:295` | W-PNG-1 | não |
| N-032 | `decoded` | parâmetro e membro | `png_decode.hpp:320` | W-PNG-1 | não |
| N-033 | `gltfx_png_color_type` | tipo (enum) | `png_info.hpp:198` | W-PNG-1 | sim |
| N-034 | `gray` | enumerador e membro | `png_info.hpp:200` | W-PNG-1 | sim |
| N-035 | `rgb` | enumerador | `png_info.hpp:202` | W-PNG-1 | sim |
| N-036 | `indexed` | enumerador | `png_info.hpp:204` | W-PNG-1 | sim |
| N-037 | `gray_alpha` | enumerador | `png_info.hpp:206` | W-PNG-1 | sim |
| N-038 | `rgba` | enumerador | `png_info.hpp:208` | W-PNG-1 | sim |
| N-039 | `gltfx_png_interlace` | tipo (enum) | `png_info.hpp:212` | W-PNG-1 | sim |
| N-040 | `none` | enumerador (dois enums) | `png_info.hpp:214` | W-PNG-1 | sim |
| N-041 | `adam7` | enumerador | `png_info.hpp:216` | W-PNG-1 | sim |
| N-042 | `gltfx_png_background` | tipo (struct) | `png_info.hpp:223` | W-PNG-1 | sim |
| N-043 | `red` | membro | `png_info.hpp:227` | W-PNG-1 | sim |
| N-044 | `green` | membro | `png_info.hpp:228` | W-PNG-1 | sim |
| N-045 | `blue` | membro | `png_info.hpp:229` | W-PNG-1 | sim |
| N-046 | `palette_index` | membro | `png_info.hpp:231` | W-PNG-1 | sim |
| N-047 | `gltfx_png_physical_unit` | tipo (enum) | `png_info.hpp:236` | W-PNG-1 | sim |
| N-048 | `unknown` | enumerador | `png_info.hpp:238` | W-PNG-1 | sim |
| N-049 | `metre` | enumerador | `png_info.hpp:239` | W-PNG-1 | sim |
| N-050 | `gltfx_png_physical_dimensions` | tipo (struct) | `png_info.hpp:243` | W-PNG-1 | sim |
| N-051 | `pixels_per_unit_x` | membro | `png_info.hpp:244` | W-PNG-1 | sim |
| N-052 | `pixels_per_unit_y` | membro | `png_info.hpp:245` | W-PNG-1 | sim |
| N-053 | `unit` | membro | `png_info.hpp:246` | W-PNG-1 | sim |
| N-054 | `gltfx_png_info` | tipo (struct) | `png_info.hpp:253` | W-PNG-1 | sim |
| N-055 | `bit_depth` | membro | `png_info.hpp:259` | W-PNG-1 | sim |
| N-056 | `color_type` | membro | `png_info.hpp:260` | W-PNG-1 | sim |
| N-057 | `interlace` | membro | `png_info.hpp:261` | W-PNG-1 | sim |
| N-058 | `is_animated` | membro | `png_info.hpp:266` | W-PNG-1 | sim |
| N-059 | `static_image_is_first_frame` | membro | `png_info.hpp:271` | W-PNG-1 | sim |
| N-060 | `animation_frame_count` | membro | `png_info.hpp:274` | W-PNG-1 | sim |
| N-061 | `has_background` | membro | `png_info.hpp:278` | W-PNG-1 | sim |
| N-062 | `background` | membro | `png_info.hpp:279` | W-PNG-1 | não |
| N-063 | `has_physical_dimensions` | membro | `png_info.hpp:280` | W-PNG-1 | sim |
| N-064 | `physical_dimensions` | membro | `png_info.hpp:281` | W-PNG-1 | não |
| N-065 | `ancillary_dropped_bad_crc` | membro | `png_info.hpp:284` | W-PNG-1 | sim |
| N-066 | `ancillary_dropped_malformed` | membro | `png_info.hpp:285` | W-PNG-1 | sim |
| N-067 | `ancillary_not_read` | membro | `png_info.hpp:286` | W-PNG-1 | sim |
| N-068 | `gltfx_png_read_info` | função | `png_info.hpp:301` | W-PNG-1 | não |
| N-069 | `gltfx_png_color_chunk` | tipo (enum) | `png_color.hpp:58` | W-PNG-1 | sim |
| N-070 | `cicp` | enumerador e membro | `png_color.hpp:62` | W-PNG-1 | sim |
| N-071 | `iccp` | enumerador e membro | `png_color.hpp:64` | W-PNG-1 | sim |
| N-072 | `srgb` | enumerador | `png_color.hpp:66` | W-PNG-1 | sim |
| N-073 | `chrm_and_gama` | enumerador | `png_color.hpp:68` | W-PNG-1 | sim |
| N-074 | `gltfx_png_color_interpretation` | tipo (enum) | `png_color.hpp:73` | W-PNG-1 | sim |
| N-075 | `srgb_assumed` | enumerador | `png_color.hpp:76` | W-PNG-1 | sim |
| N-076 | `srgb_declared` | enumerador | `png_color.hpp:80` | W-PNG-1 | sim |
| N-077 | `linear_declared` | enumerador | `png_color.hpp:84` | W-PNG-1 | sim |
| N-078 | `other_declared` | enumerador | `png_color.hpp:88` | W-PNG-1 | sim |
| N-079 | `gltfx_png_rendering_intent` | tipo (enum) | `png_color.hpp:92` | W-PNG-1 | sim |
| N-080 | `perceptual` | enumerador | `png_color.hpp:93` | W-PNG-1 | sim |
| N-081 | `relative_colorimetric` | enumerador | `png_color.hpp:94` | W-PNG-1 | sim |
| N-082 | `saturation` | enumerador | `png_color.hpp:95` | W-PNG-1 | sim |
| N-083 | `absolute_colorimetric` | enumerador | `png_color.hpp:96` | W-PNG-1 | sim |
| N-084 | `gltfx_png_cicp` | tipo (struct) | `png_color.hpp:100` | W-PNG-1 | sim |
| N-085 | `color_primaries` | membro | `png_color.hpp:101` | W-PNG-1 | sim |
| N-086 | `transfer_function` | membro | `png_color.hpp:102` | W-PNG-1 | sim |
| N-087 | `matrix_coefficients` | membro | `png_color.hpp:103` | W-PNG-1 | sim |
| N-088 | `video_full_range_flag` | membro | `png_color.hpp:104` | W-PNG-1 | sim |
| N-089 | `gltfx_png_iccp` | tipo (struct) | `png_color.hpp:109` | W-PNG-1 | sim |
| N-090 | `profile_name` | membro | `png_color.hpp:112` | W-PNG-1 | não |
| N-091 | `compressed_profile` | membro | `png_color.hpp:116` | W-PNG-1 | não |
| N-092 | `gltfx_png_chromaticities` | tipo (struct) | `png_color.hpp:121` | W-PNG-1 | sim |
| N-093 | `white_point_x` | membro | `png_color.hpp:122` | W-PNG-1 | sim |
| N-094 | `white_point_y` | membro | `png_color.hpp:123` | W-PNG-1 | sim |
| N-095 | `red_x` | membro | `png_color.hpp:124` | W-PNG-1 | sim |
| N-096 | `red_y` | membro | `png_color.hpp:125` | W-PNG-1 | sim |
| N-097 | `green_x` | membro | `png_color.hpp:126` | W-PNG-1 | sim |
| N-098 | `green_y` | membro | `png_color.hpp:127` | W-PNG-1 | sim |
| N-099 | `blue_x` | membro | `png_color.hpp:128` | W-PNG-1 | sim |
| N-100 | `blue_y` | membro | `png_color.hpp:129` | W-PNG-1 | sim |
| N-101 | `gltfx_png_significant_bits` | tipo (struct) | `png_color.hpp:137` | W-PNG-1 | sim |
| N-102 | `alpha` | membro | `png_color.hpp:142` | W-PNG-1 | sim |
| N-103 | `gltfx_png_mastering_display` | tipo (struct) | `png_color.hpp:147` | W-PNG-1 | sim |
| N-104 | `red_x_times_50000` | membro | `png_color.hpp:148` | W-PNG-1 | sim |
| N-105 | `red_y_times_50000` | membro | `png_color.hpp:149` | W-PNG-1 | sim |
| N-106 | `green_x_times_50000` | membro | `png_color.hpp:150` | W-PNG-1 | sim |
| N-107 | `green_y_times_50000` | membro | `png_color.hpp:151` | W-PNG-1 | sim |
| N-108 | `blue_x_times_50000` | membro | `png_color.hpp:152` | W-PNG-1 | sim |
| N-109 | `blue_y_times_50000` | membro | `png_color.hpp:153` | W-PNG-1 | sim |
| N-110 | `white_point_x_times_50000` | membro | `png_color.hpp:154` | W-PNG-1 | sim |
| N-111 | `white_point_y_times_50000` | membro | `png_color.hpp:155` | W-PNG-1 | sim |
| N-112 | `max_luminance_times_10000` | membro | `png_color.hpp:157` | W-PNG-1 | sim |
| N-113 | `min_luminance_times_10000` | membro | `png_color.hpp:158` | W-PNG-1 | sim |
| N-114 | `gltfx_png_content_light_level` | tipo (struct) | `png_color.hpp:163` | W-PNG-1 | sim |
| N-115 | `max_content_light_level_times_10000` | membro | `png_color.hpp:164` | W-PNG-1 | sim |
| N-116 | `max_frame_average_light_level_times_10000` | membro | `png_color.hpp:165` | W-PNG-1 | sim |
| N-117 | `gltfx_png_color` | tipo (struct) | `png_color.hpp:170` | W-PNG-1 | sim |
| N-118 | `deciding_chunk` | membro | `png_color.hpp:171` | W-PNG-1 | sim |
| N-119 | `interpretation` | membro | `png_color.hpp:172` | W-PNG-1 | sim |
| N-120 | `has_cicp` | membro | `png_color.hpp:175` | W-PNG-1 | sim |
| N-121 | `has_iccp` | membro | `png_color.hpp:177` | W-PNG-1 | sim |
| N-122 | `has_srgb` | membro | `png_color.hpp:179` | W-PNG-1 | sim |
| N-123 | `srgb_rendering_intent` | membro | `png_color.hpp:180` | W-PNG-1 | sim |
| N-124 | `has_gama` | membro | `png_color.hpp:181` | W-PNG-1 | sim |
| N-125 | `gamma_times_100000` | membro | `png_color.hpp:183` | W-PNG-1 | sim |
| N-126 | `has_chrm` | membro | `png_color.hpp:184` | W-PNG-1 | sim |
| N-127 | `chromaticities` | membro | `png_color.hpp:185` | W-PNG-1 | não |
| N-128 | `has_sbit` | membro | `png_color.hpp:188` | W-PNG-1 | sim |
| N-129 | `significant_bits` | membro | `png_color.hpp:189` | W-PNG-1 | não |
| N-130 | `has_mdcv` | membro | `png_color.hpp:190` | W-PNG-1 | sim |
| N-131 | `mastering_display` | membro | `png_color.hpp:191` | W-PNG-1 | não |
| N-132 | `has_clli` | membro | `png_color.hpp:192` | W-PNG-1 | sim |
| N-133 | `content_light_level` | membro | `png_color.hpp:193` | W-PNG-1 | não |
| N-134 | `gltfx_png_read_color` | função | `png_color.hpp:203` | W-PNG-1 | não |
| N-135 | `gltfx_png_text_encoding` | tipo (enum) | `png_text.hpp:33` | W-PNG-1 | sim |
| N-136 | `latin1` | enumerador | `png_text.hpp:35` | W-PNG-1 | sim |
| N-137 | `latin1_compressed` | enumerador | `png_text.hpp:37` | W-PNG-1 | sim |
| N-138 | `utf8` | enumerador | `png_text.hpp:39` | W-PNG-1 | sim |
| N-139 | `utf8_compressed` | enumerador | `png_text.hpp:41` | W-PNG-1 | sim |
| N-140 | `gltfx_png_text` | tipo (struct) | `png_text.hpp:45` | W-PNG-1 | sim |
| N-141 | `encoding` | membro | `png_text.hpp:46` | W-PNG-1 | sim |
| N-142 | `keyword` | membro | `png_text.hpp:48` | W-PNG-1 | não |
| N-143 | `language_tag` | membro | `png_text.hpp:51` | W-PNG-1 | não |
| N-144 | `translated_keyword` | membro | `png_text.hpp:52` | W-PNG-1 | não |
| N-145 | `text` | membro | `png_text.hpp:55` | W-PNG-1 | sim |
| N-146 | `chunk_offset` | membro | `png_text.hpp:57` | W-PNG-1 | sim |
| N-147 | `gltfx_png_read_text` | função | `png_text.hpp:68` | W-PNG-1 | não |
| N-148 | `out` | parâmetro | `png_text.hpp:68` | W-PNG-1 | não |
| N-149 | `gltfx_png_owned_image` | tipo (struct) | `png_decode_owned.hpp:57` | W-PNG-1 | sim |
| N-150 | `pixels_bytes` | membro | `png_decode_owned.hpp:60` | W-PNG-1 | sim |
| N-151 | `gltfx_png_decode_owned` | função (inline) | `png_decode_owned.hpp:75` | W-PNG-1 | não |
| N-152 | `owned_result` | alias local (corpo inline) | `png_decode_owned.hpp:77` | W-PNG-1 | não |
| N-153 | `sizes` | variável local (corpo inline) | `png_decode_owned.hpp:78` | W-PNG-1 | não |
| N-154 | `working_memory` | variável local (corpo inline) | `png_decode_owned.hpp:83` | W-PNG-1 | não |
| N-155 | `gltfx_png_load_file` | função (inline) | `png_file.hpp:58` | W-PNG-1 | não |
| N-156 | `path` | parâmetro | `png_file.hpp:58` | W-PNG-1 | não |
| N-157 | `file_bytes` | variável local (corpo inline) | `png_file.hpp:61` | W-PNG-1 | não |
| N-158 | `failure` | variável local (corpo inline) | `png_file.hpp:70` | W-PNG-1 | não |
| N-159 | `limit_exceeded` | enumerador | `err_code.hpp:126` | W-PNG-1 | sim |
| N-160 | `rgba16` | enumerador | `png_decode.hpp:154` | W-PNG-2 | sim |
| N-161 | `gray8` | enumerador | `png_decode.hpp:158` | W-PNG-2 | sim |
| N-162 | `gray16` | enumerador | `png_decode.hpp:162` | W-PNG-2 | sim |
| N-163 | `gray_alpha8` | enumerador | `png_decode.hpp:166` | W-PNG-2 | sim |
| N-164 | `gray_alpha16` | enumerador | `png_decode.hpp:169` | W-PNG-2 | sim |
| N-165 | `index8` | enumerador | `png_decode.hpp:176` | W-PNG-2 | sim |
| N-166 | `palette_entries` | membro | `png_info.hpp:297` | W-PNG-2 | sim |
| N-167 | `palette` | membro | `png_info.hpp:298` | W-PNG-2 | não |

**Os nomes de teste do DIV-09, fora da tabela.** O teste novo, `png_byte_count_seam_test` (`tests/png_byte_count_seam_test.cpp`), e os casos `largest_rgba8_ihdr_sizes_without_refusal` e `byte_count_past_size_t_refused_at_the_seam` não são nomes públicos, e por isso não têm linha N-. O primeiro só aparece em comentário, nas citações de `png_decode.hpp:174-177` e `:284-285`; os dois casos só existem nos testes (P-71). Um nome dentro de comentário não deve alcançar macro nenhuma (§8, INFERÊNCIA), e o portão não o extrai (§8, F7). O caso público da W-PNG-2, `byte_count_past_size_t_refused`, é igualmente só de teste.

**Os caminhos de `#include`:** `<glintfx/image/png_info.hpp>`, `<glintfx/image/png_color.hpp>`, `<glintfx/image/png_text.hpp>`, `<glintfx/image/png_decode.hpp>`, `<glintfx/image/png_decode_owned.hpp>` e `<glintfx/platform/asset/png_file.hpp>`. Nenhum cabeçalho da biblioteca padrão usa `.hpp`, e todos moram sob `glintfx/`, como os da R6.

**O portão mecânico, nas cópias, pela fila** (procedimento da A5 da ordem; cópia de `git archive HEAD include tests/tools` do `6bb46114`, com os cabeçalhos de cada versão plantados; fila `pesado` com `--teto 10 --mem 4G`, `taskset` e `nice`; o `rc` de cada cópia lido de variável, dentro do script):

| Cópia | Nomes verificados | Colisão real | Neutralizadas | `rc` |
|---|---|---|---|---|
| intacta | 502 | 0 | 14, as mesmas da A5 | 0 |
| versão da `IMG-PNG-CHUNKS` | 603 | 0 | iguais às da intacta, linha a linha (`diff`) | 0 |
| depois da `IMG-PNG` | 613 | 0 | iguais às da intacta | 0 |
| W-PNG-1 completa | 615 | 0 | iguais às da intacta | 0 |
| W-PNG-2 | 622 | 0 | iguais às da intacta | 0 |

Última linha da W-PNG-2: `check_public_name_collision.py: 622 nome(s) publico(s) verificados contra 15824 arquivo(s) de sistema (6 diretorio(s)), 0 colisao real (frontend: gcc)`. A fase de guarda textual sai com 0 sondas não compiladas nas cinco cópias. Os números são os da segunda rodada, e isso foi conferido, não suposto: a `enumerate_names_in_text()` do portão extrai, de cada versão, o mesmo conjunto de nomes antes e depois destes ajustes, porque não extrai nenhuma palavra das frases novas (a ressalva do DIV-10 e as citações do DIV-09; §8, F7). A correção da ponte também deixa os números como estão, e o portão rodou de novo, pela fila (§8, F22): a linha nova da lista de recusas da ponte dá à função a palavra `it` (de "refuses it;", `png_decode.hpp:306`), que a cópia intacta já extrai de `core/atlas_allocator.hpp`. A R3b também deixa os números como estão, e o portão rodou de novo (§8, F23): as duas entradas novas da ponte e a citação dela não dão palavra nova à função, em nenhuma versão. A rodada do redator não substitui a do revisor (ordem, §7, item 6).

**Limites declarados desta sonda:**
1. O portão não varre nome de parâmetro. Os parâmetros novos estão na tabela e passaram pela busca calibrada.
2. Pela forma das declarações (o nome da função na segunda linha, sem `GLINTFX_API` nem `noexcept` nela), o portão não extrai os nomes das funções nem os membros com `{}`. A busca calibrada cobre os dois grupos. O prefixo `gltfx_png_` torna improvável macro com esse nome em qualquer sistema.
3. Só a perna Linux rodou. Os nomes do SDK do Windows ficaram na revisão à mão do catálogo (a) (K-6).

---

## 7. Divergências e perguntas

### 7.1 Divergências: uma linha por DIV, com a decisão

- **DIV-01**, o texto do arquivo: fechado pelo líder, D-WP1-0037, *"Contar, reservar e receber (Recomendado)"*. Aplicado na §2.4.
- **DIV-02**, onde moram as opções: fechado pelo CTO, D-WP1-0038, opção (a), ratificado pelo líder (D-WP1-0041), em `decisao-cto-div.md`, seção DIV-02. Aplicado na §2 (`png_info.hpp:157-194`).
- **DIV-03**, o dono dos pixels do atalho: fechado pelo líder, D-WP1-0037, *"Um dono simples da memória (Recomendado)"*. O texto já seguia a recomendada; o escopo da frase da depuração da Microsoft foi corrigido pelo I-1 e pelo DIV-10 (§11).
- **DIV-04**, os IDAT inteiros depois do fim do fluxo: fechado pelo líder, D-WP1-0037, *"Ignorar, se estiverem íntegros (Recomendado)"*. O texto já seguia (`png_decode.hpp:234-237`).
- **DIV-05**, as células da interpretação de cor: fechado pelo líder, D-WP1-0037, *"Só quando o arquivo declara sRGB (Recomendado)"*. O texto já seguia (`png_color.hpp:77-89`).
- **DIV-06**, sBIT, bKGD, pHYs, mDCV e cLLI: fechado pelo CTO, D-WP1-0038, opção (b), ratificado pelo líder (D-WP1-0040), em `decisao-cto-div.md`, seção DIV-06. Aplicado na §2. A tolerância do mDCV sem cICP foi ao olho do líder, que a ratificou (§12, item 2).
- **DIV-07**, as fichas e o `byte_offset()`: fechado pelo CTO, D-WP1-0038, ratificado pelo líder (D-WP1-0040), em `decisao-cto-div.md`, seção DIV-07: as seis aceitas, o item 5 como emenda da D-W8-1877, e a reserva sobre a B-32 (a marca abaixo do bloco da §2.1).
- **DIV-08**, a prova de que os atalhos não cruzam a fronteira: fechado pelo CTO, D-WP1-0038, ratificado pelo líder (D-WP1-0041), em `decisao-cto-div.md`, seção DIV-08: nem (a) nem (b); a prova sai do `png_decode_owned_test` (P-62).
- **DIV-09**, a recusa de `std::size_t` da W-PNG-1, sem entrada que a alcance nos alvos de 64 bits: fechado pelo CTO, opção (a), com três condições, em `decisao-cto-div.md`, seção R2, DIV-09. Um teste de seam da conta que as duas chamadas dividem, com dois nomes novos, declarado e contado como seam, nunca como de ponta a ponta. Aplicado em `png_decode.hpp:174-177` e `:284-285`, na P-71, na B-17 e na §6. A citação da ponte não ganha o teste de seam: as recusas dela são alcançáveis por uma `gltfx_png_decoded` montada à mão, e nenhuma é a de `std::size_t` (`png_decode.hpp:303-318`).
- **DIV-10**, a frase da depuração da Microsoft no atalho de memória: fechado pelo CTO, opção (a), estendida aos gêmeos, em `decisao-cto-div.md`, seção R2, DIV-10. A mesma ressalva, uma vez por cabeçalho, nos três que prometem que a chamada volta. Aplicado em `png_info.hpp:135-141`, `png_decode.hpp:24-30` (com a remissão de `:60-61`) e `png_decode_owned.hpp:40-46`; Apêndice A, P-95.
- **DIV-11**, o sentido de `limit_exceeded` alargado ao teto de `std::size_t`: fechado pelo CTO, opção (a), em `decisao-cto-div.md`, seção R2, DIV-11, e ratificado pelo líder, D-WP1-0040, *"Ratifico (Recomendado)"*. O comentário fica como está, inteiro na `IMG-PNG-CHUNKS` (§2.7).
- **DIV-12**, as duas frases do fuzzer: fechado pelo CTO, opção (a), em `decisao-cto-div.md`, seção R2, DIV-12, com a condição dos dois commits: as frases entram só no segundo commit da `IMG-FUZZ`, depois que o fuzzer rodou ao menos uma vez no servidor. Aplicado na tabela de fatias da §2, nas faixas de `png_decode.hpp` e `png_info.hpp` e na P-05. O gêmeo do `TODO.md` vai à ordem de serviço da `IMG-FUZZ` (§11, tabela R2).
- **DIV-13**, o rótulo e o passo que `create_texture()` confere e a ponte não conferia: fechado pelo CTO, opção (A), em `decisao-cto-div.md`, seção R3b (D-WP1-0045). A ponte recusa também "pixel_format" e "bytes_per_row", ambas `invalid_argument`, com as fichas e o sentido de `check_image_view()`, depois de "output_format" e antes de "pixels". Aplicado em `png_decode.hpp:309-312`, na R4 da §3, na P-37, na B-24 e na B-41. A forma da conferência no código é da `IMG-PNG` (§11, gêmeos).
- **DIV-14**, o "in this order" da ponte com só parte da ordem provada: fechado pelo CTO, opção (A), na mesma seção. Um caso novo, `bridge_refusals_in_order`, parte dos valores fixados na P-37 e, a cada passo, conserta a recusa que acabou de vencer e confere o nome seguinte. Os seis defeitos não ficam ativos ao mesmo tempo, e todo par de recusas que uma entrada reúne fica provado (D-WP1-0050). Aplicado na citação, `png_decode.hpp:315-318`, e na P-37. O que o caso não alcança está na §11, na errata R4.

### 7.2 Para o líder, na primeira rodada: respondida

O líder respondeu os quatro pontos em 29/11, 07:10, na opção recomendada de cada um (D-WP1-0037). O texto abaixo fica como foi perguntado, porque foi sobre ele que o líder escolheu. **Nota de escopo, do I-1 e do DIV-10:** a última frase do item 2, opção (1), não vale por inteiro. Para o atalho de arquivo (`gltfx_png_load_file()`), porque ele herda a leitura de arquivo da casa, que pode derrubar o programa na depuração da Microsoft quando falta memória. E nem para o atalho de memória (`gltfx_png_decode_owned()`), porque na mesma depuração a ficha do erro de falta de memória precisa ela mesma de memória, num tipo da biblioteca que a régua da casa não enxerga (DIV-10). A escolha do dono simples continua a melhor das duas: o recipiente comum somaria pontos do mesmo defeito. O que fazer com isso está na §12, item 1.

1. **O texto que um PNG carrega** (autor, descrição, direitos; DIV-01). A biblioteca já entrega o perfil de cor do arquivo sem abri-lo. Falta dizer como entrega o texto.
   - (1) **Recomendado:** o programa pergunta quantos textos há, reserva espaço para eles e recebe cada um como está no arquivo, inclusive os comprimidos, sem a biblioteca abrir nada.
   - (2) O mesmo, junto da informação geral da imagem, sem parte própria.
   - (3) Um texto por pedido, como quem lê uma lista item por item. É mais simples de usar, mas obriga a biblioteca a reler o arquivo a cada pedido, ou a responder de jeitos diferentes ao mesmo arquivo quebrado.
   - (4) Não entregar texto nesta versão, só contar quantos havia. Isso contraria o "entregar sem abrir" que o senhor escolheu.
2. **Quem guarda a imagem no atalho de uma chamada só** (DIV-03).
   - (1) **Recomendado:** um dono simples da memória, que não pede memória nova ao ser passado adiante. A falta de memória nunca derruba o programa de quem usa a biblioteca, nem quando ele compila em modo de depuração no Windows.
   - (2) O recipiente de bytes comum da linguagem, mais confortável de usar. Em modo de depuração no Windows, passar esse recipiente adiante pede memória escondida, e se ela faltar o programa termina. É a família de falha que o senhor mandou travar numa lista congelada em 18/09.
3. **Dados de imagem que sobram depois do fim** (DIV-04). Alguns gravadores de PNG deixam pedaços de dados a mais depois do fim da imagem.
   - (1) **Recomendado:** ignorar esses pedaços, conferindo só que estão íntegros, como a norma manda para os bytes que sobram. Esses arquivos abrem.
   - (2) Recusar o arquivo. É mais estrito e dá para afrouxar depois sem quebrar ninguém, mas recusa arquivos que outros leitores abrem.
4. **Quando a biblioteca diz "a cor declarada é sRGB"** (DIV-05). A biblioteca nunca muda a cor; ela só conta o que o arquivo declara.
   - (1) **Recomendado:** só quando o arquivo declara exatamente sRGB. Uma imagem de cores mais largas, como Display P3, aparece como "outra declaração".
   - (2) Sempre que a curva de brilho é a do sRGB, mesmo com cores primárias diferentes. Uma imagem Display P3 passaria por sRGB.
   - (3) Uma quinta resposta, "quase sRGB", para arquivos antigos que declaram gama 2,2 com as cores do sRGB.

---

## 8. FATO e INFERÊNCIA (GL-27)

**FATO, medido nesta rodada, com o comando:**
- **F1. A árvore.** `git rev-parse HEAD`: `6bb461141c387616e8ffba373907cf34f97fa713`. `git diff --stat 91c0d71a 6bb46114`: só o `TODO.md`. Logo, em `include/`, `src/` e `tests/`, a árvore destes ajustes é a da segunda rodada, e as cópias dos portões desta passada foram tiradas do `6bb46114`. A segunda rodada tirou as dela do `91c0d71a`, e a rodada provisória do portão de `noexcept` (F9), do `42b8bf0e`; `git diff --stat 42b8bf0e 91c0d71a`: só `tools/ci/env/arch.sh`. Do `914fedf5`, da primeira rodada: `git diff --stat 914fedf5 42b8bf0e -- include tests/tools` é vazio, e o mesmo comando sobre `src tests` mostra `src/compression/deflate_format.hpp` e `tests/compression_format_test.cpp`, do `42b8bf0e`. Nenhum dos dois é citado pelo texto proposto. A frase "nada mudou em `src/` nem `tests/`" do cabeçalho da segunda rodada não valia para esse intervalo, e foi corrigida.
- **F2. O `err_code.hpp` de base.** `git show HEAD:include/glintfx/core/err_code.hpp` é igual, byte a byte, ao arquivo de base da diferença da §2.7 (`diff -q`). A1 e A2 da ordem: da primeira rodada, não refeitos.
- **F3. Compilação só de sintaxe, sem ligar nem executar.** O comando foi `-std=c++23 -fsyntax-only -Wall -Wextra -Wpedantic -Werror`, com `g++` 16.2.1 e `clang++` 23.1.6, sobre as quatro versões: a da `IMG-PNG-CHUNKS`, a de depois da `IMG-PNG`, a W-PNG-1 completa e a W-PNG-2. Em cada versão e em cada compilador rodaram uma sonda que usa cada nome uma vez, depois de `<sys/types.h>` e `<sys/sysmacros.h>`, com `static_assert` de valores e de cópia trivial; e uma unidade de uma linha por cabeçalho, com o cabeçalho sozinho, que prova que cada um compila sem depender de outro incluído antes (a inversão de `#include` do DIV-02). A versão da `IMG-PNG-CHUNKS` não tem `png_decode.hpp`, e a sonda dela não o inclui. Resultado: `compilacoes=54 falhas=0`, `rc=0` (o script conta e imprime cada uma), refeito nesta passada sobre o texto destes ajustes, pela fila (`r3probe/compila-final.log`; `rc` da fila 0). O `export.hpp` é um substituto, porque o verdadeiro é gerado pelo CMake. Isto prova que o texto é C++ válido nesses dois compiladores; não prova nada sobre o MSVC.
- **F4. Forma.** `clang-format --style=file:.clang-format --dry-run -Werror`: zero violação nas quatro versões, refeito nesta passada com a F3. Linhas acima de 100 colunas: zero. Bytes fora de ASCII nos cabeçalhos: zero (`LC_ALL=C grep -P '[^\x00-\x7F]'`), condição do MSVC.
- **F5. Cada versão cita só os testes dela.** Pelo `grep -o 'Proved by: [a-z0-9_]+'` em cada versão:

  | Versão | Testes citados | O que entra |
  |---|---|---|
  | `IMG-PNG-CHUNKS` | 9 | os testes da `IMG-PNG-CHUNKS`, `png_text_test` entre eles |
  | depois da `IMG-PNG` | 22 | mais os da `IMG-PNG`, `png_byte_count_seam_test` entre eles (DIV-09) |
  | W-PNG-1 completa | 24 | mais `png_decode_owned_test` e `png_load_file_test` |
  | W-PNG-2 | 27 | mais `png_adam7_test`, `png_outputs_test` e `png_palette_info_test` |

  Nenhuma versão cita função que só exista numa fatia seguinte: o `grep` de `gltfx_png_decode`, `png_decode_owned`, `png_file`, `gltfx_png_texture_view` e `png_decode.hpp` na versão da `IMG-PNG-CHUNKS` volta vazio, e o de `png_decode_owned`, `png_file` e `gltfx_png_load_file` na de depois da `IMG-PNG` também. O de `fuzzer` nas versões da `IMG-PNG-CHUNKS` e de depois da `IMG-PNG` volta vazio: a frase do fuzzer só existe a partir do segundo commit da `IMG-FUZZ` (DIV-12), e a versão W-PNG-1 completa é a de depois dele. O `grep` acima só pega o primeiro nome depois de `Proved by:`; a busca de todo nome terminado em `_test` nos comentários de cada versão devolve o mesmo conjunto, porque o segundo nome da citação dupla de `png_decode.hpp:174-177` também é citado sozinho em `:284-285`.
- **F6. O portão de colisão, nas cópias, pela fila** (a fila `pesado` com `--teto 10 --mem 4G`, `taskset` e `nice`, rodando um script que chama `python3 tests/tools/check_public_name_collision.py "<copia>/include" /usr/bin/c++ GNU` em cada cópia): a tabela da §6, com `rc=0` nas cinco cópias e `rc` da fila 0, refeita nesta passada (`r3gates/colisao/resumo.txt`). A lista de neutralizadas sai igual à da cópia intacta, linha a linha (`diff`).
- **F7. O que o portão extrai do texto proposto**, por `enumerate_names_in_text()` do próprio portão: a coluna "portão" da §6. Ele também extrai palavras soltas de comentário (por exemplo `disagree`, `forbids`, `pinned`), o que só aumenta o que ele verifica. Medido nesta passada: aplicada a cada versão antes destes ajustes (as cópias `*.r2` da sonda) e depois, a função devolve o mesmo conjunto, de 130 nomes na versão da `IMG-PNG-CHUNKS`, 150 na de depois da `IMG-PNG`, 154 na W-PNG-1 completa e 161 na W-PNG-2. Ela não extrai nenhuma palavra da ressalva do DIV-10 nem das citações do DIV-09, e nenhum nome de teste citado (`png_byte_count_seam_test` e `png_decode_sizes_test` conferidos por nome). Na correção da ponte, a função passou a extrair também `it`, da linha nova da lista de recusas (`png_decode.hpp:306`), nas versões que têm a ponte: 151 nomes na de depois da `IMG-PNG`, 155 na W-PNG-1 completa e 162 na W-PNG-2; a da `IMG-PNG-CHUNKS` fica em 130 (`logs/r3b-nomes.txt`). A cópia intacta já extrai `it`, de `core/atlas_allocator.hpp`, e por isso os números do portão, na §6, não mudam. Na R3b, as duas entradas novas da ponte terminam a linha em `know;` e em `rgba8;`, palavras que a função já extraía das três versões que têm a ponte, e nenhuma linha da citação nova termina em `;`: os conjuntos ficam iguais aos de antes, de 130, 151, 155 e 162 nomes (`logs/r3c-nomes.txt`, contra as cópias `*.r3b`).
- **F8. A busca calibrada de macros.** O `grep` interativo desta máquina é o ugrep, então a busca usou `/usr/bin/grep`. O padrão foi `^[[:space:]]*#[[:space:]]*define[[:space:]]+(<nomes>)\b`, com todos os nomes da tabela da §6, nos seis diretórios do `c++ -E -Wp,-v -xc++ -` (15786 arquivos). Resultado: zero linhas. Com `major`, `bytes` e `info` somados, como controle positivo: três linhas, `sys/sysmacros.h:60`, `linux/netfilter/xt_sctp.h:39` e `p11-kit/pkcs11.h:290`. A busca enxerga o que deve enxergar.
- **F9. O portão de `noexcept` (I-1 e K-1)**, `python3 tests/tools/check_noexcept_alloc.py .`, pela fila, numa cópia do HEAD com repositório git próprio e os cabeçalhos plantados e adicionados ao índice (o portão lê `git ls-files`). Cada cópia rodou intacta, como controle, e depois com os cabeçalhos:

  | Cópia | `rc` intacta | `rc` plantada | Família A (sítios, linha de base, novos) | Família B | Veredito plantada |
  |---|---|---|---|---|---|
  | W-PNG-1 completa (a final) | 0 | 0 | 61, 61, 0 | 0 | `APROVADO` |
  | sabotagem: a W-PNG-1 sem o `try` do pedido dos pixels | 0 | 1 | 61, 61, 0 | 2 | `REPROVADO (2 motivo(s))` |

  As linhas de resumo da rodada final, com os cabeçalhos plantados, como o portão as imprime:

  ```text
  check_noexcept_alloc.py: arquivos_encontrados=496  arquivos_analisados=496  arquivos_pulados=0
  check_noexcept_alloc.py: funcoes=1584  funcoes_noexcept=1409
  check_noexcept_alloc.py: gltfx_err_copia_e_noexcept=True
  check_noexcept_alloc.py: familia_B_achados=0  familia_B_excecoes_declaradas=1
  check_noexcept_alloc.py: familia_A_sitios=61  familia_A_linha_de_base=61  familia_A_novos=0  familia_A_orfaos=0
  check_noexcept_alloc.py: copia_de_err_sitios_analisados=276  copia_de_err_achados=0  copia_de_err_linha_de_base=0  copia_de_err_novos=0  copia_de_err_orfaos=0
  check_noexcept_alloc.py: veredito: APROVADO
  ```

  Os dois motivos da sabotagem, nesta passada: `png_decode_owned.hpp:75 funcao gltfx_png_decode_owned() e noexcept e aloca sem try eficaz (direto=['include/glintfx/image/png_decode_owned.hpp:84:new s'])` e `png_file.hpp:58 funcao gltfx_png_load_file() ... (herdado=['via gltfx_png_decode_owned'])`. Na segunda rodada, as linhas eram `:69` e `:78`; a ressalva do DIV-10 desceu o corpo seis linhas. Logo o portão vê o pedido na forma `new std::byte[n]` e reconhece o `try` dele como eficaz. A família A não tem sítio novo: a leitura do atalho de arquivo é a de `file.hpp`, já na linha de base. Uma primeira rodada, provisória, falhou ao plantar os cabeçalhos de `image/`, porque a pasta não existe no HEAD; o defeito era do script de plantio, foi consertado (`mkdir -p` e parada no erro), e a rodada provisória refeita antes da final. Depois da correção do DIV-10 nos dois atalhos (só comentário), a final e a sabotagem rodaram de novo, com os mesmos números da tabela acima. Nesta passada, depois da ressalva do DIV-10 e da frase tirada do I-1 (só comentário), rodaram outra vez, pela fila, sobre o texto destes ajustes (`noexcept/final3` e `noexcept/sabot3`), e a tabela e as linhas de resumo acima são as desta passada, iguais às da segunda rodada.
- **F10. A linha de base da família A**, `tests/noexcept_alloc_family_a_baseline.txt`, linhas 58 e 59: `include/glintfx/platform/asset/file.hpp|read_stream_bytes|vector:default-decl` e `...|vector:return-move`.
- **F11. A PNG 3.** Da primeira rodada, não relidas nesta: as citações da F11 de lá (`auditoria-api-png.r1.md`, §8). As regras de sBIT, mDCV, cLLI, bKGD e pHYs, e o verbatim que elas usam, são do CTO, que leu a norma em 29/11 (`decisao-cto-div.md`, DIV-06, FATO); a regra do fdAT, *"fdAT chunks may not be of zero length"*, é do revisor (`revisao-r1.md`, I-4). O redator não as releu.
- **F12 e F13.** A ITU-T H.273 por fonte secundária e o libspng: da primeira rodada, não refeitos.
- **F14. Os cinco portões da A3, com o texto real** (procedimento da A3: cópia do HEAD com repositório git próprio e este arquivo em `docs/auditoria-api-png.md`):

  Os cinco rodaram pela fila `pesado` (`--teto 10 --mem 4G`), com `taskset -c 2-<último núcleo> nice -n 19 python3 tests/tools/<portão> .`, numa cópia de `git archive HEAD` do `6bb46114` com repositório próprio (`git -C <cópia> rev-parse --show-toplevel` conferido igual à cópia antes do `git add`), sem `git commit`. Os portões leem o índice, e o commit não é necessário. Cada um rodou duas vezes: sem o rascunho, como linha de base, e com ele em `docs/auditoria-api-png.md`. O `rc` foi lido da variável. Depois da segunda montagem (a que traz esta tabela), os cinco rodaram de novo sobre o arquivo final, com os mesmos `rc` e as mesmas últimas linhas. Nesta passada a sequência foi refeita inteira sobre o texto destes ajustes (`r3gates/a3/resumo.txt`), e os números saíram iguais aos da segunda rodada.

  | Portão | `rc` sem o rascunho | `rc` com o rascunho | Última linha com o rascunho | Leu o rascunho? |
  |---|---|---|---|---|
  | `check_spdx.py .` | 0 | 0 | `0 arquivo(s) sem cabecalho (1276 exige(m), 119 isento(s), 1395 rastreado(s), 0 nao rastreado(s), 1395 no total)` | não: os isentos foram de 118 para 119 |
  | `check_machine_paths.py .` | 0 | 0 | `rastreados=1395 analisados=1395 binarios=0 achados=0` | sim: os analisados foram de 1394 para 1395 |
  | `check_dash_pubdoc.py .` | 0 | 0 | `0 travessao(oes) longo(s) em documento publico (193 .md/.txt no total, 51 isento(s), 142 analisado(s), 1395 rastreado(s), 0 nao rastreado(s))` | não: os isentos foram de 50 para 51, e os analisados ficaram em 142 |
  | `check_claim_citations.py --check .` | 0 | 0 | `53 cabecalho(s) .hpp varrido(s), 76 bloco(s) de comentario com alegacao do vocabulario fechado` | não: ele só lê `.hpp` |
  | `check_docs_count_vocab.py --check .` | 0 | 0 | `varreu 142 arquivo(s), 20 frase(s) com forma de contagem, 12 isenta(s) por citacao, 8 por historico, 0 viva(s)` | não: o universo é o do portão de travessão, e o rascunho é isento lá |

  **O que os três portões que não leram o rascunho teriam visto, conferido à mão sobre este arquivo:**
  - A primeira linha é `<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->`.
  - Zero U+2014 e zero U+2013 (`grep -c -P '\x{2014}'` e `'\x{2013}'`).
  - Zero caminho desta máquina: nenhuma pasta pessoal e nenhuma pasta temporária do sistema.
  - Zero byte fora de ASCII dentro das cercas de código.
  - Zero frase com forma de contagem: a função `find_count_phrases()` do próprio `check_docs_count_vocab.py`, aplicada a cada parágrafo deste arquivo, não achou nada; nesta passada, ela e a `scan_file_text()` do mesmo portão rodaram sobre o arquivo inteiro, com zero achados.
- **F15. O portão de citação sobre os cabeçalhos propostos.** Os cabeçalhos de cada versão foram plantados numa cópia do HEAD. Um arquivo de sonda pôs no inventário de testes os nomes que aquela versão cita, e só eles (os da F5; `png_byte_count_seam_test` a partir da versão de depois da `IMG-PNG`). O `check_claim_citations.py --check .`, pela fila, refeito nesta passada com os mesmos números da segunda rodada (`r3gates/citacao/resumo.txt`):

  | Versão | `rc` | Cabeçalhos, blocos com alegação | Por teste, por `static_assert`, por construção, por exceção, sem citação |
  |---|---|---|---|
  | intacta (HEAD) | 0 | 53, 76 | 67, 5, 2, 2, 0 |
  | `IMG-PNG-CHUNKS` | 0 | 56, 82 | 73, 5, 2, 2, 0 |
  | depois da `IMG-PNG` | 0 | 57, 90 | 80, 5, 3, 2, 0 |
  | W-PNG-1 completa | 0 | 59, 92 | 82, 5, 3, 2, 0 |
  | W-PNG-2 | 0 | 59, 94 | 84, 5, 3, 2, 0 |
  | controle: a versão da `IMG-PNG-CHUNKS` sem os testes no inventário | 1 | 56, 82 | 67, 5, 2, 2, 6 |

  O texto de cada fatia passa no portão assim que os testes dela existirem, e reprova enquanto não existirem (D-W8-374). A coluna "por construção" sobe de 2 para 3 com a `IMG-PNG`: é o parágrafo THREADS (I-2), contado à parte e não dobrado numa citação de teste.

  **Limite do portão, medido nesta passada:** ele aceita um bloco que cita um nome do inventário e não confere os outros nomes do mesmo bloco. Uma cópia da versão de depois da `IMG-PNG` com o inventário sem `png_byte_count_seam_test` sai com `rc=0` e os mesmos números da linha dela (`r3gates/citacao/controle-seam.out`). Por isso a presença do nome novo em cada versão foi conferida à mão, pela comparação da F5. O portão não foi mudado (ordem, proibido).
- **F16. A Decisão 13 e a Decisão 15 do `ESCOPO.md`.** A Decisão 13 (linha 1449) trava a família A numa catraca e deixa o destino em aberto. A Decisão 15, do mesmo dia, diz na linha 1492: *"a Decisão 13 tratava a família A como coisa a **congelar**, não a consertar, e deixava o destino final em aberto. **O destino está decidido: conserto.**"*. A R1 do CTO, no I-1, tratava o destino como pendente na Decisão 13; na R2, o CTO retirou essa justificativa (`decisao-cto-div.md`, seção R2, I-1), e o líder escolheu esperar o conserto geral (D-WP1-0040; §12, item 1). A frase de onde o erro provavelmente veio está em `docs/api-conventions.md`, linha 64, R3: *"while he has not yet decided between eliminating the family and declaring it a permanent limitation of Microsoft's debug CRT"*. Ela está vencida pela Decisão 15, e é gêmeo a consertar na `IMG-PNG-CHUNKS`, e não mais na `IMG-PNG-LOAD`, por decisão do CTO na R2: é a primeira fatia que publica cabeçalho com a ressalva do DIV-10 apontando para a R3. O mesmo gêmeo ganha a frase que nomeia o contexto do erro como sítio da família A (`ESCOPO.md`, linha 1461); sem ela, os cabeçalhos citariam uma R3 que não o diz. O redator não toca `docs/`: os dois itens vão à ordem de serviço da `IMG-PNG-CHUNKS` (§11, tabela R2).
- **F17. As referências `arquivo:NN`.** Na segunda rodada, reescritas à mão a partir de um índice de linhas dos cabeçalhos (`grep -n` sobre a versão W-PNG-1 completa), com a listagem `logs/r2-refs-final.txt`. Nesta passada, remapeadas por script da numeração da segunda rodada para a nova (`remap3.py`, `difflib` por arquivo, contra `w1.r2`), e as nove que o script não resolveu, resolvidas à mão pelo conteúdo (`logs/r3-remap.txt`). A conferência é a listagem `logs/r3-refs-final.txt`, do script `lista_refs.py`: cada referência do texto com a primeira e a última linha do trecho que ela aponta, e nenhuma fora da faixa do arquivo. Ela foi comparada, pelo texto apontado, com a listagem que o mesmo script faz do modelo e da versão da segunda rodada (`logs/r2-refs-mesmo-script.txt`), e não com a `logs/r2-refs-final.txt`, que tem outro formato. Cada diferença é uma referência nova destes ajustes, um trecho que mudou ou uma referência que saiu com os blocos de opções da §7.1. As referências novas destes ajustes foram tiradas do `grep -n` da versão W-PNG-1 completa.
- **F18. A conta do maior `rgba8`.** `python3`: (2^31-1)^2 × 4 = 18446744056529682436, e 2^64 = 18446744073709551616; a primeira é menor. Com 8 bytes por pixel, a conta passa de 2^64.

- **F19. O `err_context`.** `src/core/err.cpp:51-56`: `struct err_context` com `std::string path` e `std::string rejected_value`; linha 117: `m_context = new (std::nothrow) err_context();`. `include/glintfx/core/err.hpp:288`: `GLINTFX_API gltfx_err &with_rejected_value(std::string_view value) noexcept;`. `ESCOPO.md`, linha 1461: *"`err_context` (`src/core/err.cpp`) tem dois `std::string` por membro e é construído via `new (std::nothrow)`; tem alocação de família A real lá dentro, e o motor não a vê."* (DIV-10).
- **F20. As promessas de que o processo não termina (R2 do CTO, item 3 da ordem).** `grep -rn -e 'end the process' -e 'ends the process' -e 'process goes on' -e 'degrades' glintfx` em cada versão, gravado em `r3probe/grep-processo.txt`, com cada ocorrência lida. Os números de linha abaixo são os de cada versão, como o `grep` os imprime, e não os da W-PNG-1 completa:

  ```text
  == chunks
  glintfx/image/png_info.hpp:125:// outside `file` and never end the process, and their work is at most
  glintfx/image/png_info.hpp:128:// (rejected_value() and byte_offset()), and without that memory it degrades
  grep_rc=0
  == imgpng
  glintfx/image/png_decode.hpp:23:// without that memory it degrades to the code alone, and the call still
  glintfx/image/png_decode.hpp:24:// returns (docs/api-conventions.md R3). No call ends the process. One
  glintfx/image/png_decode.hpp:60:// ends the process (except as TWO CALLS says, in a Debug build of the
  glintfx/image/png_info.hpp:131:// outside `file` and never end the process, and their work is at most
  glintfx/image/png_info.hpp:134:// (rejected_value() and byte_offset()), and without that memory it degrades
  grep_rc=0
  == w1
  glintfx/image/png_decode.hpp:23:// without that memory it degrades to the code alone, and the call still
  glintfx/image/png_decode.hpp:24:// returns (docs/api-conventions.md R3). No call ends the process. One
  glintfx/image/png_decode.hpp:60:// ends the process (except as TWO CALLS says, in a Debug build of the
  glintfx/image/png_info.hpp:131:// outside `file` and never end the process, and their work is at most
  glintfx/image/png_info.hpp:134:// (rejected_value() and byte_offset()), and without that memory it degrades
  grep_rc=0
  == w2
  glintfx/image/png_decode.hpp:23:// without that memory it degrades to the code alone, and the call still
  glintfx/image/png_decode.hpp:24:// returns (docs/api-conventions.md R3). No call ends the process. One
  glintfx/image/png_decode.hpp:60:// ends the process (except as TWO CALLS says, in a Debug build of the
  glintfx/image/png_info.hpp:133:// outside `file` and never end the process, and their work is at most
  glintfx/image/png_info.hpp:136:// (rejected_value() and byte_offset()), and without that memory it degrades
  grep_rc=0
  ```

  `process goes on` não aparece em nenhuma das quatro versões. Cada cabeçalho com uma ocorrência tem a ressalva, uma vez. `png_decode_owned.hpp` tem a ressalva sem ter nenhuma das quatro frases: a promessa dele é "the call returns out_of_memory". Como "degrades" quebra a linha em `png_info.hpp`, a mesma busca rodou também sobre o comentário de cada arquivo juntado numa linha só, com o mesmo resultado; "process ends" só aparece dentro das ressalvas e no parágrafo próprio de `png_file.hpp:27-35`.
- **F21. A arquitetura dos alvos do CI (DIV-09).** `grep -nE '^\s+runs-on:' .github/workflows/ci.yml`: 15 linhas com `ubuntu-24.04` e 4 com `windows-2025-vs2026`, e nenhum outro valor. `grep -nE 'i686|-m32'`: vazio. `Win32` aparece só como nome do backend do Windows (`ci.yml:3972`, `:3982` e `:3997`), nunca como arquitetura. O MSVC é preparado por `vcvarsall.bat` com `x64` (`ci.yml:1028`, `:3730`, `:4533` e `:4880`).
- **F22. A correção da ponte (`decisao-cto-div.md`, seção R3), medida nesta passada.**
  - **O texto.** A fonte mestre mudou só na ponte de `png_decode.hpp`: a entrada do lado zero, no topo da lista de recusas (`png_decode.hpp:304-306`), e a citação nova (`:315-318`, que a R3b mudou de novo; F23). As versões saíram dela pelo `fatiar.py` e pelo `onda2.py`. O `diff` de cada versão contra a cópia de antes (`chunks.r3`, `imgpng.r3`, `w1.r3` e `w2.r3`, na sonda) só mostra essas linhas; a versão da `IMG-PNG-CHUNKS` não muda, porque não tem a ponte. A entrada nova desce em três linhas o resto da ponte, e as referências que apontam para ele foram refeitas. A listagem do `lista_refs.py` depois da correção (`logs/r3b-refs-depois.txt`) aponta, referência por referência, o mesmo texto da de antes (`logs/r3b-refs-antes.txt`), salvo as referências novas desta correção e os trechos da ponte que cresceram (`logs/r3b-refs-comparacao.txt`).
  - **As provas, refeitas pela fila** (`pesado --teto 10 --mem 4G`, com `taskset` e `nice`; cada `rc` lido de variável dentro do script e gravado em `r3bgates/rcs.txt`; o `rc` da fila foi 0):
    - a compilação só de sintaxe e o `clang-format` da F3 e da F4: `compilacoes=54 falhas=0`, zero linha acima de 100 colunas e zero byte fora de ASCII (`r3bprobe/compila.log`);
    - o portão de colisão da F6: `rc=0` nas cinco cópias, com os números da §6 e as neutralizadas iguais às da intacta (`r3bgates/colisao/resumo.txt`);
    - o portão de citação da F15: `rc=0` nas cinco cópias e `rc=1` no controle, com os números da tabela da F15 (`r3bgates/citacao/resumo.txt`);
    - o portão de `noexcept` da F9, a final e a sabotagem: as saídas da cópia intacta e da plantada iguais, byte a byte, às da passada anterior (`noexcept/final4-*` e `noexcept/sabot4-*`, contra `final3-*` e `sabot3-*`);
    - os cinco portões da A3, da F14, sobre o arquivo final (`r3bgates/a3/resumo.txt`): os mesmos `rc` e as mesmas últimas linhas da tabela da F14. As conferências à mão da F14 foram refeitas sobre este arquivo, com o mesmo resultado.
  - **O nome do caso que saiu da P-37** não aparece mais na fonte mestre, nas quatro versões, no modelo nem neste rascunho (`logs/r3b-grep-nome-velho.txt`).
- **F23. O rótulo, o passo e a ordem inteira da ponte (`decisao-cto-div.md`, seção R3b), medidos nesta passada.**
  - **A cadeia, antes da mudança.** A sonda foi rodada sobre a fonte mestre intacta: as quatro versões, as faixas, a tabela de nomes e a montagem saíram iguais, byte a byte, às cópias `*.r3b` da sonda e a `auditoria-api-png.r3b-antes.md` (`diff -r` e `cmp`). Logo, este rascunho não tinha edição à mão fora do modelo.
  - **O texto.** A fonte mestre mudou só na ponte de `png_decode.hpp`: as entradas de "pixel_format" e de "bytes_per_row", entre a de "output_format" e a de "pixels" (`png_decode.hpp:309-312`), e a citação, na redação do CTO (`:315-318`). As versões saíram dela pelo `fatiar.py` e pelo `onda2.py`, com a W-PNG-2 tirada de uma cópia nova da W-PNG-1. O `diff` de cada versão contra a cópia de antes só mostra essas linhas, e a versão da `IMG-PNG-CHUNKS` não muda, porque não tem a ponte (`logs/r3c-versoes-vs-r3b.diff`). A ponte cresce cinco linhas, e as referências que apontam para ela foram refeitas. A listagem do `lista_refs.py` depois da mudança aponta, referência por referência, o mesmo texto da de antes, salvo as referências novas desta passada e os trechos da ponte que cresceram (`logs/r3c-refs-comparacao.txt`).
  - **As provas, refeitas pela fila** (`pesado --teto 10 --mem 4G`, com `taskset` e `nice`; cada `rc` lido de variável dentro do script e gravado em `r3cgates/rcs.txt`; o `rc` da fila foi 0):
    - a compilação só de sintaxe e o `clang-format` da F3 e da F4: `compilacoes=54 falhas=0`, zero linha acima de 100 colunas e zero byte fora de ASCII (`r3cprobe/compila.log`);
    - o portão de colisão da F6: `rc=0` nas cinco cópias, com os números da §6 e as neutralizadas iguais às da intacta (`r3cgates/colisao/resumo.txt`);
    - o portão de citação da F15: `rc=0` nas cinco cópias e `rc=1` no controle, com os números da tabela da F15 (`r3cgates/citacao/resumo.txt`);
    - o portão de `noexcept` da F9, a final e a sabotagem: as saídas da cópia intacta e da plantada iguais, byte a byte, às da passada anterior (`noexcept/final5-*` e `noexcept/sabot5-*`, contra `final4-*` e `sabot4-*`);
    - os cinco portões da A3, da F14, sobre o arquivo final (`r3cgates/a3-final/resumo.txt`): os mesmos `rc` e as mesmas últimas linhas da tabela da F14. As conferências à mão da F14 foram refeitas sobre este arquivo, com o mesmo resultado.
  - **Os `grep` da seção R3b** rodaram sobre este arquivo e sobre o `png_decode.hpp` das três versões que o têm, e a saída está em `revisao-r3b.md`, seção "R3b aplicada". No cabeçalho, a contagem de `bridge_refusals_in_order` dá zero, porque a citação, na redação do CTO, não nomeia o caso (§11, a errata R4, item 1).

**INFERÊNCIA (não medida):**
- Que o MSVC aceita os cabeçalhos: nenhum compilador da Microsoft leu este texto aqui.
- Que o `err_context` aloca dentro do construtor na depuração da Microsoft, no caminho do atalho: o `ESCOPO.md` diz *"Confirmado ao vivo"* para o tipo; eu li o código, não rodei nada no Windows (DIV-10).
- Que todo alvo da matriz tem `std::size_t` de 64 bits (DIV-09): os runners e o `vcvarsall x64` estão medidos (F21), mas não conferi a arquitetura de cada imagem de contêiner das pernas Linux.
- Que a seção do fdAT na PNG 3 é a 11.3.6.3, como o texto cita (`png_info.hpp:120`): conhecimento do modelo, não relido.
- Que um nome dentro de comentário não alcança macro nenhuma, porque o comentário vira um espaço na fase 3 da tradução, antes de o pré-processador agir, na fase 4 ([lex.phases] do padrão C++): conhecimento do modelo, não relido (§6, os nomes de teste do DIV-09).
- Que nenhuma variável global ou estática que mude existe em `src/image/` e `src/compression/`, como THREADS promete por construção: o código ainda não existe. A revisão da `IMG-PNG` confere por leitura (decisão I-2).
- Que os testes do Apêndice A se constroem como descritos: é o trabalho das fatias.
- Que entrelaçamento é raro em arte de jogo: herdada do plano (§1.6 de lá), sem efeito no texto.

**NÃO executado, por ordem (§5 da ordem):** nenhuma escrita no repositório, nenhum commit, nenhum contêiner, nenhuma janela, nenhuma compilação da biblioteca. Os processos foram a compilação só de sintaxe, o `clang-format`, os portões de colisão, de citação e de `noexcept` pela fila, a busca de macros e os cinco portões da A3, todos sobre cópias em `.trabalho/wpng1/api-png/sonda/`. Nesta passada, refeitos todos menos a busca de macros (F8), porque a tabela de nomes da §6 não ganhou nome; acrescidos o controle do nome novo do portão de citação (F15) e as buscas da F20. Na correção da ponte, refeitos de novo os mesmos, menos a busca de macros e esse controle do portão de citação, porque nenhum nome público entrou e o inventário de testes de cada versão não mudou (F22). Na R3b, refeitos os mesmos da correção da ponte, pelos mesmos motivos: o caso novo é um caso de `png_texture_view_test`, que já estava no inventário (F23).

---

## 9. Apêndice A, promessa e prova

Uma linha por promessa pública, na ordem dos cabeçalhos. "Fatia" é a que cria o teste. "Oráculo" é o que diz o valor esperado sem perguntar à implementação. Nenhum esperado vem da saída do decodificador rodado uma vez (plano de 20/11, §8). As linhas P-01 a P-75 mantêm o número da primeira rodada; as promessas novas desta rodada vêm de P-76 em diante. A P-95 é limite declarado, sem teste: fica contada à parte e não entra no que está provado (DIV-10).

| # | Promessa | Cabeçalho e linha | Teste (caso e arquivo) | Fatia | Oráculo |
|---|---|---|---|---|---|
| P-01 | nenhuma chamada de decodificação pede memória no sucesso | `png_decode.hpp:17-32` | `decode_sizes_and_view_ask_for_no_memory`, `tests/png_decode_no_alloc_test.cpp` | `IMG-PNG` | alocador global substituído, contando zero chamadas |
| P-02 | na recusa, o contexto do erro pode pedir memória e degrada sem ela; a chamada volta | `png_decode.hpp:21-24` | `refusal_without_memory_degrades_to_code_alone`, `tests/png_decode_no_alloc_test.cpp` | `IMG-PNG` | alocador armado para falhar no anexo do contexto, como em `tests/err_context_test.cpp` |
| P-03 | a cor nunca muda: os blocos de cor não alteram um byte | `png_decode.hpp:51-55` | `colour_chunks_change_no_byte`, `tests/png_decode_parity_test.cpp` | `IMG-PNG` | o mesmo resumo do pixel de origem, com e sem gAMA, cHRM, iCCP, sRGB e cICP |
| P-04 | quaisquer bytes terminam em sucesso ou recusa, sem ler nem escrever fora e sem terminar o processo; testado em muitos arquivos, nunca em todos (K-2) | `png_decode.hpp:57-67` | `every_cut_and_byte_swap_ends_in_success_or_refusal`, `tests/png_hostile_sweep_test.cpp` | `IMG-PNG`, que estende às chamadas de decodificação o teste que a `IMG-PNG-CHUNKS` cria (P-50), com a rotina do `IMG-HOSTILE-KIT` | ASan e UBSan no job `sanitizer`; a varredura imprime encontrados, analisados e falharam, com analisados igual a encontrados (GL-40) |
| P-05 | a mesma promessa, contra entradas geradas por máquina (P7) | `png_decode.hpp:63-64`, `png_info.hpp:145` (as frases da `IMG-FUZZ`) | alvos de fuzzing do PNG de ponta a ponta e do inflate interno | `IMG-FUZZ`; as duas frases só no segundo commit, depois que o fuzzer rodou ao menos uma vez no servidor (DIV-12) | libFuzzer com ASan e UBSan, orçamento por número de execuções, só no servidor (D-W8-1888, D-WP1-0023) |
| P-06 | o trabalho é proporcional aos bytes do arquivo mais os escritos | `png_decode.hpp:69-74` | `work_is_bounded_by_file_and_output_bytes`, `tests/png_decode_work_test.cpp` | `IMG-PNG` | contador de trabalho interno (D-W8-1892) contra a soma dos bytes; milhares de IDAT vazios (CVE-2014-0333) e uma bomba de expansão |
| P-07 | o mesmo resultado em toda plataforma | `png_decode.hpp:76-80` | `output_digest_matches_on_every_target`, `tests/png_decode_parity_test.cpp` | `IMG-PNG` | resumo do pixel de origem escrito no teste; os alvos do CI (GL-04) |
| P-08 | as leituras não guardam estado entre chamadas nem dividem estado: por construção, sem teste (I-2) | `png_decode.hpp:86-93` | nenhum teste prova; o portão de citação conta o bloco como "por construcao" (§8, F15) | `IMG-PNG` | a revisão da `IMG-PNG` confere por leitura que `src/image/` e `src/compression/` não têm variável global ou estática que mude, nem estática local de inicialização preguiçosa, e que a tabela do CRC é de tempo de compilação (D-W8-1892) |
| P-09 | os limites padrão são 2^24 por lado e 2^28 no total | `png_info.hpp:157-166` | `default_limits_are_2_pow_24_and_2_pow_28`, `tests/png_read_options_test.cpp` | `IMG-PNG-CHUNKS` | os valores da D-W8-1878 escritos no teste |
| P-10 | cada limite passa no próprio valor e recusa um acima; acima de 2147483647 vale 2147483647; produto em 64 bits; nenhum valor das opções é recusado | `png_info.hpp:168-183` | `each_limit_at_its_value_passes_and_one_past_refuses`, `tests/png_read_options_test.cpp` | `IMG-PNG-CHUNKS` | IHDR escolhidos pelo gerador |
| P-11 | o limite é conferido no IHDR, antes do resto do arquivo | `png_info.hpp:170-171` | `limit_refusal_comes_before_any_later_chunk`, `tests/png_read_options_test.cpp` | `IMG-PNG-CHUNKS` | arquivo com IHDR acima do limite e um bloco quebrado depois: vale o limite |
| P-12 | as somas são conferidas só quando pedido; CRC crítico recusa, auxiliar descarta e conta | `png_info.hpp:184-193`, `:43-44` | `checksums_checked_only_when_asked`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | CRC calculado pelo `zlib.crc32` do python no gerador |
| P-13 | o Adler-32 é conferido pela decodificação só quando pedido | `png_info.hpp:189-190` (linhas da `IMG-PNG`) | `image_data_checksum_only_when_asked`, `tests/png_image_data_test.cpp` | `IMG-PNG` | `zlib.adler32` do python |
| P-14 | valor desconhecido de forma de saída é recusado por nome | `png_decode.hpp:102-113`, `:167-168` | `unknown_output_format_values_refused_by_name`, `tests/png_decode_sizes_test.cpp` | `IMG-PNG` | enumeração dos 256 valores do byte |
| P-15 | cada tipo de cor vira `rgba8` pela regra escrita | `png_decode.hpp:114-126` | `rgba8_of_every_colour_type_depth_and_filter`, `tests/png_decode_parity_test.cpp` | `IMG-PNG` | pixel de origem do gerador, nas 15 combinações e nos 5 filtros |
| P-16 | a chave do tRNS, com os bits acima da profundidade zerados, é comparada antes de reescalar; a cor do pixel fica | `png_decode.hpp:120-126` | `trns_key_compared_at_stored_depth`, `tests/png_decode_parity_test.cpp` | `IMG-PNG` | pixel de origem; chaves de 16 bits que só diferem no byte baixo; chaves com bits altos ligados, que a §11.3.1.1 manda mascarar |
| P-17 | 16 bits viram 8 pela fórmula da §13.12 | `png_decode.hpp:127-128` | `every_16_bit_sample_value_by_section_13_12`, `tests/png_depth_scale_test.cpp` | `IMG-PNG` | a fórmula da §13.12, em cada valor |
| P-18 | 1, 2 e 4 bits escalam exatamente | `png_decode.hpp:129-130` | `small_depth_samples_scale_exactly`, `tests/png_depth_scale_test.cpp` | `IMG-PNG` | a fórmula |
| P-19 | os tamanhos: largura, altura, linha mínima, pixels mínimos; a área de trabalho se lê da chamada | `png_decode.hpp:142-159` | `sizes_of_every_colour_type_and_depth`, `tests/png_decode_sizes_test.cpp` | `IMG-PNG` | aritmética sobre o IHDR do gerador |
| P-20 | as recusas da chamada de tamanhos, na ordem | `png_decode.hpp:161-177` | `sizes_refusals_in_order`, `tests/png_decode_sizes_test.cpp` | `IMG-PNG` | manifesto do kit hostil |
| P-21 | o entrelaçado é recusado por nome nesta versão | `png_decode.hpp:169-171`, `:247-248` | `interlaced_refused_by_name`, `tests/png_decode_sizes_test.cpp` | `IMG-PNG` | fixture Adam7 do gerador |
| P-22 | de cada linha só os primeiros `min_bytes_per_row` bytes são escritos; o resto e a cauda nunca | `png_decode.hpp:188-196` | `row_padding_and_tail_never_written`, `tests/png_stride_test.cpp` | `IMG-PNG` | byte sentinela; passo de linha do mínimo mais 1 a mais 16, em cada combinação (família CVE-2026-22695) |
| P-23 | a linha a mais que a altura nunca é escrita | `png_decode.hpp:193-196` | `extra_row_never_written`, `tests/png_stride_test.cpp` | `IMG-PNG` | sentinela depois da última linha (CVE-2010-1205) |
| P-24 | a área de trabalho aceita qualquer alinhamento, e o que ela guarda não importa | `png_decode.hpp:197-201` | `scratch_at_every_offset_and_reused`, `tests/png_decode_arguments_test.cpp` | `IMG-PNG` | o mesmo resumo com a área deslocada de 0 a 15 bytes e cheia de 0x00 ou 0xFF |
| P-25 | o resultado devolve o tamanho, o passo e a forma | `png_decode.hpp:204-211` | `decoded_echoes_header_and_destination`, `tests/png_decode_parity_test.cpp` | `IMG-PNG` | IHDR do gerador e destino do teste |
| P-26 | o rótulo `rgba8` é linear só para `linear_declared`; sRGB em todo outro caso; ele diz o que a declaração que decide diz (K-3) | `png_decode.hpp:212-220` | `label_of_each_interpretation`, `tests/png_decode_label_test.cpp` | `IMG-PNG` | a tabela da D-W8-1880 e da D-WP1-0037 (DIV-05), escrita no teste |
| P-27 | `zlib_checksum_checked` é verdadeiro só quando o Adler foi lido e conferiu | `png_decode.hpp:221-227` | `checksum_checked_flag_in_each_case`, `tests/png_image_data_test.cpp` | `IMG-PNG` | veredito do `zlib.decompressobj` do python |
| P-28 | bytes depois do fim do fluxo, no último IDAT, são ignorados | `png_decode.hpp:235-237` | `trailing_bytes_in_last_idat_ignored`, `tests/png_image_data_test.cpp` | `IMG-PNG` | `unused_data` do `zlib.decompressobj` do python |
| P-29 | IDAT inteiros depois do fim do fluxo são ignorados, com a soma conferida (D-WP1-0037, DIV-04) | `png_decode.hpp:235-237` | `idat_chunks_after_stream_end_ignored_and_checked`, `tests/png_image_data_test.cpp` | `IMG-PNG` | idem |
| P-30 | fluxo com dados depois da última linha: a decodificação para ali e não descomprime o resto | `png_decode.hpp:238-240` | `stream_going_on_after_last_row_stops_there`, `tests/png_image_data_test.cpp` | `IMG-PNG` | o python diz quanto o fluxo produz; o contador de trabalho diz que o resto não foi descomprimido |
| P-31 | as recusas de argumento da decodificação, na ordem, sem `byte_offset()`; a conta de `height * bytes_per_row` nunca dá a volta (C-1) | `png_decode.hpp:242-258` | `decode_argument_refusals_in_order` e `height_2_bytes_per_row_2_pow_63_empty_pixels_refused`, `tests/png_decode_arguments_test.cpp` | `IMG-PNG` | a ordem escrita no texto; no segundo caso, `height = 2`, `bytes_per_row = 2^63` e `pixels` vazio: o produto em 64 bits daria 0, e a recusa "pixels" sai mesmo assim (a forma de `check_extent()`, `src/draw2d/pixel_premultiply.cpp:74-81`). O caso `height = 0` não chega a essa conta na decodificação: um IHDR de altura 0 sai antes, recusado pela caminhada com a ficha `height` (B-09; `ihdr_field_refusals_in_order`, P-44). Na ponte, um lado zero também sai antes da conta, recusado por nome (P-37; B-40) |
| P-32 | buffers que se sobrepõem ao arquivo ou entre si são recusados por nome | `png_decode.hpp:253-258` | `overlapping_buffers_refused_by_name`, `tests/png_decode_arguments_test.cpp` | `IMG-PNG` | spans montados sobre o mesmo bloco |
| P-33 | cada recusa dos dados da imagem, pela ficha, com `byte_offset()` no primeiro IDAT (emenda da D-W8-1877, DIV-07) | `png_decode.hpp:259-280` | `each_image_data_refusal_by_name_at_first_idat`, `tests/png_image_data_test.cpp` | `IMG-PNG` | veredito do `zlib.decompressobj` do python registrado ao lado de cada fluxo (D-W8-1876, D-W8-1887); o 284 com extra 31 recusado pelo texto estrito, com o `ok` do oráculo ao lado como divergência declarada (D-WP1-0073 e D-WP1-0068; marca da §2.1) |
| P-34 | tipo de filtro de 0 a 4 aceito; acima de 4 recusado | `png_decode.hpp:275-276` | `every_filter_type_byte_value`, `tests/png_image_data_test.cpp` | `IMG-PNG` | enumeração dos 256 valores do byte de filtro |
| P-35 | índice de paleta igual ou além do número de entradas é recusado | `png_decode.hpp:277-278` | `palette_index_at_and_past_entries_refused`, `tests/png_image_data_test.cpp` | `IMG-PNG` | índice igual às entradas e 255, em cada profundidade (CVE-2025-64505) |
| P-36 | depois de uma recusa, os bytes nunca escritos ficam como estavam | `png_decode.hpp:281-283` | `bytes_never_written_survive_a_refusal`, `tests/png_decode_arguments_test.cpp` | `IMG-PNG` | sentinela |
| P-37 | a ponte cobre `height * bytes_per_row`, leva o rótulo e não copia; as seis recusas da ponte, nessa ordem: lado zero ("width", depois "height"), forma que não é `rgba8`, rótulo `unspecified` ou desconhecido, passo menor que `width * 4` e span curto, com o span contado sem dar a volta (C-1; `decisao-cto-div.md`, seções R3 e R3b) | `png_decode.hpp:298-321` | `view_of_a_decode_passes_the_texture_check`, `height_2_bytes_per_row_2_pow_63_empty_pixels_refused`, `zero_side_refused_by_name_before_pixels` e `bridge_refusals_in_order`, `tests/png_texture_view_test.cpp` | `IMG-PNG` | a validação de `create_texture()` aceita a vista; o ponteiro da vista é o do destino; no segundo caso, um `gltfx_png_decoded` `rgba8` montado à mão, com largura não zero e rótulo conhecido, `height = 2`, `bytes_per_row = 2^63` e `pixels` vazio, sai recusado "pixels", nunca `ok()`; no terceiro, um `gltfx_png_decoded` `rgba8` montado à mão com `pixels` vazio, em três variantes: com largura 0, `height = 1` e `bytes_per_row = 4`, o span fica curto ao mesmo tempo que a largura é zero, e sai recusado "width", o que prova "width" antes de "pixels"; com altura 0, "height"; com as duas 0, "width". Nenhuma variante devolve `ok()`. O oráculo do terceiro são os nomes e a ordem escritos no teste, os mesmos de `check_sides()` (`src/draw2d/texture_request_check.cpp:34-42`); o teste não chama `create_texture()`. No quarto, `bridge_refusals_in_order`, um `gltfx_png_decoded` montado à mão com estes valores de partida: largura e altura 0; `output_format` e `pixel_format` `unspecified`; `bytes_per_row` não zero e menor que `4 *` a largura que o teste vai pôr no conserto; `pixels` vazio. A cada passo, o teste conserta o defeito que acabou de vencer e confere o nome seguinte, "width", "height", "output_format", "pixel_format", "bytes_per_row" e "pixels"; com todos consertados, a ponte devolve `ok()`. Dois pares não têm entrada que os reúna, "width" com "bytes_per_row" e "height" com "pixels", porque a segunda medida sai do lado zero: o passo se mede pela largura, e o span pela altura e pelo passo. Por isso nenhuma ordem entre eles é observável, e todo outro par fica provado pelo quarto caso ou pela variante de largura 0 do terceiro (§11, a errata R4). O oráculo do quarto é a lista de nomes escrita no teste: a ordem de `check_sides()`, depois "output_format", só da ponte, e depois a de `check_image_view()` (`src/draw2d/pixel_premultiply.cpp:166-176`) |
| P-38 | a caminhada vai até o IEND, para na primeira recusa e não lê dados de imagem | `png_info.hpp:17-21` | `walk_reaches_iend_and_stops_at_first_refusal`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | arquivo com duas falhas: vale a primeira; dados de imagem lixo não mudam a resposta |
| P-39 | a mesma recusa sai de cada chamada que lê um PNG, a do texto inclusive | `png_info.hpp:22-27` | `same_refusal_from_every_reading_call`, `tests/png_walk_parity_test.cpp` | `IMG-PNG` | o veredito do manifesto de cada fixture hostil |
| P-40 | cada recusa da caminhada, por código, ficha e `byte_offset()`, na ordem | `png_info.hpp:29-71` | `each_walk_refusal_by_code_token_and_offset`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | manifesto do gerador |
| P-41 | assinatura errada em cada um dos oito bytes, e arquivo curto; `byte_offset()` 0, que não se distingue de "não anexado" (K-5) | `png_info.hpp:32-36` | `signature_wrong_at_each_byte_and_short_file`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | a assinatura da §5.2 |
| P-42 | bloco crítico desconhecido e CgBI são recusados por nome | `png_info.hpp:45-48` | `unknown_critical_and_cgbi_refused_by_name`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | §13.1 |
| P-43 | bloco fora do lugar é recusado: crítico fora da ordem, ou qualquer bloco antes do IHDR, opcional inclusive (D-WP1-0173) | `png_info.hpp:49-52` | `critical_chunks_out_of_place_refused`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | §5.6 |
| P-44 | o IHDR aceita exatamente as combinações da norma, e recusa cada campo na ordem escrita; com dois defeitos ao mesmo tempo, vale o campo que vem antes no arquivo: largura antes de altura, compressão antes de filtro, e nos limites largura, altura e total, nessa ordem (D-WP1-0175) | `png_info.hpp:53-59` | `every_colour_type_and_bit_depth_pair` e `ihdr_field_refusals_in_order`, `tests/png_ihdr_test.cpp` | `IMG-PNG-CHUNKS` | a tabela da §11.2.1, sobre os 65536 pares de bytes |
| P-45 | as regras do PLTE | `png_info.hpp:60-64` | `plte_refusals_by_family`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | §11.2.2; famílias CVE-2015-8126 e CVE-2013-6954 |
| P-46 | IEND com dados, IEND sem IDAT, arquivo sem IEND, o arquivo só com a assinatura inclusive (D-WP1-0174); nada depois do IEND é lido | `png_info.hpp:65-71` | `end_of_file_cases`, `tests/png_chunk_walk_test.cpp` | `IMG-PNG-CHUNKS` | manifesto; lixo depois do IEND não muda a resposta |
| P-47 | bloco auxiliar nunca recusa, salvo antes do IHDR (P-43); cada um descartado ou não lido conta uma vez, num contador; o descartado é lido como ausente | `png_info.hpp:78-96` | `each_ancillary_chunk_counts_once`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | as contagens que o gerador escolheu |
| P-48 | as regras do tRNS | `png_info.hpp:97-101` | `trns_rules_by_family`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.1.1; CVE-2004-0597 (tRNS maior que a paleta, 257 entradas) e Q12 (tRNS antes do PLTE) |
| P-49 | as regras do acTL e do fcTL antes do IDAT | `png_info.hpp:110-114` | `apng_chunk_rules`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.6 |
| P-50 | as leituras: bytes quaisquer (testado em muitos arquivos, nunca em todos, K-2), trabalho linear, sem memória no sucesso, degradação na recusa, mesma resposta em toda plataforma | `png_info.hpp:128-153` | `every_cut_and_byte_swap_ends_in_success_or_refusal` (`tests/png_hostile_sweep_test.cpp`), `reads_ask_for_no_memory_on_success` (`tests/png_read_no_alloc_test.cpp`) e `walk_work_is_linear_in_file_bytes` (`tests/png_chunk_walk_test.cpp`), com as três leituras, a do texto inclusive | `IMG-PNG-CHUNKS` | sanitizadores; alocador substituído; contador de trabalho; respostas escritas no teste |
| P-51 | os valores dos enums são os bytes do arquivo | `png_info.hpp:196-217`, `:234-240` | `enum_values_are_the_stored_bytes`, `tests/png_info_test.cpp` | `IMG-PNG-CHUNKS` | §11.2.1 e §11.3.4.3, o byte escrito no teste |
| P-52 | a estrutura só cresce no fim | `png_info.hpp:249-252` | `info_layout_pinned_field_by_field`, `tests/png_info_test.cpp` | `IMG-PNG-CHUNKS` | `static_assert` de `offsetof` e `sizeof`, com os números escritos |
| P-53 | cada campo da informação lido de volta | `png_info.hpp:253-261` | `info_fields_match_the_generator`, `tests/png_info_test.cpp` | `IMG-PNG-CHUNKS` | o IHDR que o gerador escolheu |
| P-54 | animação: se é animado, se a estática é o primeiro quadro, quantos quadros; nenhum quadro é lido | `png_info.hpp:262-274` | `apng_flags_and_frame_count`, `tests/png_info_test.cpp` | `IMG-PNG-CHUNKS` | fixtures APNG do gerador, com acTL e fcTL antes e depois do IDAT |
| P-55 | o sucesso da leitura não promete a decodificação, que só acrescenta as recusas dela | `png_info.hpp:292-295` | `decode_adds_only_its_own_refusals`, `tests/png_walk_parity_test.cpp` | `IMG-PNG` | manifesto |
| P-56 | o bloco de cor de menor número decide; os outros ficam legíveis | `png_color.hpp:18-22` | `deciding_chunk_by_priority`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | a Tabela 1 da §4.3, escrita no teste |
| P-57 | as regras de cada bloco de cor; quebrou, descarta e conta | `png_color.hpp:25-38` | `each_colour_rule_broken_once`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.2; a §13.2 para o valor inesperado |
| P-58 | nada é descomprimido; o iCCP sai como está | `png_color.hpp:48-49` | `iccp_views_point_into_the_file`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | os endereços das vistas comparados com o buffer do arquivo |
| P-59 | a interpretação de cada bloco que decide | `png_color.hpp:71-89` | `interpretation_of_each_deciding_chunk`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | a tabela da D-W8-1880 e da D-WP1-0037 (DIV-05), escrita no teste |
| P-60 | os campos de cor saem como estão; ausente lê zero; a estrutura só cresce no fim | `png_color.hpp:99-130`, `:168-185` | `colour_fields_as_stored_and_zero_when_absent` e `colour_layout_pinned`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | os bytes que o gerador escreveu; `static_assert` de `offsetof` |
| P-61 | a leitura da cor tem as propriedades das leituras | `png_color.hpp:196-201` | os casos da P-50 | `IMG-PNG-CHUNKS` | os da P-50 |
| P-62 | os atalhos não cruzam a fronteira: toda memória é pedida e devolvida do lado do consumidor (DIV-08) | `png_decode_owned.hpp:16-29`, `png_file.hpp:23-25` | `owned_success_asks_twice_on_the_executable_side`, `owned_scratch_given_back_before_return`, `owned_pixels_freed_by_the_executable` e `owned_allocation_failures_by_name`, `tests/png_decode_owned_test.cpp` | `IMG-PNG-LOAD` | o alocador substituído no executável de teste, com as formas de vetor (`operator new[]` e `operator delete[]`): no sucesso, exatamente dois pedidos, de `min_pixels_bytes` e de `min_scratch_bytes`; a área de trabalho devolvida antes do retorno; os pixels devolvidos pelo `delete[]` do executável quando o `gltfx_png_owned_image` morre; cada pedido falhado de propósito volta `out_of_memory` pela ficha. No Windows compartilhado, esse alocador não alcança a DLL (medido ao vivo em 25/08/2026, `tests/harness/win_dll_alloc_hook.hpp`): só vê o pedido feito do lado do consumidor. **O caso não pode ser pulado na perna `Windows - compartilhado`.** Proibido instalar o `win_dll_alloc_hook` e recompilar `.cpp` da biblioteca dentro do teste. Nos alvos Linux e no modo estático, um alocador serve o processo inteiro: o teste prova os pedidos e os tamanhos, não o lado (limite declarado). Sob ASan, não aplicável, como os outros testes de falta de memória |
| P-63 | o atalho pede só os pixels e a área de trabalho; acima dos limites não pede nada; dentro deles pede os pixels declarados; a falta de memória vira `out_of_memory` com o nome do pedido (K-4) | `png_decode_owned.hpp:31-50` | `owned_above_limits_asks_for_nothing`, `owned_within_limits_asks_for_declared_pixels` e `owned_allocation_failures_by_name`, `tests/png_decode_owned_test.cpp`; `noexcept_alloc_test` | `IMG-PNG-LOAD` | alocador global substituído e armado, como em `tests/err_no_alloc_test.cpp`; `static_assert(std::is_nothrow_move_constructible_v<gltfx_png_owned_image>)`; o portão de `noexcept` vê os dois pedidos dentro de `try` eficaz (sabotagem medida nesta rodada, §8, F9). Limite declarado: na depuração da Microsoft, a ficha passa pelo `err_context`, sítio da família A que o portão não vê, e o teste roda em `Release` (DIV-10) |
| P-64 | a imagem do atalho tem linhas mínimas, `pixels_bytes = height * bytes_per_row`, e só se move | `png_decode_owned.hpp:54-62` | `owned_image_shape_and_move_only`, `tests/png_decode_owned_test.cpp` | `IMG-PNG-LOAD` | aritmética sobre o IHDR; `static_assert(!std::is_copy_constructible_v<...>)` |
| P-65 | as recusas do atalho, na ordem; na recusa nada é entregue e tudo é devolvido | `png_decode_owned.hpp:64-73` | `owned_refusals_in_order_and_nothing_kept`, `tests/png_decode_owned_test.cpp` | `IMG-PNG-LOAD` | o alocador conta tantos pedidos quanto devoluções |
| P-66 | o arquivo é lido inteiro antes da decodificação; os limites não limitam o arquivo | `png_file.hpp:18-21` | `whole_file_is_read_before_the_decode`, `tests/png_load_file_test.cpp` | `IMG-PNG-LOAD` | o alocador vê um pedido do tamanho do arquivo antes do pedido dos pixels |
| P-67 | as recusas do arquivo e depois as do atalho; todo erro leva o caminho, o da falta de memória dos pixels inclusive (DIV-08, item 2) | `png_file.hpp:45-56` | `load_file_success_missing_damaged_and_bomb` e `load_file_pixels_allocation_failure_carries_path`, `tests/png_load_file_test.cpp` | `IMG-PNG-LOAD` | arquivo real numa pasta temporária, como no `asset_load_test`; o alocador do executável armado para falhar no pedido dos pixels |
| P-68 | `limit_exceeded` é o 9, com o nome `"limit_exceeded"`; o teto pode ser o de `std::size_t` | `err_code.hpp:116-126` (W-PNG-1) | `limit_exceeded_is_9_and_named`, `tests/err_code_test.cpp` | `IMG-PNG-CHUNKS` | o número e o nome escritos no teste |
| P-69 | cada forma nova, de cada tipo de cor que ela aceita | Acréscimo da W-PNG-2, `png_decode.hpp` (os seis enumeradores) | `each_form_from_every_type_and_depth`, `tests/png_outputs_test.cpp` | `IMG-PNG-OUTPUTS` | pixel de origem do gerador; a fórmula da §13.12 para subir a profundidade; a ordem de bytes lida do alvo |
| P-70 | forma que a imagem não pode tomar é recusada por nome | Acréscimo da W-PNG-2, `png_decode.hpp` (recusas da chamada de tamanhos) | `forms_this_image_cannot_take_refused`, `tests/png_outputs_test.cpp` | `IMG-PNG-OUTPUTS` | cinza de imagem colorida; índice de imagem sem paleta |
| P-71 | contagem de bytes que não cabe em `std::size_t` vira `limit_exceeded` "pixels", na chamada de tamanhos e na decodificação, pela mesma conta (C-1, DIV-09) | `png_decode.hpp:172-173`, `:249-250`; as citações, `:174-177` e `:284-285` | `largest_rgba8_ihdr_sizes_without_refusal`, `tests/png_decode_sizes_test.cpp`; `byte_count_past_size_t_refused_at_the_seam`, `tests/png_byte_count_seam_test.cpp`, **teste de seam, declarado e contado como seam, nunca como de ponta a ponta** (regra 6 do isolamento, `CLAUDE.md`); na W-PNG-2, `byte_count_past_size_t_refused`, `tests/png_decode_sizes_test.cpp` | `IMG-PNG` (os dois primeiros); `IMG-PNG-OUTPUTS` (o caso público) | os números escritos no teste, nunca uma cópia da fórmula (DIV-09, condição 1). O primeiro caso: o IHDR de 2147483647 por 2147483647, com `max_width`, `max_height` e `max_pixels` no máximo, dá os tamanhos exatos sem recusa, `min_bytes_per_row` 8589934588 e `min_pixels_bytes` 18446744056529682436 (§8, F18); com os lados no limite padrão, de 2^24, o IHDR sairia antes, com `limit_exceeded` "width" (B-15; `png_info.hpp:53-59` e `:174-180`). O segundo chama a função interna de `src/image/` que faz a conta das duas chamadas, com largura, altura e bytes por pixel inteiros, sem valor de enumeração da W-PNG-2 (D-API-1): com 8 bytes por pixel, recusa; com 4, aceita e dá 18446744056529682436. A revisão da `IMG-PNG` confere por leitura que as duas chamadas chegam a essa função e que não há segunda conta. O caso público entra com o mesmo IHDR em `rgba16`, quando um arquivo passa a alcançar a recusa, e a citação continua verdadeira sem reescrita (condição 3) |
| P-72 | o entrelaçado decodifica como qualquer outra imagem | Acréscimo da W-PNG-2, `png_decode.hpp` | `every_size_up_to_33_matches_the_plain_image`, `tests/png_adam7_test.cpp` | `IMG-PNG-ADAM7` | a mesma imagem sem entrelaçamento, do gerador, em todo tamanho de 1 x 1 a 33 x 33; 16 bits com passo maior que o mínimo (CVE-2026-22695); 2147483647 x 1 recusado pelo limite antes de qualquer conta de linha (CVE-2014-9495) |
| P-73 | as formas que a textura não lê não levam rótulo | Acréscimo da W-PNG-2, `png_decode.hpp` | `non_texture_forms_carry_no_label`, `tests/png_outputs_test.cpp` | `IMG-PNG-OUTPUTS` | `unspecified` escrito no teste |
| P-74 | a paleta na informação | Acréscimo da W-PNG-2, `png_info.hpp` | `palette_of_every_length_with_trns`, `tests/png_palette_info_test.cpp` | `IMG-PNG-OUTPUTS` | PLTE e tRNS que o gerador escreveu |
| P-75 | o fuzzer cobre os caminhos novos | Acréscimo da W-PNG-2 (as duas fatias) | os alvos da P-05, estendidos | `IMG-PNG-ADAM7`, `IMG-PNG-OUTPUTS` | o mesmo da P-05 (critério acrescido pela D-WP1-0023) |
| P-76 | várias threads que leem e decodificam o mesmo arquivo recebem cada uma a resposta de uma thread sozinha (I-2: só o que o teste mede) | `png_decode.hpp:95-98` | `concurrent_reads_and_decodes_agree`, `tests/png_decode_concurrent_test.cpp` | `IMG-PNG` | o resumo esperado do gerador; é amostra, e o texto não a chama de prova da ausência de corrida |
| P-77 | as regras do bKGD: lugar, uma vez, comprimento pelo tipo de cor, índice abaixo das entradas do PLTE, bits acima da profundidade zerados (DIV-06) | `png_info.hpp:102-106` | `bkgd_rules_broken_once`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.4.1 e a tabela do DIV-06; cada regra quebrada uma vez, contada em `ancillary_dropped_malformed` |
| P-78 | as regras do pHYs: antes do IDAT, uma vez, 9 bytes, unidade 0 ou 1; pixels por unidade como estão, 0 inclusive | `png_info.hpp:107-109`, `:234-247` | `phys_rules_broken_once`, `tests/png_ancillary_test.cpp`; `phys_in_both_units`, `tests/png_info_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.4.3; os valores que o gerador escreveu |
| P-79 | o bKGD e o pHYs lidos de volta como estão; ausente ou descartado lê zero; só os campos do tipo de cor são escritos | `png_info.hpp:219-232`, `:275-281` | `bkgd_in_each_colour_type`, `tests/png_info_test.cpp` | `IMG-PNG-CHUNKS` | o bKGD que o gerador escreveu em cada tipo de cor, na profundidade da imagem |
| P-80 | as regras do sBIT, do mDCV e do cLLI; quebrou, descarta e conta (DIV-06) | `png_color.hpp:39-47` | `sbit_mdcv_clli_rules_broken_once`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.2.4, §11.3.2.7 e §11.3.2.8 e a tabela do DIV-06 |
| P-81 | o mDCV sem cICP guardado até o primeiro IDAT é descartado; o cICP descartado leva o mDCV junto | `png_color.hpp:43-45` | `mdcv_without_kept_cicp_dropped`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | a frase *"a cICP chunk must accompany the use of mDCV"* da §11.3.2.7 (citada pelo CTO); arquivos com mDCV sem cICP, com cICP quebrado, e com os dois válidos |
| P-82 | o sBIT, o mDCV e o cLLI não decidem nada: não mudam `deciding_chunk`, `interpretation` nem o rótulo dos pixels | `png_color.hpp:22-25` | `sbit_mdcv_clli_decide_nothing`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | cada arquivo com e sem os três: a mesma decisão e a mesma interpretação |
| P-83 | os campos do sBIT, do mDCV e do cLLI saem como estão; ausente lê zero; a estrutura de cor só cresce no fim | `png_color.hpp:132-166`, `:186-193` | `sbit_mdcv_clli_read_back`, `tests/png_color_test.cpp` | `IMG-PNG-CHUNKS` | os bytes que o gerador escreveu; `static_assert` de `offsetof` dos campos novos depois de `chromaticities` |
| P-84 | o bKGD e o sBIT não mudam pixel nenhum: a imagem nunca é composta sobre o fundo, e a escala parte da profundidade cheia | `png_decode.hpp:131-134` | `background_and_significant_bits_change_no_pixel`, `tests/png_decode_parity_test.cpp` | `IMG-PNG` | o mesmo resumo do pixel de origem com e sem bKGD e sBIT |
| P-85 | as regras do fcTL depois do primeiro IDAT: só depois de um acTL guardado, 26 bytes, `dispose_op` de 0 a 2, `blend_op` 0 ou 1, o quadro dentro da imagem do IHDR, somado sem dar a volta (I-4) | `png_info.hpp:115-119` | `fctl_after_first_idat_rules_broken_once`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.6.2; um deslocamento perto de 2^32 que, somado à largura, daria a volta |
| P-86 | as regras do fdAT: só depois do primeiro IDAT e de um acTL guardado, pelo menos 4 bytes (I-4) | `png_info.hpp:120-121` | `fdat_rules_broken_once`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.6 (a frase *"fdAT chunks may not be of zero length"*, citada pelo revisor) |
| P-87 | o fcTL depois do primeiro IDAT e o fdAT que cumprem as regras contam em `ancillary_not_read`; o que quebra conta em `ancillary_dropped_malformed` | `png_info.hpp:84-95` | `valid_frame_chunks_counted_as_not_read`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | as contagens que o gerador escolheu |
| P-88 | limite declarado: os números de sequência e a contagem de quadros contra o acTL não são conferidos | `png_info.hpp:122-123` | `frame_sequence_and_count_not_checked`, `tests/png_ancillary_test.cpp` | `IMG-PNG-CHUNKS` | um arquivo com números de sequência e contagem errados conta igual ao arquivo certo |
| P-89 | as regras dos blocos de texto; quebrou, descarta e conta (D-WP1-0037, DIV-01) | `png_text.hpp:19-26` | `each_text_rule_broken_once`, `tests/png_text_test.cpp` | `IMG-PNG-CHUNKS` | §11.3.3; cada regra quebrada uma vez |
| P-90 | contar e depois receber: a contagem sai mesmo com `out` menor; os blocos em ordem de arquivo | `png_text.hpp:60-66` | `count_then_fill_in_file_order`, `tests/png_text_test.cpp` | `IMG-PNG-CHUNKS` | as contagens e a ordem que o gerador escolheu; `out` vazio, curto e do tamanho certo |
| P-91 | cada bloco sai como está, sem descomprimir nem converter; as vistas apontam para o arquivo | `png_text.hpp:13-17`, `:32-58` | `each_kind_read_back_as_stored`, `tests/png_text_test.cpp` | `IMG-PNG-CHUNKS` | os bytes que o gerador escreveu; os endereços das vistas comparados com o buffer do arquivo |
| P-92 | a leitura do texto tem as propriedades das leituras e a mesma recusa da caminhada | `png_text.hpp:60-66` | os casos da P-50 e da P-39 | `IMG-PNG-CHUNKS` (P-50), `IMG-PNG` (P-39) | os da P-50 e da P-39 |
| P-93 | o atalho de arquivo herda os sítios da família A de `file.hpp`, e só eles (I-1) | `png_file.hpp:27-35` | `noexcept_alloc_test` | `IMG-PNG-LOAD` | a linha de base congelada, linhas 58 e 59 (§8, F10): o portão reprova sítio novo e sítio que sumiu |
| P-94 | nas formas de 16 bits, os valores das amostras são os mesmos em todo alvo; os bytes, só entre máquinas da mesma ordem de bytes (I-3) | Acréscimo da W-PNG-2, `png_decode.hpp` (THE SAME EVERYWHERE) | `sixteen_bit_forms_compared_as_values`, `tests/png_decode_parity_test.cpp` | `IMG-PNG-OUTPUTS` | os valores `std::uint16_t` lidos na máquina, nunca o resumo dos bytes crus |
| P-95 | limite declarado, sem teste: na depuração da Microsoft, montar o contexto de uma recusa pode pedir memória dentro de uma função que prometeu não lançar, e sem essa memória o processo termina; vale para toda recusa que leva contexto (DIV-10) | `png_info.hpp:135-141`; `png_decode.hpp:24-30` e a remissão de `:60-61`; `png_decode_owned.hpp:40-46` | nenhum: limite declarado, contado à parte, nunca somado ao provado | a que publica cada linha: `IMG-PNG-CHUNKS` (`png_info.hpp`), `IMG-PNG` (`png_decode.hpp`), `IMG-PNG-LOAD` (`png_decode_owned.hpp`) | nenhum teste roda esse caminho, e ninguém o rodou no Windows (§8, INFERÊNCIA): por isso o texto diz "can". O sítio está registrado no `ESCOPO.md`, linha 1461 (§8, F19), e o conserto é o da Decisão 15, que o líder escolheu esperar (D-WP1-0040). A P-63 mantém a nota dela |



---

## 10. Apêndice B, fichas de recusa

A lista fechada das fichas de `rejected_value()`, em pares de ficha e código, como o consumidor as recebe. Todas são palavras fixas em `snake_case`, sem espaço (R7). `byte_offset()`: "bloco" é o início do bloco em falta, o primeiro byte do campo de comprimento; "não anexado" lê 0 (R4).

| # | Ficha | Código | Quando sai | `byte_offset()` | Teste |
|---|---|---|---|---|---|
| B-01 | `signature` | `parse_failure` | arquivo com menos de 8 bytes, ou sem a assinatura PNG | 0, que não se distingue de "não anexado"; o cabeçalho diz isso (K-5) | `signature_wrong_at_each_byte_and_short_file` |
| B-02 | `chunk_length` | `parse_failure` | comprimento acima de 2147483647, ou bloco que não cabe no resto do arquivo | bloco | `each_walk_refusal_by_code_token_and_offset` |
| B-03 | `chunk_type` | `parse_failure` | byte do tipo que não é letra ASCII | bloco | `each_walk_refusal_by_code_token_and_offset` |
| B-04 | `chunk_crc` | `parse_failure` | bloco crítico com soma errada, com `verify_checksums` ligado | bloco | `checksums_checked_only_when_asked` |
| B-05 | `critical_chunk` | `unsupported` | bloco crítico desconhecido, inclusive o CgBI | bloco | `unknown_critical_and_cgbi_refused_by_name` |
| B-06 | `chunk_order` | `parse_failure` | bloco crítico fora do lugar, ou qualquer bloco, opcional inclusive, como primeiro bloco no lugar do IHDR (D-WP1-0173) | bloco | `critical_chunks_out_of_place_refused` |
| B-07 | `ihdr` | `parse_failure` | dados do IHDR que não têm 13 bytes | IHDR (8) | `ihdr_field_refusals_in_order` |
| B-08 | `width` | `parse_failure` | largura 0 ou acima de 2147483647 | IHDR (8) | `ihdr_field_refusals_in_order` |
| B-09 | `height` | `parse_failure` | altura 0 ou acima de 2147483647 | IHDR (8) | `ihdr_field_refusals_in_order` |
| B-10 | `color_type` | `parse_failure` | tipo de cor que não é 0, 2, 3, 4 nem 6 | IHDR (8) | `every_colour_type_and_bit_depth_pair` |
| B-11 | `bit_depth` | `parse_failure` | profundidade que o tipo de cor não permite | IHDR (8) | `every_colour_type_and_bit_depth_pair` |
| B-12 | `compression_method` | `parse_failure` | método de compressão diferente de 0 | IHDR (8) | `ihdr_field_refusals_in_order` |
| B-13 | `filter_method` | `parse_failure` | método de filtro diferente de 0 | IHDR (8) | `ihdr_field_refusals_in_order` |
| B-14 | `interlace_method` | `parse_failure` | entrelaçamento que não é 0 nem 1 | IHDR (8) | `ihdr_field_refusals_in_order` |
| B-15 | `width` | `limit_exceeded` | acima de `max_width` | IHDR (8) | `each_limit_at_its_value_passes_and_one_past_refuses` |
| B-16 | `height` | `limit_exceeded` | acima de `max_height` | IHDR (8) | `each_limit_at_its_value_passes_and_one_past_refuses` |
| B-17 | `pixels` | `limit_exceeded` | largura vezes altura acima de `max_pixels`; ou uma contagem de bytes da imagem, na forma pedida, que não cabe em `std::size_t` (C-1) | IHDR (8) | `each_limit_at_its_value_passes_and_one_past_refuses`; a contagem que não cabe em `std::size_t`: `largest_rgba8_ihdr_sizes_without_refusal` e `byte_count_past_size_t_refused_at_the_seam`, este um teste de seam, contado como seam (P-71, DIV-09); na W-PNG-2, `byte_count_past_size_t_refused` |
| B-18 | `plte` | `parse_failure` | PLTE vazio, sem múltiplo de 3, com mais de 256 entradas ou mais do que a profundidade indexa; PLTE em imagem cinza; imagem indexada sem PLTE antes do primeiro IDAT | bloco; no último caso, o primeiro IDAT | `plte_refusals_by_family` |
| B-19 | `iend` | `parse_failure` | IEND com dados | bloco | `end_of_file_cases` |
| B-20 | `image_data_missing` | `parse_failure` | IEND antes de qualquer IDAT | o IEND | `end_of_file_cases` |
| B-21 | `iend_missing` | `parse_failure` | arquivo que acaba depois da assinatura ou de um bloco inteiro, sem IEND (D-WP1-0174) | o tamanho do arquivo | `end_of_file_cases` |
| B-22 | `output_format` | `invalid_argument` | forma `unspecified` ou desconhecida (tamanhos, decodificação); ponte com forma que não é `rgba8`; na W-PNG-2, também forma que a imagem não pode tomar | não anexado | `unknown_output_format_values_refused_by_name`, `view_of_a_decode_passes_the_texture_check`; na ponte, também `bridge_refusals_in_order` (P-37); W-PNG-2: `forms_this_image_cannot_take_refused` |
| B-23 | `interlace_method` | `unsupported` | imagem entrelaçada, na W-PNG-1 (sai na W-PNG-2) | IHDR (8) | `interlaced_refused_by_name` |
| B-24 | `bytes_per_row` | `invalid_argument` | passo de linha menor que `min_bytes_per_row`; na ponte, passo menor que `width * 4`, a linha de `rgba8`, com a ficha e o sentido de `check_image_view()` (`decisao-cto-div.md`, seção R3b) | não anexado | `decode_argument_refusals_in_order`; na ponte, `bridge_refusals_in_order` (P-37) |
| B-25 | `pixels` | `invalid_argument` | pixels mais curtos que `height * bytes_per_row`, contado sem dar a volta, ou que se sobrepõem ao arquivo; na ponte, span curto, contado do mesmo jeito (C-1) | não anexado | `decode_argument_refusals_in_order`, `overlapping_buffers_refused_by_name` e `height_2_bytes_per_row_2_pow_63_empty_pixels_refused` (nos dois testes, P-31 e P-37); na ponte, também `bridge_refusals_in_order` (P-37) |
| B-26 | `scratch` | `invalid_argument` | área de trabalho mais curta que `min_scratch_bytes`, ou que se sobrepõe ao arquivo ou aos pixels | não anexado | `decode_argument_refusals_in_order`, `overlapping_buffers_refused_by_name` |
| B-27 | `zlib_header` | `parse_failure` | os dois primeiros bytes quebram a RFC 1950, §2.2 | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-28 | `zlib_dictionary` | `parse_failure` | dicionário prévio pedido | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-29 | `deflate_block_type` | `parse_failure` | bloco do tipo reservado 3 | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-30 | `deflate_stored_length` | `parse_failure` | bloco armazenado com comprimento e complemento em desacordo | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-31 | `deflate_code_lengths` | `parse_failure` | mais de 286 códigos de literal ou comprimento, ou mais de 30 de distância; repetição de comprimento de código sem comprimento antes dela, ou que passa do último código; código de Huffman cheio demais, incompleto fora do caso da RFC, ou sem fim de bloco | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-32 | `deflate_symbol` | `parse_failure` | código de comprimento que a RFC 1951 não define: 286, 287, e o 284 com extra 31, recusado pelo texto estrito embora o oráculo aceite (D-WP1-0073; marca da §2.1) | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-33 | `deflate_distance` | `parse_failure` | código de distância 30 ou 31, ou distância antes do primeiro byte | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-34 | `image_data_truncated` | `parse_failure` | os dados acabam antes da última linha | o primeiro IDAT | `each_image_data_refusal_by_name_at_first_idat` |
| B-35 | `filter_type` | `parse_failure` | tipo de filtro de linha acima de 4 | o primeiro IDAT | `every_filter_type_byte_value` |
| B-36 | `palette_index` | `parse_failure` | índice igual ou além do número de entradas | o primeiro IDAT | `palette_index_at_and_past_entries_refused` |
| B-37 | `zlib_checksum` | `parse_failure` | o fluxo acaba com a última linha e o Adler-32 não confere, com `verify_checksums` ligado | o primeiro IDAT | `image_data_checksum_only_when_asked` |
| B-38 | `pixels` | `out_of_memory` | o atalho não conseguiu os pixels; pelo atalho de arquivo, com o caminho | não anexado | `owned_allocation_failures_by_name`, `load_file_pixels_allocation_failure_carries_path` |
| B-39 | `scratch` | `out_of_memory` | o atalho não conseguiu a área de trabalho | não anexado | `owned_allocation_failures_by_name` |
| B-40 | `width` e `height` | `invalid_argument` | na ponte, um lado de `decoded` é zero: `width` primeiro, depois `height`, antes de todas as outras recusas da ponte, como `create_texture()` recusa (`decisao-cto-div.md`, seção R3). São fichas da ponte, separadas das homônimas do IHDR (B-08, B-09, B-15 e B-16), que usam outro código | não anexado | `zero_side_refused_by_name_before_pixels` e `bridge_refusals_in_order` (P-37) |
| B-41 | `pixel_format` | `invalid_argument` | na ponte, o rótulo de `decoded` é `unspecified` ou um valor que esta versão não conhece, com a ficha e o sentido de `check_image_view()`, depois de `output_format` e antes de `bytes_per_row` e de `pixels` (`decisao-cto-div.md`, seção R3b). É ficha de `core/image_view.hpp`, nova nesta lista | não anexado | `bridge_refusals_in_order` (P-37) |

**As mudanças contra a lista inicial da D-W8-1877** são as seis da decisão do CTO sobre o DIV-07 (`decisao-cto-div.md`, seção DIV-07, D-WP1-0038): `output` virou `pixels`; entraram `chunk_type` e `iend`; `scratch` ganhou `out_of_memory`; as recusas dos dados da imagem apontam o primeiro IDAT, **emenda da D-W8-1877**, que dizia "o início do bloco culpado"; e o 0 de `signature` fica escrito. Fora delas, a seção R3 do mesmo arquivo deu à ponte as fichas `width` e `height` com `invalid_argument` (B-40), e a seção R3b deu a ela a ficha `pixel_format` (B-41), nova na lista, e a `bytes_per_row` (B-24), que já estava nela. A ficha `image_data_trailing` não existe, porque o líder escolheu ignorar os IDAT que sobram (D-WP1-0037, DIV-04). Os blocos de texto, o bKGD, o pHYs, o sBIT, o mDCV, o cLLI, o fcTL e o fdAT nunca recusam, salvo como primeiro bloco no lugar do IHDR (D-WP1-0173): entram pelas regras de bloco auxiliar, que descartam e contam sem ficha nova.

**Os erros de `gltfx_load_file_bytes()`** (`not_found`, `invalid_argument`, `io_failure`, `out_of_memory`) passam pelo atalho de arquivo como vieram, com o caminho; as fichas deles são as de `file.hpp`, e nenhuma é nova.

---

## 11. R1 → onde foi resolvido

Uma linha por achado da revisão R1 (`revisao-r1.md`), com a decisão do CTO (`decisao-cto-div.md`, seção R1) e o lugar do texto.

| Achado | Classe | Decisão do CTO | Onde foi resolvido |
|---|---|---|---|
| C-1, a conta `height * bytes_per_row` sem teste de estouro | CRÍTICO | aceito como o revisor pediu | recusa "pixels" da decodificação e da ponte na forma de `check_extent()`, com o texto dizendo que a conta não dá a volta: `png_decode.hpp:253-256`, `:313-314`; o caso `2^63` por nome nas citações, `:286-288` e `:315-318`, e no Apêndice A, P-31 e P-37; a recusa de `std::size_t` já na W-PNG-1, `png_decode.hpp:172-173` e `:249-250`, P-71 e B-17 (sem citar a W-PNG-2); o comentário de `limit_exceeded` cobre o teto de `std::size_t`, `err_code.hpp:116-121`. O caso que faz a recusa de `std::size_t` sair na W-PNG-1 é o teste de seam do DIV-09 (§7.1; P-71) |
| I-1, o atalho de arquivo herda a família A, e o texto ao líder dizia que não | IMPORTANTE | aceito: sai a frase ampla; a família A do atalho de arquivo não sai nesta API | sai a frase ampla. Na segunda rodada ela ainda sobrava no MEMORY de `png_decode_owned.hpp`, como "and the process goes on", e esta linha dizia que ela não entrava em cabeçalho nenhum (`revisao-r2.md`, I-1 residual). Nestes ajustes a frase saiu (D-WP1-0040; `png_decode_owned.hpp:36-40`), e o `grep` de `process goes on` nas quatro versões dá zero (§8, F20). Ela não vale por inteiro nem para o atalho de memória, porque a ficha do erro passa pelo `err_context` (§8, F19): os três cabeçalhos que prometem que a chamada volta levam a ressalva do DIV-10. O atalho de arquivo diz a herança no próprio cabeçalho, `png_file.hpp:27-35`; a R3 da §3 separa os dois atalhos; a nota de escopo na §7.2, que não foi reescrita; o portão de `noexcept` rodado com os cabeçalhos plantados, sem sítio novo, mais a sabotagem (§8, F9); a pergunta ao líder, §12, item 1, respondida (D-WP1-0040) |
| I-2, concorrência provada por amostra, sem TSan | IMPORTANTE | "by construction", sem TSan | o parágrafo THREADS como bloco próprio, "by construction", com o porquê, `png_decode.hpp:86-93`; o teste citado só para o que mede, `:95-98`; o portão conta 3 "por construcao" a partir da `IMG-PNG` (§8, F15); Apêndice A, P-08 e P-76 |
| I-3, ordem de bytes da máquina contra THE SAME EVERYWHERE | IMPORTANTE | a ordem da máquina fica; exceção nomeada | frase acrescentada no Acréscimo da W-PNG-2 de `png_decode.hpp`, sem reescrever a da W-PNG-1, e citação de `png_decode_parity_test` com as formas de 16 bits comparadas como valores; Apêndice A, P-94 |
| I-4, fdAT não validado, e fcTL só antes do IDAT | IMPORTANTE | aceito, reconciliando com a D-W8-1885 | `png_info.hpp:84-91` (o válido conta em `ancillary_not_read`), `:115-121` (as regras), `:122-123` (o limite declarado); Apêndice A, P-85 a P-88 |
| K-1, o portão de `noexcept` não enxerga `make_unique_for_overwrite` | COSMÉTICO | o pedido com `new` dentro do `try`; o portão não muda | `png_decode_owned.hpp:84-96`; a sabotagem prova que o portão vê o pedido e o `try` (§8, F9) |
| K-2, "ANY BYTES" provado por varredura finita | COSMÉTICO | o texto diz que a prova é a varredura mais o fuzzer | `png_decode.hpp:61-64` e `png_info.hpp:143-145`; a frase do fuzzer é da `IMG-FUZZ`, no segundo commit (D-W8-374, §2; DIV-12) |
| K-3, o rótulo diz "how to read" | COSMÉTICO | "what the deciding declaration says" | `png_decode.hpp:212-213` e `:53-54` |
| K-4, "asks for nothing" só vale acima dos limites | COSMÉTICO | distinguir acima e dentro dos limites | `png_decode_owned.hpp:33-36` e `:47-50`; Apêndice A, P-63 |
| K-5, o 0 da `signature` sem ressalva no cabeçalho | COSMÉTICO | a ressalva entra no cabeçalho | `png_info.hpp:32-36`; Apêndice B, B-01 |
| K-6, a perna Windows do catálogo da R6 | COSMÉTICO | limite declarado na linha da R6 | §3, R6; §6, catálogo (a) e limite 3 |

**R2 → onde foi resolvido.** Uma linha por achado da revisão R2 (`revisao-r2.md`) e por decisão tomada sobre ela, com o lugar do texto. A lista completa dos trechos que estes ajustes mudam, que é o que o revisor confere (D-WP1-0040), vem logo depois dos gêmeos, abaixo.

| Item da R2 | Classe ou origem | Decisão | Onde foi resolvido |
|---|---|---|---|
| I-1 residual: o MEMORY de `png_decode_owned.hpp` ainda dizia "and the process goes on" | IMPORTANTE | do líder, D-WP1-0040, *"Corrigir a frase e aceitar (Recomendado)"* | a frase saiu de `png_decode_owned.hpp:36-40`, que agora diz que a chamada devolve `out_of_memory` com a ficha "pixels" ou "scratch" como contexto, o antecedente de "that context" na ressalva do DIV-10 (`:40-46`). Os gêmeos em prosa: a linha I-1 da tabela R1, acima; a §3, R3; a §4, linha "R1 do CTO, I-1"; a P-63, sem "e o processo segue". O `grep` de `process goes on` nas quatro versões dá zero (§8, F20) |
| C-1-a: o caso `height = 0` sem nome na P-31 e na P-37 | COSMÉTICO | o pedido do revisor, sem decisão nova; na conferência dos trechos, o aceite da ponte com lado zero saiu IMPORTANTE (`revisao-r3-trechos.md`, item 3a), e o CTO decidiu a recusa (`decisao-cto-div.md`, seção R3, opção A) | P-37: a ponte recusa lado zero por nome, `width` e depois `height`, antes de `output_format` e de `pixels` (`png_decode.hpp:304-306`), com a citação em `:315-318`; o caso `zero_side_refused_by_name_before_pixels`, em três variantes, e nenhuma devolve `ok()`; a B-40. P-31: o caso nomeado com o que acontece de fato, porque nenhum arquivo leva altura 0 à conta da decodificação: o IHDR de altura 0 sai antes, pela ficha `height` (B-09); na ponte, o lado zero também sai antes da conta (P-37) |
| DIV-09: a recusa de `std::size_t` sem entrada que a alcance em 64 bits | divergência do redator, para o CTO | do CTO, opção (a), com três condições (`decisao-cto-div.md`, seção R2) | as citações de `png_decode.hpp:174-177` e `:284-285`; a P-71, com os dois nomes novos e o seam contado como seam; a B-17; a §6, os nomes de teste; a F5 (22, 24 e 27 testes citados); a F15, com o limite do portão medido; a F21. A citação da ponte não ganha o teste de seam (§7.1). O `onda2.py` da sonda casa a citação nova, e a diferença da W-PNG-2 a mostra como contexto, sem `-` nem `+` |
| DIV-10: a frase da depuração da Microsoft no atalho de memória | divergência do redator, para o CTO | do CTO, opção (a), estendida aos gêmeos (idem) | a mesma ressalva, uma forma só, em `png_info.hpp:135-141`, `png_decode.hpp:24-30` e `png_decode_owned.hpp:40-46`, cada uma na fatia que publica o parágrafo; a remissão curta de ANY BYTES, `png_decode.hpp:60-61`, fora das linhas da `IMG-FUZZ`; `png_file.hpp:33-34` passa a citar a R3 e as Decisões 13 e 15 (o gêmeo do I-1 que o CTO apontou); a P-95, contada à parte; a §3, R3; a F20 |
| DIV-11: o sentido de `limit_exceeded` com o teto de `std::size_t` | divergência do redator, para o CTO | do CTO, opção (a) (idem); ratificado pelo líder, D-WP1-0040, *"Ratifico (Recomendado)"* | sem mudança no texto: o comentário sai inteiro na `IMG-PNG-CHUNKS` (`err_code.hpp:116-126`); a §2.7 diz a decisão; a §7.1; a §12, item 2 |
| DIV-12: as duas frases do fuzzer | divergência do redator, para o CTO | do CTO, opção (a), em dois commits (idem) | a linha da `IMG-FUZZ` na tabela de fatias da §2; as faixas de `png_decode.hpp` e `png_info.hpp`, pelo gerador da sonda (`monta.py`); a P-05; a F5. As frases ficam como estavam, byte a byte (`png_decode.hpp:63-64`, `png_info.hpp:145`) |
| DIV-13: a ponte não conferia o rótulo nem o passo que `create_texture()` confere | divergência do redator, para o CTO, na conferência estreita da correção da ponte (`revisao-r3b.md`) | do CTO, opção (A) (`decisao-cto-div.md`, seção R3b, D-WP1-0045) | as entradas de "pixel_format" e de "bytes_per_row" na lista de recusas da ponte, depois de "output_format" e antes de "pixels" (`png_decode.hpp:309-312`); a R4 da §3; a P-37; a B-24, com a recusa do passo da ponte; a B-41, nova; a frase da §10 sobre as mudanças contra a D-W8-1877; a §7.1. A forma da conferência no código fica com a `IMG-PNG` (os gêmeos, abaixo) |
| DIV-14: a citação dizia "in this order", e os casos só provavam parte da ordem | divergência do redator, para o CTO, idem | do CTO, opção (A), com a ordem inteira (idem) | a citação da ponte, na redação do CTO, com o "in this order" mantido (`png_decode.hpp:315-318`); a P-37, com o caso `bridge_refusals_in_order` na lista de casos e no oráculo; o caso nas fichas da ponte do Apêndice B (B-22, B-24, B-25, B-40 e B-41); a §7.1. O que o caso não alcança está na errata R4, no fim desta seção |
| A justificativa do I-1 da R1, retirada pelo CTO | decisão do CTO na R2 | o resultado do I-1 não muda; o motivo passa a ser a sequência decidida na Decisão 15 | a F16; a §12, item 1 |
| A ratificação da D-WP1-0038 | do líder | DIV-06 e DIV-07, D-WP1-0040, *"Ratifico as duas (Recomendado)"*; DIV-02 e DIV-08, D-WP1-0041, *"Ratifico as duas (Recomendado)"* | a §4, as linhas da D-WP1-0038; a §7.1; a §12, item 2 |
| A família A no PNG (§12, item 1) | do líder | D-WP1-0040, *"Esperar o conserto geral (Recomendado)"* | a §3, R3; a §12, item 1 |
| A frase da árvore no cabeçalho da R2 | achado do redator nesta passada | correção de fato, sem decisão | o cabeçalho deste documento e a F1: o `42b8bf0e` mudou `src/compression/deflate_format.hpp` e `tests/compression_format_test.cpp` depois do `914fedf5`, e a R2 dizia que nada mudara em `src/` nem `tests/`. O texto proposto não cita esses arquivos |

**Gêmeos que não são do redator** (vão às ordens de serviço das fatias, que os editam no commit delas):
- **`IMG-PNG-CHUNKS`**, em `docs/api-conventions.md`, R3: a frase vencida da linha 64 passa a dizer que o conserto está decidido (Decisão 15) e que a catraca segura a contagem até ele chegar; e entra a frase que nomeia o contexto do erro como sítio da família A (`ESCOPO.md`, linha 1461). É a primeira fatia que publica cabeçalho com a ressalva do DIV-10 apontando para a R3 (F16).
- **`IMG-FUZZ`**, no `TODO.md`: a linha dela ganha o escopo das duas frases e os dois commits (DIV-12).
- **`IMG-PNG`**: os dois testes do DIV-09, com a revisão por leitura da condição 1 (P-71). E, do DIV-13, a forma da conferência da ponte: ela não carrega uma segunda cópia da regra que divirja de `check_image_view()`. Se as camadas (L-19) permitirem, a ponte chama a mesma conferência; se não, a forma é do `tech-lead` da fatia, e a revisão pesada confere por leitura que as duas regras dizem o mesmo. O texto público não muda com essa escolha (`decisao-cto-div.md`, seção R3b). E, da errata R4, os valores que a P-37 fixa entram no critério de pronto da fatia, como exigência a mais: a variante de largura 0 do `zero_side_refused_by_name_before_pixels`, com `height = 1`, `bytes_per_row = 4` e `pixels` vazio, e os valores de partida do `bridge_refusals_in_order` (D-WP1-0050). E, da errata N4, a tabela do `each_image_data_refusal_by_name_at_first_idat` ganha as quatro entradas novas da ficha "deflate_code_lengths" e o 284 com extra 31 recusado como "deflate_symbol", cada uma com o veredito do oráculo ao lado; no 284, o veredito é `ok`, e a entrada o registra como divergência declarada, pelo nome (D-WP1-0068). O mapa das recusas internas do inflate para as fichas está na errata N4, §4 (D-WP1-0064).

**Os trechos que estes ajustes mudam**, tirados do `diff` entre `auditoria-api-png.r2.md` e este arquivo, com as referências `arquivo:NN` normalizadas (`sonda/logs/r2-r3.normdiff`). Fora deles, só mudaram números de linha: as referências remapeadas (§8, F17), os números das faixas por fatia da §2, a coluna "Onde nasce" da tabela da §6 e os cabeçalhos de trecho das diferenças da W-PNG-2.
- **Os cabeçalhos (§2):** `png_decode.hpp:24-30` (a ressalva), `:60-61` (a remissão), `:174-177` e `:284-285` (as citações do DIV-09); `png_info.hpp:135-141`; `png_decode_owned.hpp:36-46`; `png_file.hpp:33-35`. Na diferença da W-PNG-2, a citação de `png_decode.hpp:174-177` entra como contexto, sem `-` nem `+`.
- **O texto do DIV-12 e do DIV-11 na §2:** a linha da `IMG-FUZZ` na tabela de fatias; a nota das faixas da `IMG-FUZZ` em `png_decode.hpp` e `png_info.hpp`; o parágrafo de abertura da §2.7.
- **O topo e o §1:** Natureza, Ordens, Insumos, Árvore lida e Carimbos; o §1.
- **§3:** na R3, o primeiro item (a exceção da depuração da Microsoft) e o item da família A.
- **§4:** a linha da P7; as quatro linhas da D-WP1-0038, com a ratificação; a linha "R1 do CTO, I-1"; as oito linhas novas, da R2 do CTO e das D-WP1-0040 e D-WP1-0041.
- **§6:** o parágrafo dos nomes de teste do DIV-09; a legenda da tabela do portão; o parágrafo depois dela.
- **§7.1:** as linhas DIV-02, DIV-06, DIV-07 e DIV-08 (a ratificação); as linhas DIV-09 a DIV-12, no lugar dos blocos de opções, que saíram.
- **§8:** F1, F3, F4, F5, F6, F7, F9, F14 (a saída da A3), F15, F16 e F17; a F20 e a F21, novas; dois itens da INFERÊNCIA (o `std::size_t` de 64 bits e as fases da tradução); o NÃO executado.
- **§9:** a abertura; P-05, P-31, P-37, P-63 e P-71; a P-95, nova.
- **§10:** a B-17.
- **§11:** as linhas C-1, I-1 e K-2 da tabela R1; esta tabela R2, os gêmeos e esta lista.
- **§12:** a abertura; a linha "Resolvido" dos itens 1 e 2; o item do DIV-11.

**A correção da ponte: os trechos que ela muda** (`decisao-cto-div.md`, seção R3), tirados do `diff` entre `auditoria-api-png.r3.md` e este arquivo. É o que a conferência que falta lê. Fora deles, só mudaram números de linha: as referências que apontam para a ponte (§3, R1; §4, D-API-5 e "R1 do CTO, C-1"; a linha C-1 da tabela R1, acima), a última faixa de `png_decode.hpp` na §2 e a coluna "Onde nasce" das linhas N-028 e N-032 da §6. A §6 não tinha o nome do caso que saiu, e por isso não há nome a trocar nela.
- **O cabeçalho (§2):** a entrada do lado zero na lista de recusas da ponte, `png_decode.hpp:304-306`, e a citação, `:315-318`.
- **§9:** a P-37 (a promessa, a faixa, o caso novo e o oráculo); a P-31, na frase sobre a ponte, que dizia que a guarda de `check_extent()` só se alcançava por ela.
- **§10:** a B-40, nova; a frase das mudanças contra a lista inicial da D-W8-1877.
- **§11:** a linha C-1-a da tabela R2, que remete à seção R3; na mesma tabela, a frase do DIV-09 sobre a citação da ponte; esta lista.
- **§7.1:** a linha do DIV-09, que contava duas recusas na ponte e passa a dizer só "as recusas dela".
- **§6 e §8:** o parágrafo depois da tabela do portão e a F7 (a palavra `it` que a função passou a extrair); a F22, nova; o NÃO executado.
- **O topo e o §1:** Ordens, Insumos e Carimbos; o §1.

**DIV-13 e DIV-14: os trechos que a R3b muda** (`decisao-cto-div.md`, seção R3b), tirados do `diff` entre `auditoria-api-png.r3b-antes.md` e este arquivo (`sonda/logs/r3c-r3b-vs-novo.diff`). É o que o main confere. Fora deles, só mudaram números de linha: as referências que apontam para a ponte da entrada de "pixels" em diante (§3, R1; §4, D-API-5 e "R1 do CTO, C-1"; §7.1, DIV-09; as linhas C-1 e C-1-a, acima; a lista da correção da ponte, acima), a última faixa de `png_decode.hpp` na §2 e a coluna "Onde nasce" das linhas N-028 e N-032 da §6.
- **O cabeçalho (§2):** as entradas de "pixel_format" e de "bytes_per_row" na lista de recusas da ponte, `png_decode.hpp:309-312`, e a citação, `:315-318`.
- **§3:** na R4, o item da ponte, novo.
- **§9:** a P-37 (a promessa, a faixa, a lista de casos, o segundo caso e o caso novo, com o oráculo dele).
- **§10:** a B-41, nova; a B-24 e a B-40, na recusa e no teste; a B-22 e a B-25, no teste; a frase das mudanças contra a lista inicial da D-W8-1877.
- **§11:** as linhas DIV-13 e DIV-14 da tabela R2; o gêmeo da `IMG-PNG`; esta lista; a errata R4, abaixo.
- **§7.1:** as linhas DIV-13 e DIV-14, novas.
- **§6 e §8:** o parágrafo depois da tabela do portão; a F7; a F22, na referência da citação, que passa a remeter à F23; a F23, nova; o NÃO executado.
- **O topo e o §1:** Ordens, Insumos e Carimbos; o §1.

**Errata R4 do CTO** (`.trabalho/wpng1/decisao-cto-fecho-api.md`, §2). A passada da R3b registrou aqui dois limites, sem DIV nova e sem mudar o texto que o CTO tinha ditado. O CTO os fechou nesta errata, sem rodada nova de revisão (GL-12; D-WP1-0048). As medições daquela passada ficam abaixo, como prova.
1. **O nome do caso fora da citação: o erro era da conferência da R3b, não do texto (D-WP1-0049).** A seção R3b pedia, no `grep` do main, contagem diferente de zero de `bridge_refusals_in_order` "na citação, na P-37 e no Apêndice B". A citação que a mesma seção ditou no item 2, e que o cabeçalho traz palavra por palavra, não contém o nome do caso. Por isso a contagem dá zero no `png_decode.hpp` das três versões e não dá zero na P-37 nem no Apêndice B (`revisao-r3b.md`, "R3b aplicada"). Medido no `6bb46114`: nas quatro linhas que começam em cada `Proved by:` do `include/`, não aparece nenhum caso registrado por `GLINTFX_TEST` em `tests/`. A busca usou só os nomes com `_`: a extração também pegava `name`, da definição da macro (`tests/harness/test_registry.hpp:31`), e `nome` e `x`, de comentários de `tests/tools/test_name_inventory.py`. Nenhum dos três é caso, e nenhum caso registrado fica sem `_`. Sem o filtro, `name` casaria como palavra comum dentro de citação, por exemplo em `core/atlas_allocator.hpp:86`. Fora das citações, há cabeçalho que nomeia caso em prosa, como `core/angle.hpp:30` e `core/err.hpp:219` (`sonda/logs/r3c-casos-em-cabecalho.txt`). A citação da ponte segue, assim, o estilo da casa: cita o arquivo de teste e descreve o que ele prova. O caso segue nomeado na P-37 e no Apêndice B, e a exigência de contagem na citação saiu da lista de conferência.
2. **A citação e a P-37, corrigidas (D-WP1-0050).** Os seis defeitos não ficam todos ativos ao mesmo tempo. O passo se mede pela largura, e o span pela altura e pelo passo. Com largura 0, nenhum passo é menor que `width * 4`; com altura 0, nenhum span é curto. Logo, no caso novo:
   - "width" é provado antes de "height", "output_format" e "pixel_format". "height" é provado antes desses dois e de "bytes_per_row". De "output_format" em diante, cada recusa é provada antes de todas as que a seguem, desde que o passo de partida seja curto e não zero, e o span de partida, mais curto que a altura vezes esse passo (um `pixels` vazio basta). Com passo zero, o span pede zero bytes; com um span que só é curto diante do passo consertado, ele fica curto só depois do conserto. Nos dois casos, "pixels" só fica ativo no último passo.
   - "width" antes de "bytes_per_row" e "height" antes de "pixels" não têm entrada que separe as duas ordens, porque a segunda medida sai do lado zero. Nenhum teste prova esses dois pares, e nenhuma implementação os quebra.
   - "width" antes de "pixels" tem entrada que separa as duas ordens: largura 0, altura e passo não zero, span curto. O caso novo não a monta. Quem podia montá-la era a variante de largura 0 do `zero_side_refused_by_name_before_pixels`, e a P-37 não fixava a altura nem o passo dela.
   - Por isso a frase da citação na redação da R3b, *"every refusal present at once"*, dizia mais do que o caso entregava. A errata a trocou por *"for every two refusals that one input can carry at once"*, nas mesmas quatro linhas e sem mudar número de linha. A P-37 passou a fixar os valores de partida do `bridge_refusals_in_order`, com passo curto e não zero e `pixels` vazio, a condição escrita acima, e a variante de largura 0 do `zero_side_refused_by_name_before_pixels` ganhou `height = 1`, `bytes_per_row = 4` e `pixels` vazio, e prova "width" antes de "pixels". Com isso, todo par de recusas que uma entrada consegue reunir fica provado, e os dois pares que nenhuma entrada reúne não têm ordem observável.

**Errata N4 do CTO** (`.trabalho/wpng1/errata-n4-api-png.md`). Depois da medição da `IMG-INFLATE`, duas fichas dos dados da imagem mudaram, sem nome novo, sem código novo e sem mudar `byte_offset()` (D-WP1-0063):
1. **"deflate_symbol" manteve a cláusula do 284 com extra 31.** O oráculo aceita esse código como comprimento 258, e o líder decidiu recusar, pelo texto estrito (D-WP1-0073). É o único caso do kit em que o oráculo aceita e nós recusamos, e o teste do kit o declara pelo nome e o conta (D-WP1-0068). Recusar pode virar aceitar depois sem quebrar consumidor; aceitar e depois recusar quebraria.
2. **"deflate_code_lengths" ganhou as quatro recusas que o texto não descrevia:** mais de 286 códigos de literal ou comprimento, mais de 30 de distância, repetição de comprimento sem comprimento antes dela, e repetição que passa do último código (D-WP1-0060 e D-WP1-0064). O inflate e o oráculo recusam as quatro (as fixtures 12 a 15 do kit de inflate). Nenhuma entrada a que o texto anterior dava ficha mudou de ficha: as quatro são recusadas na leitura das tabelas do bloco, antes de qualquer símbolo.
3. **A linha DIV-14 da §7.1** deixou de afirmar que o caso começa com os seis defeitos ativos de uma vez, o que contradizia a errata R4 (D-WP1-0050). **A linha D-W8-1876 da §4** passou a dizer que a recusa ao pé da letra vale também onde o oráculo aceita.
4. **As linhas do cabeçalho continuam as mesmas:** a ficha "deflate_code_lengths" passou de três linhas para quatro, e a "deflate_symbol", de duas para uma (`png_decode.hpp:267-271`). Nenhuma referência `arquivo:NN` mudou, fora a da marca da B-32. Para caber nas mesmas cinco linhas, três trechos já aprovados mudaram de redação: "the single case" virou "the one case", "or that has no end-of-block code" virou "or with no end-of-block code", e "a length code RFC 1951 does not define (286 and 287, and 284 with the extra bits 31)" virou "a length code 286 or 287, or 284 with extra bits 31". Os dois primeiros não mudam o sentido. O terceiro recusa os mesmos três códigos, mas a linha deixou de dizer de onde vem a regra; quem a procura acha na B-32 e na marca da §2.1.

**Errata N5 do CTO** (`.trabalho/wpng1/errata-n5-api-png.md`). Três casos em que duas frases do texto aprovado apontavam respostas diferentes foram ao líder, e ele escolheu a opção recomendada em cada um. Nenhum nome, código ou assinatura mudou, e nenhuma referência `arquivo:NN` andou: as quatro trocas do cabeçalho mantêm a contagem de linhas de cada trecho.
1. **Bloco opcional antes do cabeçalho:** recusa o arquivo com `chunk_order`, no lugar do bloco (D-WP1-0173). A frase "bloco opcional nunca recusa" ganhou essa exceção, no cabeçalho, na P-47 e abaixo do Apêndice B. A libpng, a libspng e a stb_image recusam esse arquivo; o leitor do Go o aceita.
2. **Arquivo só com a assinatura:** `iend_missing`, com `byte_offset()` no fim do arquivo, que é 8 (D-WP1-0174). É a resposta de qualquer arquivo truncado entre dois blocos.
3. **Dois defeitos ao mesmo tempo no IHDR:** vale o campo que vem antes no arquivo. "width" antes de "height", "compression_method" antes de "filter_method", e nos limites "width", "height" e "pixels", nessa ordem (D-WP1-0175). É a ordem da libspng, que também para no primeiro defeito.

---

## 12. Para o líder

Os dois pontos que dependiam do senhor estão resolvidos, e a §12 não tem ponto aberto. O senhor respondeu em 29/11 (D-WP1-0040, de manhã, e D-WP1-0041, às 16:07), na opção recomendada de cada um. O texto de cada item fica como foi perguntado, com a resposta no topo. Na mesma resposta, o senhor mandou corrigir a frase que sobrava da segunda revisão e aceitar o texto, sem terceira rodada (D-WP1-0040).

**1. Programas compilados em modo de depuração no Windows, quando a memória acaba.**
- **Resolvido (D-WP1-0040):** *"Esperar o conserto geral (Recomendado)"*. As funções de PNG esperam o conserto geral da Decisão 15. O cabeçalho da leitura do disco avisa do defeito herdado, e o CTO decidiu que os cabeçalhos que prometem que a chamada volta também avisam do defeito da mensagem de erro, o da função de memória entre eles (DIV-10).
- **O efeito:** nesse modo, quando a memória acaba, as duas funções de PNG que reservam memória por conta própria podem encerrar o programa em vez de devolver o erro. A que lê do disco (`gltfx_png_load_file`), porque a leitura de arquivo comum da biblioteca já tem esse defeito. E as duas, porque a própria mensagem de "faltou memória" precisa de um pouco de memória, e cai no mesmo defeito. Fora desse modo de depuração, em qualquer sistema, elas devolvem o erro e o programa segue.
- **O que o senhor leu e precisa ser corrigido:** ao escolher o "dono simples da memória" (DIV-03), a opção dizia *"A falta de memória nunca derruba o programa de quem usa a biblioteca, nem quando ele compila em modo de depuração no Windows"*. Isso não vale por inteiro, e o texto proposto não o promete em lugar nenhum. O dono simples continua sendo a melhor das duas opções: o recipiente comum somaria mais pontos do mesmo defeito.
- **O que mudou desde a pergunta:** o CTO tratou o destino desse defeito como decisão ainda aberta (a Decisão 13 do `ESCOPO.md`). Mas a Decisão 15, do mesmo dia 18/09, registra a sua ordem de consertar a família inteira (*"eu quero que conserte os 140"*), em quatro passos, com a lista congelada como rede de proteção (§8, F16). Logo, a pergunta não é se o defeito fica; é se a leitura de PNG espera o conserto geral ou adianta uma parte dele.
- (1) **Recomendado:** as funções de PNG esperam o conserto geral da Decisão 15, que cobre a leitura de arquivo e a mensagem de erro. O cabeçalho da leitura do disco já avisa do defeito herdado, e nenhum ponto novo entra na lista congelada. Se o cabeçalho da função de memória também avisa é a pergunta DIV-10, do CTO.
- (2) Adiantar só a parte da leitura do disco: a função de PNG passaria a ler o arquivo para uma memória de dono simples, como a função de memória faz. Isso tira agora um dos dois pontos; o da mensagem de erro só sai com o conserto geral. O custo é a biblioteca ter duas maneiras de ler um arquivo até lá.

**2. A ratificação das decisões do CTO sobre a API de PNG (D-WP1-0038).** O CTO decidiu no modo autônomo onde moram as opções de leitura, quais blocos de informação extra o PNG entrega, as fichas de recusa e como se prova que a memória fica do lado de quem usa a biblioteca (detalhes em `decisao-cto-div.md`). Duas partes pedem o seu olho:
- **Resolvido:** a emenda e a tolerância, *"Ratifico as duas (Recomendado)"* (D-WP1-0040); o sentido do código de erro de limite, abaixo, *"Ratifico (Recomendado)"* (D-WP1-0040); e as outras duas decisões, onde moram as opções de leitura e a prova da memória, *"Ratifico as duas (Recomendado)"* (D-WP1-0041).
- **Uma emenda a uma decisão anterior (D-W8-1877, pelo DIV-07).** Quando os dados comprimidos da imagem estão quebrados, a biblioteca aponta onde esses dados começam no arquivo, e não o ponto exato da quebra. A resposta sai igual em todo sistema e em toda versão, e se testa exatamente; o custo é que quem investiga um arquivo quebrado recebe um ponto menos preciso. O CTO marcou esta como a parte que muda o que já estava decidido.
- **Uma tolerância que o próprio CTO pediu que o senhor olhe (DIV-06).** Um arquivo de imagem de alto brilho (HDR) que traz os dados do monitor onde foi masterizado, mas sem a etiqueta de cor que a norma exige junto, perde esses dados ao ser lido. A imagem abre igual; só a informação extra some, e a biblioteca conta que descartou um bloco.
  - (1) **Recomendado (o do CTO):** descartar e contar. Se um dia for preciso, aceitar esses arquivos depois não quebra ninguém.
  - (2) Guardar os dados mesmo sem a etiqueta. Quem já os lesse passaria a depender disso, e voltar atrás quebraria esses programas.
- **O sentido do código de erro de limite (DIV-11), acrescentado à ratificação na segunda rodada.** O código que a biblioteca devolve quando uma imagem passa dos limites cobre também a imagem cujo tamanho em bytes nem cabe na memória que um programa consegue usar. Só um arquivo hostil ou quebrado chega a esse caso, e para ele a resposta é a mesma: não decodificar. Subir os limites, nesse caso, não faz a imagem passar, e o texto diz isso.
