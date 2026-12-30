// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <cstring>
#include <print>
#include <string>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/sink.hpp>

#include "draw2d/embedded_program.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// embedded_program_test.cpp - R2D-BATCH, fatia B3b (docs/plano-w7d.md sec. 4.3, D-W7D-15,
// PLANO-errata.md D-API-10). Proves the compile-and-link of the embedded drawing program against a
// gl_function_table of FAKES: which token an error carries, that the driver's message goes to the
// log (as a field, truncated) and never into the error, and that no GL object outlives a failure.
//
// A DECLARED DOWNGRADE (GODS_LAWS.md GL-09): there is no real context here, so this proves the
// sequencing and the error/log routing, NEVER that a real driver accepts the GLSL text. That is
// the job of the first cell of tests/parity/draw2d_parity_test.cpp, which runs in the container
// against a real context.
//
// THE LITERAL TOKENS asserted below are the ones frozen in the header of B0 ("vertex_shader",
// "fragment_shader", "program_link"; event "draw2d_program_rejected", field "driver_log"), never
// through the internal constants the code uses (D-P1-5's rule).

using glintfx::gltfx_err_code;
using glintfx::gltfx_log_event;
using glintfx::gltfx_log_set_sink;
using glintfx::gltfx_log_severity;
using glintfx::gltfx_log_sink;
using glintfx::draw2d::create_embedded_program;
using glintfx::draw2d::destroy_embedded_program;
using glintfx::draw2d::embedded_program;
using glintfx::render::gl_function_table;
using glintfx::render::GLchar;
using glintfx::render::GLenum;
using glintfx::render::GLint;
using glintfx::render::GLsizei;
using glintfx::render::GLsizeiptr;
using glintfx::render::GLuint;

namespace {

constexpr GLenum k_vertex_shader = 0x8B31;
constexpr GLenum k_fragment_shader = 0x8B30;
constexpr GLenum k_compile_status = 0x8B81;
constexpr GLenum k_link_status = 0x8B82;
constexpr GLenum k_info_log_length = 0x8B84;

// What the fake driver does and what it saw.
struct fake_driver {
    bool fail_vertex = false;
    bool fail_fragment = false;
    bool fail_link = false;
    bool create_shader_fails = false;      // glCreateShader answers 0
    bool create_program_fails = false;     // glCreateProgram answers 0
    int calls_on_zero_program = 0;         // attach/link/getprogramiv/getinfolog on program 0
    std::array<bool, 8> shader_attached{}; // a shader attached is only MARKED for deletion
    std::array<bool, 8> shader_delete_marked{};
    bool lie_about_length = false; // reports the FULL length of the message even when it was cut
    std::string message;           // the driver's own text for a SHADER that fails
    std::string program_message;   // and for the PROGRAM link (a different log, on purpose)
    std::array<GLenum, 8> shader_type{};
    std::array<bool, 8> shader_alive{};
    std::array<const char *, 8> shader_source{};
    GLuint shaders_created = 0;
    bool program_alive = false;
    GLuint program_id = 0;
    int programs_created = 0;
    int attach_calls = 0;
};

fake_driver driver;
// The text of each shader at glShaderSource, copied: the caller's buffer may be gone by then.
std::array<std::string, 8> shader_text;
int buffers_deleted = 0;
bool block_present = true;

void reset_driver() { driver = fake_driver{}; }

int live_shaders() {
    int alive = 0;
    for (const bool flag : driver.shader_alive) {
        alive += flag ? 1 : 0;
    }
    return alive;
}

GLuint GLINTFX_GL_APIENTRY fake_create_shader(GLenum type) {
    if (driver.create_shader_fails) {
        return 0;
    }
    ++driver.shaders_created;
    const GLuint id = driver.shaders_created;
    driver.shader_type[id] = type;
    driver.shader_alive[id] = true;
    return id;
}
void GLINTFX_GL_APIENTRY fake_shader_source(GLuint shader, GLsizei, const GLchar *const *strings,
                                            const GLint *) {
    driver.shader_source[shader] = strings[0];
    shader_text[shader] = strings[0];
}

GLuint GLINTFX_GL_APIENTRY fake_get_uniform_block_index(GLuint, const GLchar *) {
    return block_present ? 3 : 0xFFFFFFFFU;
}
void GLINTFX_GL_APIENTRY fake_uniform_block_binding(GLuint, GLuint, GLuint) {}
void GLINTFX_GL_APIENTRY fake_gen_buffers(GLsizei, GLuint *buffers) { buffers[0] = 77; }
void GLINTFX_GL_APIENTRY fake_delete_buffers(GLsizei n, const GLuint *) { buffers_deleted += n; }
void GLINTFX_GL_APIENTRY fake_bind_buffer(GLenum, GLuint) {}
void GLINTFX_GL_APIENTRY fake_buffer_data(GLenum, GLsizeiptr, const void *, GLenum) {}
void GLINTFX_GL_APIENTRY fake_get_integerv(GLenum, GLint *params) { *params = 256; }
void GLINTFX_GL_APIENTRY fake_compile_shader(GLuint) {}
void GLINTFX_GL_APIENTRY fake_get_shaderiv(GLuint shader, GLenum pname, GLint *params) {
    if (pname == k_compile_status) {
        const bool fails =
            (driver.shader_type[shader] == k_vertex_shader && driver.fail_vertex) ||
            (driver.shader_type[shader] == k_fragment_shader && driver.fail_fragment);
        *params = fails ? 0 : 1;
    } else if (pname == k_info_log_length) {
        *params = static_cast<GLint>(driver.message.size() + 1);
    }
}
void copy_log(const std::string &message, GLsizei capacity, GLsizei *length, GLchar *buffer) {
    const auto room = static_cast<std::size_t>(capacity > 0 ? capacity - 1 : 0);
    const std::size_t count = message.size() < room ? message.size() : room;
    std::memcpy(buffer, message.data(), count);
    buffer[count] = '\0';
    *length = driver.lie_about_length ? static_cast<GLsizei>(message.size())
                                      : static_cast<GLsizei>(count);
}
void GLINTFX_GL_APIENTRY fake_get_shader_info_log(GLuint, GLsizei capacity, GLsizei *length,
                                                  GLchar *buffer) {
    copy_log(driver.message, capacity, length, buffer);
}
// Deleting a shader that is still ATTACHED only marks it (as GL does): it is freed when it is
// detached.
void GLINTFX_GL_APIENTRY fake_delete_shader(GLuint shader) {
    driver.shader_delete_marked[shader] = true;
    if (!driver.shader_attached[shader]) {
        driver.shader_alive[shader] = false;
    }
}
GLuint GLINTFX_GL_APIENTRY fake_create_program() {
    if (driver.create_program_fails) {
        return 0;
    }
    ++driver.programs_created;
    driver.program_id = 40;
    driver.program_alive = true;
    return driver.program_id;
}
void GLINTFX_GL_APIENTRY fake_attach_shader(GLuint program, GLuint shader) {
    ++driver.attach_calls;
    driver.calls_on_zero_program += program == 0 ? 1 : 0;
    driver.shader_attached[shader] = true;
}
void GLINTFX_GL_APIENTRY fake_detach_shader(GLuint, GLuint shader) {
    driver.shader_attached[shader] = false;
    if (driver.shader_delete_marked[shader]) {
        driver.shader_alive[shader] = false;
    }
}
void GLINTFX_GL_APIENTRY fake_link_program(GLuint program) {
    driver.calls_on_zero_program += program == 0 ? 1 : 0;
}
void GLINTFX_GL_APIENTRY fake_get_programiv(GLuint program, GLenum pname, GLint *params) {
    driver.calls_on_zero_program += program == 0 ? 1 : 0;
    if (pname == k_link_status) {
        *params = driver.fail_link ? 0 : 1;
    } else if (pname == k_info_log_length) {
        *params = static_cast<GLint>(driver.program_message.size() + 1);
    }
}
void GLINTFX_GL_APIENTRY fake_get_program_info_log(GLuint program, GLsizei capacity,
                                                   GLsizei *length, GLchar *buffer) {
    driver.calls_on_zero_program += program == 0 ? 1 : 0;
    copy_log(driver.program_message, capacity, length, buffer);
}
// Deleting a program detaches every shader still attached to it (as GL does).
void GLINTFX_GL_APIENTRY fake_delete_program(GLuint) {
    driver.program_alive = false;
    for (std::size_t i = 0; i < driver.shader_attached.size(); ++i) {
        if (driver.shader_attached[i]) {
            driver.shader_attached[i] = false;
            if (driver.shader_delete_marked[i]) {
                driver.shader_alive[i] = false;
            }
        }
    }
}
GLint GLINTFX_GL_APIENTRY fake_get_uniform_location(GLuint, const GLchar *name) {
    if (std::strcmp(name, "u_viewport_pixels") == 0) {
        return 7;
    }
    if (std::strcmp(name, "u_textured") == 0) {
        return 9; // T4b-B1
    }
    if (std::strcmp(name, "u_texture") == 0) {
        return 10; // T4b-B1
    }
    if (std::strcmp(name, "u_stencil_discard") == 0) {
        return 11; // R2D-SPRITE-SHADE H3a
    }
    return std::strcmp(name, "u_encode_srgb") == 0 ? 8 : -1;
}

gl_function_table fake_table() {
    gl_function_table table;
    table.glCreateShader = &fake_create_shader;
    table.glShaderSource = &fake_shader_source;
    table.glCompileShader = &fake_compile_shader;
    table.glGetShaderiv = &fake_get_shaderiv;
    table.glGetShaderInfoLog = &fake_get_shader_info_log;
    table.glDeleteShader = &fake_delete_shader;
    table.glCreateProgram = &fake_create_program;
    table.glAttachShader = &fake_attach_shader;
    table.glDetachShader = &fake_detach_shader;
    table.glLinkProgram = &fake_link_program;
    table.glGetProgramiv = &fake_get_programiv;
    table.glGetProgramInfoLog = &fake_get_program_info_log;
    table.glDeleteProgram = &fake_delete_program;
    table.glGetUniformLocation = &fake_get_uniform_location;
    table.glGetUniformBlockIndex = &fake_get_uniform_block_index;
    table.glUniformBlockBinding = &fake_uniform_block_binding;
    table.glGenBuffers = &fake_gen_buffers;
    table.glDeleteBuffers = &fake_delete_buffers;
    table.glBindBuffer = &fake_bind_buffer;
    table.glBufferData = &fake_buffer_data;
    table.glGetIntegerv = &fake_get_integerv;
    return table;
}

// The log sink of the test: the LAST event only, its text copied out (the event is valid only
// during the call).
struct captured_event {
    int count = 0;
    gltfx_log_severity severity = gltfx_log_severity::unknown;
    std::string category;
    std::string name;
    int field_count = 0;
    std::string first_field_name;
    std::string first_field_text;
    bool second_field_is_boolean = false;
    bool second_field_value = false;
    std::string second_field_name;
    std::string third_field_name;
    std::string third_field_text;
};
captured_event captured;

void capture_sink(void *, const gltfx_log_event &event) noexcept {
    try {
        ++captured.count;
        captured.severity = event.severity();
        captured.category = std::string(event.category());
        captured.name = std::string(event.name());
        captured.field_count = static_cast<int>(event.fields().size());
        if (!event.fields().empty()) {
            captured.first_field_name = std::string(event.fields()[0].name);
            captured.first_field_text = std::string(event.fields()[0].value.text());
        }
        if (event.fields().size() > 1) {
            captured.second_field_name = std::string(event.fields()[1].name);
            captured.second_field_is_boolean =
                event.fields()[1].value.kind == glintfx::gltfx_log_value_kind::boolean;
            captured.second_field_value = event.fields()[1].value.boolean();
        }
        if (event.fields().size() > 2) {
            captured.third_field_name = std::string(event.fields()[2].name);
            captured.third_field_text = std::string(event.fields()[2].value.text());
        }
    } catch (...) {
        // An allocation failed: an empty capture makes the assertions fail.
        captured = captured_event{};
    }
}

void arm() {
    reset_driver();
    captured = captured_event{};
    gltfx_log_set_sink(gltfx_log_sink{&capture_sink, nullptr, gltfx_log_severity::trace});
}
void disarm() { gltfx_log_set_sink(gltfx_log_sink{}); }

} // namespace

GLINTFX_TEST(embedded_program_success_links_and_leaves_only_the_program_alive) {
    arm();
    const gl_function_table table = fake_table();
    auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK_EQ(result.value().program, GLuint{40});
    GLINTFX_CHECK_EQ(result.value().viewport_location, 7);
    GLINTFX_CHECK_EQ(result.value().encode_srgb_location, 8);
    GLINTFX_CHECK_EQ(result.value().textured_location, 9); // T4b-B1: each uniform by its own name
    GLINTFX_CHECK_EQ(result.value().texture_location, 10);
    GLINTFX_CHECK_EQ(result.value().stencil_discard_location, 11); // H3a: by its own name too
    GLINTFX_CHECK_EQ(driver.shaders_created, GLuint{2});
    GLINTFX_CHECK_EQ(driver.shader_type[1], k_vertex_shader);
    GLINTFX_CHECK_EQ(driver.shader_type[2], k_fragment_shader);
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    GLINTFX_CHECK(driver.program_alive);
    GLINTFX_CHECK_EQ(driver.attach_calls, 2);
    GLINTFX_CHECK_EQ(captured.count, 0); // a success says nothing to the log
    // the text handed to the driver is exactly the embedded one
    GLINTFX_CHECK(driver.shader_source[1] ==
                  glintfx::draw2d::embedded_vertex_shader_source().data());
    GLINTFX_CHECK(driver.shader_source[2] ==
                  glintfx::draw2d::embedded_fragment_shader_source().data());
    embedded_program program = result.value();
    destroy_embedded_program(table, program);
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(program.program, GLuint{0});
    GLINTFX_CHECK_EQ(program.viewport_location, -1);
    GLINTFX_CHECK_EQ(program.encode_srgb_location, -1);
    GLINTFX_CHECK_EQ(program.textured_location, -1);
    GLINTFX_CHECK_EQ(program.texture_location, -1);
    GLINTFX_CHECK_EQ(program.stencil_discard_location, -1);
    disarm();
}

GLINTFX_TEST(embedded_program_vertex_failure_has_its_token_and_routes_the_message_to_the_log) {
    arm();
    driver.fail_vertex = true;
    driver.message = "0:3(1): error: syntax error";
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK(result.err().rejected_value() == "vertex_shader");
    // the driver's sentence is NOT in the error...
    GLINTFX_CHECK(result.err().rejected_value().find("syntax") == std::string_view::npos);
    // ...it is the field `driver_log` of the event `draw2d_program_rejected`
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK(captured.name == "draw2d_program_rejected");
    GLINTFX_CHECK(captured.category == "draw2d");
    GLINTFX_CHECK(captured.severity == gltfx_log_severity::err);
    GLINTFX_CHECK_EQ(captured.field_count, 3);
    GLINTFX_CHECK(captured.first_field_name == "driver_log");
    GLINTFX_CHECK(captured.first_field_text == "0:3(1): error: syntax error");
    GLINTFX_CHECK(captured.second_field_name == "driver_log_truncated");
    GLINTFX_CHECK(captured.second_field_is_boolean);
    GLINTFX_CHECK(!captured.second_field_value); // it fit: not truncated
    GLINTFX_CHECK(captured.third_field_name == "reason");
    GLINTFX_CHECK(captured.third_field_text == "shader_compile_failed");
    // nothing left alive, and the fragment shader was never even created
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(driver.shaders_created, GLuint{1});
    GLINTFX_CHECK_EQ(driver.programs_created, 0);
    disarm();
}

GLINTFX_TEST(embedded_program_fragment_failure_has_its_token_and_frees_the_vertex_shader) {
    arm();
    driver.fail_fragment = true;
    driver.message = "fragment says no";
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK(result.err().rejected_value() == "fragment_shader");
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK(captured.first_field_text == "fragment says no");
    GLINTFX_CHECK_EQ(driver.shaders_created, GLuint{2});
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    GLINTFX_CHECK(!driver.program_alive);
    disarm();
}

GLINTFX_TEST(embedded_program_link_failure_has_its_token_and_frees_everything) {
    arm();
    driver.fail_link = true;
    driver.program_message = "link: undefined varying";
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK(result.err().rejected_value() == "program_link");
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK(captured.name == "draw2d_program_rejected");
    GLINTFX_CHECK(captured.first_field_text == "link: undefined varying");
    GLINTFX_CHECK_EQ(driver.programs_created, 1);
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    disarm();
}

// The driver's message can be any length: it is cut to the stack buffer (1 KiB, one byte of it the
// terminator), never refused, never overrun.
GLINTFX_TEST(embedded_program_a_long_driver_message_is_truncated_not_refused) {
    arm();
    driver.fail_vertex = true;
    driver.message = std::string(5000, 'x');
    driver.message[0] = 'A';
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().rejected_value() == "vertex_shader");
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK_EQ(captured.first_field_text.size(), std::size_t{1023});
    GLINTFX_CHECK(captured.first_field_text[0] == 'A');
    GLINTFX_CHECK(captured.first_field_text.find_first_not_of('x', 1) == std::string::npos);
    GLINTFX_CHECK(captured.second_field_is_boolean);
    GLINTFX_CHECK(captured.second_field_value); // and the cut is SAID
    disarm();
}

// An empty driver message is still one event, with an empty field (the rejection is what matters).
GLINTFX_TEST(embedded_program_an_empty_driver_message_still_logs_the_rejection) {
    arm();
    driver.fail_link = true;
    driver.program_message = "";
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK_EQ(captured.field_count, 3);
    GLINTFX_CHECK(captured.first_field_text.empty());
    GLINTFX_CHECK(!captured.second_field_value);
    disarm();
}

GLINTFX_TEST(embedded_program_destroy_on_an_empty_program_is_harmless) {
    arm();
    const gl_function_table table = fake_table();
    embedded_program program;
    destroy_embedded_program(table, program);
    GLINTFX_CHECK_EQ(program.program, GLuint{0});
    disarm();
}

// A guard of TEXT only (D-W8-463): the two sources say GLSL 330 core and the agreed interface (the
// four attribute locations the constants name, the uniforms the program reads, the varying that
// carries (u q, v q, q)). It never proves that a value reaches the fragment stage: a sentence in a
// GLSL comment, or one undone on the next line, passes it. That q reaches the fragment and divides
// the coordinate is a property of the drawn pixels, for the textured parity cells of T4b-B2 on a
// real context (D-W8-463: the checkered trapezoid with q not 1, and the attribute location of
// a_texcoord_q read from the linked program).
GLINTFX_TEST(embedded_program_sources_hold_the_agreed_interface_text) {
    const std::string_view vertex = glintfx::draw2d::embedded_vertex_shader_source();
    const std::string_view fragment = glintfx::draw2d::embedded_fragment_shader_source();
    GLINTFX_CHECK(vertex.starts_with("#version 330 core"));
    GLINTFX_CHECK(fragment.starts_with("#version 330 core"));
    GLINTFX_CHECK(vertex.find("layout(location = 0) in vec2 a_position") != std::string_view::npos);
    GLINTFX_CHECK(vertex.find("layout(location = 1) in vec2 a_texcoord") != std::string_view::npos);
    GLINTFX_CHECK(vertex.find("layout(location = 2) in vec4 a_color") != std::string_view::npos);
    // T4a (D-W8-406): the homogeneous coordinate q, its own location, handed to the fragment
    // stage with the texture coordinate as one vec3 (u q, v q, q).
    GLINTFX_CHECK(vertex.find("layout(location = 3) in float a_texcoord_q") !=
                  std::string_view::npos);
    GLINTFX_CHECK(vertex.find("out vec3 v_texcoord") != std::string_view::npos);
    // ...and the text of the assignment (T4a-fix1, D-W8-445: with 1.0 written in place of
    // a_texcoord_q, every test stayed green, the N1 review's R6). Text, not behavior: see above.
    GLINTFX_CHECK(vertex.find("v_texcoord = vec3(a_texcoord, a_texcoord_q);") !=
                  std::string_view::npos);
    GLINTFX_CHECK(fragment.find("in vec3 v_texcoord") != std::string_view::npos);
    GLINTFX_CHECK(vertex.find("uniform vec2 u_viewport_pixels") != std::string_view::npos);
    GLINTFX_CHECK(fragment.find("out vec4 frag_color") != std::string_view::npos);
    GLINTFX_CHECK(fragment.find("uniform int u_encode_srgb") != std::string_view::npos);
    // T4b-B1 (D-W8-469, D-W8-473): a textured run multiplies the color by the texel of unit 0,
    // read PROJECTIVELY (textureProj divides (u q, v q) by q), and only when u_textured is not 0;
    // the multiplication comes BEFORE the sRGB encoding, which works on the textured color.
    GLINTFX_CHECK(fragment.find("uniform int u_textured") != std::string_view::npos);
    GLINTFX_CHECK(fragment.find("uniform sampler2D u_texture") != std::string_view::npos);
    const std::size_t textured = fragment.find("if (u_textured == 1) {");
    const std::size_t sampled = fragment.find("color *= textureProj(u_texture, v_texcoord);");
    const std::size_t encoded = fragment.find("if (u_encode_srgb != 0");
    GLINTFX_CHECK(textured != std::string_view::npos && sampled != std::string_view::npos &&
                  encoded != std::string_view::npos);
    GLINTFX_CHECK(textured < sampled && sampled < encoded);
    // the sources are NUL-terminated views (they are handed to glShaderSource as C strings)
    GLINTFX_CHECK(vertex.data()[vertex.size()] == '\0');
    GLINTFX_CHECK(fragment.data()[fragment.size()] == '\0');
    GLINTFX_CHECK_EQ(glintfx::draw2d::k_attribute_position, std::uint32_t{0});
    GLINTFX_CHECK_EQ(glintfx::draw2d::k_attribute_texcoord, std::uint32_t{1});
    GLINTFX_CHECK_EQ(glintfx::draw2d::k_attribute_color, std::uint32_t{2});
    GLINTFX_CHECK_EQ(glintfx::draw2d::k_attribute_texcoord_q, std::uint32_t{3});
    std::println("embedded_program_test: fontes conferidas ({} + {} bytes)", vertex.size(),
                 fragment.size());
}

// A driver that reports a length LONGER than what it wrote (or than the buffer) must not make the
// library read past its own buffer: the field is cut to the buffer, whatever the driver says.
GLINTFX_TEST(embedded_program_a_driver_that_overstates_the_length_cannot_overrun_the_buffer) {
    arm();
    driver.fail_vertex = true;
    driver.lie_about_length = true;
    driver.message = std::string(5000, 'y');
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK_EQ(captured.first_field_text.size(), std::size_t{1023});
    GLINTFX_CHECK(captured.second_field_value); // the driver's info-log length is the truth
    disarm();
}

// The boundary of the cut, both sides: 1023 characters plus the terminator FIT the 1024-byte buffer
// (not truncated); 1024 characters do not (truncated, and the text is still the first 1023).
GLINTFX_TEST(embedded_program_truncation_is_said_exactly_at_the_capacity_boundary) {
    for (const std::size_t size : {std::size_t{1023}, std::size_t{1024}}) {
        arm();
        driver.fail_fragment = true;
        driver.message = std::string(size, 'z');
        const gl_function_table table = fake_table();
        const auto result = create_embedded_program(table);
        GLINTFX_CHECK(result.has_error());
        GLINTFX_CHECK_EQ(captured.count, 1);
        GLINTFX_CHECK_EQ(captured.first_field_text.size(), std::size_t{1023});
        GLINTFX_CHECK(captured.second_field_is_boolean);
        GLINTFX_CHECK_EQ(captured.second_field_value, size == 1024);
        disarm();
    }
}

// The link path reports the truncation too (it reads the PROGRAM's log, not a shader's).
GLINTFX_TEST(embedded_program_a_long_link_message_says_it_was_truncated) {
    arm();
    driver.fail_link = true;
    driver.program_message = std::string(3000, 'k');
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().rejected_value() == "program_link");
    GLINTFX_CHECK(captured.second_field_value);
    disarm();
}

// glCreateProgram answering 0: nothing to attach to. The library must NOT call attach, link or
// getprogramiv on program 0 (each would leave GL_INVALID_VALUE in the consumer's error queue,
// R-B3), must free both shaders, and refuses as a link failure with the reason as a token.
GLINTFX_TEST(embedded_program_a_zero_program_is_refused_without_touching_program_zero) {
    arm();
    driver.create_program_fails = true;
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK(result.err().rejected_value() == "program_link");
    GLINTFX_CHECK_EQ(driver.calls_on_zero_program, 0);
    GLINTFX_CHECK_EQ(driver.attach_calls, 0);
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK(captured.name == "draw2d_program_rejected");
    GLINTFX_CHECK(captured.first_field_text.empty()); // no driver message: it was not the driver's
    GLINTFX_CHECK(captured.third_field_text == "create_program_returned_zero");
    disarm();
}

// glCreateShader answering 0: the reason is a TOKEN and driver_log stays empty (a sentence of ours
// has no place in the event, R7).
GLINTFX_TEST(embedded_program_a_zero_shader_says_why_by_token_with_an_empty_driver_log) {
    arm();
    driver.create_shader_fails = true;
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().rejected_value() == "vertex_shader");
    GLINTFX_CHECK_EQ(captured.count, 1);
    GLINTFX_CHECK(captured.first_field_text.empty());
    GLINTFX_CHECK(!captured.second_field_value);
    GLINTFX_CHECK(captured.third_field_name == "reason");
    GLINTFX_CHECK(captured.third_field_text == "create_shader_returned_zero");
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    disarm();
}

// The link path says why too.
GLINTFX_TEST(embedded_program_a_link_failure_says_program_link_failed) {
    arm();
    driver.fail_link = true;
    driver.program_message = "no";
    const gl_function_table table = fake_table();
    const auto result = create_embedded_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(captured.third_field_text == "program_link_failed");
    disarm();
}

// R2D-SPRITE-SHADE H3a: the fragment discards only in the two stencil passes of shadow_group.hpp,
// u_stencil_discard 1 (alpha below half an 8-bit level) and 2 (alpha below 1 minus half a level),
// each condition with its own discard, AFTER the texel and BEFORE the sRGB encoding; every other
// pass is 0 and discards nothing. The values are the literal ones, never the constants of the code.
// Text, not behavior (see the interface case above): that a real driver discards these fragments
// is for the pixel cells of H3b.
// R2D-SPRITE-SHADE H3b-3: a silhouette (u_textured 2) multiplies the color by the ALPHA of the
// texel alone, read projectively, before the discard of the stencil pass looks at the alpha and
// before the encoding.
GLINTFX_TEST(embedded_program_a_silhouette_reads_only_the_alpha_of_the_texel) {
    const std::string_view fragment = glintfx::draw2d::embedded_fragment_shader_source();
    const std::size_t asked = fragment.find("if (u_textured == 2) {");
    const std::size_t read = fragment.find("color *= textureProj(u_texture, v_texcoord).a;");
    const std::size_t discarded = fragment.find("if (u_stencil_discard == 1");
    const std::size_t encoded = fragment.find("if (u_encode_srgb != 0");
    GLINTFX_CHECK(asked != std::string_view::npos && read != std::string_view::npos);
    GLINTFX_CHECK(asked < read && read < discarded && discarded < encoded);
}

GLINTFX_TEST(embedded_program_source_declares_a_discard_only_in_the_two_stencil_passes) {
    using glintfx::draw2d::stencil_discard_of;
    using glintfx::draw2d::stencil_pass;
    GLINTFX_CHECK_EQ(stencil_discard_of(stencil_pass::plain), 0);
    GLINTFX_CHECK_EQ(stencil_discard_of(stencil_pass::mark_shadow), 1);
    GLINTFX_CHECK_EQ(stencil_discard_of(stencil_pass::release_marks), 2);
    const std::string_view fragment = glintfx::draw2d::embedded_fragment_shader_source();
    constexpr std::string_view k_transparent =
        "    if (u_stencil_discard == 1 && color.a < 0.5 / 255.0) {\n        discard;\n    }\n";
    constexpr std::string_view k_not_opaque = "    if (u_stencil_discard == 2 && color.a < 1.0 - "
                                              "0.5 / 255.0) {\n        discard;\n    }\n";
    GLINTFX_CHECK(fragment.find("uniform int u_stencil_discard;") != std::string_view::npos);
    const std::size_t sampled = fragment.find("color *= textureProj(u_texture, v_texcoord);");
    const std::size_t transparent = fragment.find(k_transparent);
    const std::size_t not_opaque = fragment.find(k_not_opaque);
    const std::size_t encoded = fragment.find("if (u_encode_srgb != 0");
    GLINTFX_CHECK(sampled != std::string_view::npos && transparent != std::string_view::npos &&
                  not_opaque != std::string_view::npos && encoded != std::string_view::npos);
    GLINTFX_CHECK(sampled < transparent && transparent < not_opaque && not_opaque < encoded);
    // The statement, indented, so the uniform's own name ("u_stencil_discard;") is not counted.
    std::size_t discards = 0;
    for (std::size_t at = fragment.find("    discard;"); at != std::string_view::npos;
         at = fragment.find("    discard;", at + 1)) {
        ++discards;
    }
    GLINTFX_CHECK_EQ(discards, std::size_t{2});
}

using glintfx::draw2d::create_frame_program;
using glintfx::draw2d::embedded_fragment_shader_source;
using glintfx::draw2d::embedded_vertex_shader_source;
using glintfx::draw2d::frame_fragment_shader_source;
using glintfx::draw2d::frame_vertex_shader_source;

// ---- N5a: the frame program (the variant) and the common sources kept as main has them
// -----------

// A6 (N5a): the common program's two sources are, byte for byte, the ones of main (99ae3fa9). They
// are copied here from `git show 99ae3fa9:src/draw2d/embedded_program.cpp`: a copy taken from this
// file would agree with a changed file, so the reference is the main branch and not the file under
// test. A space changed in either source is a red.
constexpr char k_main_vertex_source_99ae3fa9[] =
    "#version 330 core\n"
    "layout(location = 0) in vec2 a_position;\n"
    "layout(location = 1) in vec2 a_texcoord;\n"
    "layout(location = 2) in vec4 a_color;\n"
    "layout(location = 3) in float a_texcoord_q;\n"
    "uniform vec2 u_viewport_pixels;\n"
    "out vec3 v_texcoord;\n"
    "out vec4 v_color;\n"
    "void main() {\n"
    "    vec2 clip = vec2(a_position.x / u_viewport_pixels.x * 2.0 - 1.0,\n"
    "                     1.0 - a_position.y / u_viewport_pixels.y * 2.0);\n"
    "    gl_Position = vec4(clip, 0.0, 1.0);\n"
    "    v_texcoord = vec3(a_texcoord, a_texcoord_q);\n"
    "    v_color = a_color;\n"
    "}\n";

constexpr char k_main_fragment_source_99ae3fa9[] =
    "#version 330 core\n"
    "in vec3 v_texcoord;\n"
    "in vec4 v_color;\n"
    "uniform int u_encode_srgb;\n"
    "uniform int u_textured;\n"
    "uniform sampler2D u_texture;\n"
    "uniform int u_stencil_discard;\n"
    "out vec4 frag_color;\n"
    // pixel_art_texel: the technique (a seam band one screen pixel wide, measured with fwidth on
    // the texel coordinate) was learned by reading prior art, SDL3's pixel-art scale mode (zlib
    // licence, read on the web, nothing copied; GODS_LAWS.md GL-29). The formula and each of its
    // limits are derived in docs/auditoria-api-texture-pixel-art.md, section 2.
    "vec4 pixel_art_texel(vec3 tc) {\n"
    "    vec2 uv = tc.xy / tc.z;\n"
    "    vec2 size = vec2(textureSize(u_texture, 0));\n"
    "    vec2 t = uv * size;\n"
    "    vec2 base = floor(t) + 0.5;\n"
    "    vec2 d = t - base;\n"
    "    vec2 f = fwidth(t);\n"
    "    vec2 w = clamp(f - 0.125 * f * (1.0 - f), vec2(1.0 / 65536.0), vec2(1.0));\n"
    "    vec2 r = clamp((d - 0.5) / w + 0.5, 0.0, 1.0);\n"
    "    vec2 l = clamp((-d - 0.5) / w + 0.5, 0.0, 1.0);\n"
    "    return textureGrad(u_texture, (base + r - l) / size, dFdx(uv), dFdy(uv));\n"
    "}\n"
    "void main() {\n"
    "    vec4 color = v_color;\n"
    "    if (u_textured == 1) {\n"
    "        color *= textureProj(u_texture, v_texcoord);\n"
    "    }\n"
    "    if (u_textured == 2) {\n"
    "        color *= textureProj(u_texture, v_texcoord).a;\n"
    "    }\n"
    "    if (u_textured == 3) {\n"
    "        color *= pixel_art_texel(v_texcoord);\n"
    "    }\n"
    "    if (u_textured == 4) {\n"
    "        color *= pixel_art_texel(v_texcoord).a;\n"
    "    }\n"
    "    if (u_stencil_discard == 1 && color.a < 0.5 / 255.0) {\n"
    "        discard;\n"
    "    }\n"
    "    if (u_stencil_discard == 2 && color.a < 1.0 - 0.5 / 255.0) {\n"
    "        discard;\n"
    "    }\n"
    "    if (u_encode_srgb != 0 && color.a > 0.0) {\n"
    "        vec3 straight = color.rgb / color.a;\n"
    "        vec3 low = straight * 12.92;\n"
    "        vec3 high = 1.055 * pow(straight, vec3(1.0 / 2.4)) - 0.055;\n"
    "        color.rgb = mix(low, high, step(vec3(0.0031308), straight)) * color.a;\n"
    "    }\n"
    "    frag_color = color;\n"
    "}\n";

// The default program is the main program, byte for byte, once the CLIP_SHAPE hooks are taken out.
// Those hooks sit inside #ifdef CLIP_SHAPE, which the default program never defines, so they are
// inert there: the compiled text is the main text. The stripped copy is compared, not the snapshot
// edited to pass.
namespace {
std::string without_clip_hooks(std::string_view text) {
    std::string out;
    bool inside = false;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        end = end == std::string_view::npos ? text.size() : end + 1;
        const std::string_view line = text.substr(start, end - start);
        if (line == "#ifdef CLIP_SHAPE\n") {
            inside = true;
        } else if (inside && line == "#endif\n") {
            inside = false;
        } else if (!inside) {
            out.append(line);
        }
        start = end;
    }
    return out;
}
} // namespace

GLINTFX_TEST(embedded_program_common_sources_are_byte_for_byte_those_of_main) {
    GLINTFX_CHECK(
        embedded_vertex_shader_source() ==
        std::string_view(k_main_vertex_source_99ae3fa9, sizeof(k_main_vertex_source_99ae3fa9) - 1));
    const std::string fragment = without_clip_hooks(embedded_fragment_shader_source());
    GLINTFX_CHECK(fragment == std::string_view(k_main_fragment_source_99ae3fa9,
                                               sizeof(k_main_fragment_source_99ae3fa9) - 1));
}

// The frame sources declare the fifth attribute, pass the limits flat, take the derivatives before
// the clamp, and clamp the coordinate between the limits (N5a, the SAMPLING AT THE CUTS rule).
GLINTFX_TEST(embedded_frame_sources_declare_the_limits_and_clamp_after_the_derivatives) {
    const std::string_view vertex = frame_vertex_shader_source();
    const std::string_view fragment = frame_fragment_shader_source();
    GLINTFX_CHECK(vertex.find("layout(location = 4) in vec4 a_limits;") != std::string_view::npos);
    GLINTFX_CHECK(vertex.find("flat out vec4 v_limits;") != std::string_view::npos);
    GLINTFX_CHECK(fragment.find("flat in vec4 v_limits;") != std::string_view::npos);
    const std::size_t derivative = fragment.find("dFdx(uv)");
    const std::size_t clamp = fragment.find("clamp(before_clamp, v_limits.xy, v_limits.zw)");
    GLINTFX_CHECK(derivative != std::string_view::npos);
    GLINTFX_CHECK(clamp != std::string_view::npos);
    GLINTFX_CHECK(derivative < clamp);
    GLINTFX_CHECK(fragment.find("textureGrad(") != std::string_view::npos);
    // The common texts are not the frame ones (the variant is a second program, not a rewrite).
    GLINTFX_CHECK(vertex != embedded_vertex_shader_source());
    GLINTFX_CHECK(fragment != embedded_fragment_shader_source());
}

// A13 (program part): a frame program refused at its vertex shader leaves no object alive.
GLINTFX_TEST(embedded_frame_program_refusal_leaves_no_object_alive) {
    arm();
    driver.fail_vertex = true;
    const gl_function_table table = fake_table();
    const auto result = create_frame_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().rejected_value() == "vertex_shader");
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(driver.programs_created, 0);
    disarm();
}

// A13 (program part): a good build and a release leave nothing alive, and the release deletes the
// frame program.
GLINTFX_TEST(embedded_frame_program_builds_and_release_deletes_it) {
    arm();
    const gl_function_table table = fake_table();
    auto result = create_frame_program(table);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(driver.program_alive);
    embedded_program program = result.value();
    GLINTFX_CHECK(program.program != 0);
    destroy_embedded_program(table, program);
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    disarm();
}

// --- R2D-CLIP-SHAPE F3b3: the clip variant. Every literal is written from the plan (§4) before the
// code. ---

namespace {

// The clip variant is the common fragment with a define after the version line, then the clip
// snippet.
void clip_variant_has_the_define_and_the_snippet() {
    reset_driver();
    shader_text[2].clear();
    block_present = true;
    gl_function_table table = fake_table();
    auto result = glintfx::draw2d::create_clip_program(table);
    GLINTFX_CHECK(!result.has_error());
    const std::string &text = shader_text[2];
    GLINTFX_CHECK(text.starts_with("#version 330 core\n#define CLIP_SHAPE 1\n"));
    GLINTFX_CHECK(text.find("layout(std140) uniform clip_block") != std::string::npos);
    GLINTFX_CHECK(text.find("float clip_coverage(vec2 pixel)") != std::string::npos);
    destroy_embedded_program(table, result.value());
}

// The coverage is multiplied in BEFORE the stencil discard (plan §2 item 9 and §4): colour, texel,
// coverage, discard, sRGB.
void clip_coverage_comes_before_the_stencil_discard() {
    reset_driver();
    shader_text[2].clear();
    block_present = true;
    gl_function_table table = fake_table();
    auto result = glintfx::draw2d::create_clip_program(table);
    GLINTFX_CHECK(!result.has_error());
    const std::string &text = shader_text[2];
    const std::size_t coverage = text.find("color *= clip_coverage(");
    const std::size_t discard = text.find("u_stencil_discard == 1 && color.a");
    GLINTFX_CHECK(coverage != std::string::npos);
    GLINTFX_CHECK(discard != std::string::npos);
    GLINTFX_CHECK(coverage < discard);
    destroy_embedded_program(table, result.value());
}

// The clip block is bound and its buffer belongs to the program: destroy deletes the buffer.
void clip_program_owns_its_block_buffer() {
    reset_driver();
    buffers_deleted = 0;
    block_present = true;
    gl_function_table table = fake_table();
    auto result = glintfx::draw2d::create_clip_program(table);
    GLINTFX_CHECK(!result.has_error());
    GLINTFX_CHECK(result.value().clip_block.buffer == 77);
    GLINTFX_CHECK(buffers_deleted == 0);
    destroy_embedded_program(table, result.value());
    GLINTFX_CHECK(buffers_deleted == 1);
    GLINTFX_CHECK(!driver.program_alive);
}

// A program without the clip block is refused, and nothing is left alive.
void clip_program_refuses_a_program_without_the_block() {
    reset_driver();
    buffers_deleted = 0;
    block_present = false;
    gl_function_table table = fake_table();
    const auto result = glintfx::draw2d::create_clip_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    block_present = true;
}

// The default program keeps its source: the clip hooks sit behind #ifdef CLIP_SHAPE, which the
// default program never defines, so it has no define and no clip block of its own.
void default_program_source_has_no_clip_define() {
    const std::string_view common = glintfx::draw2d::embedded_fragment_shader_source();
    GLINTFX_CHECK(common.find("#define CLIP_SHAPE") == std::string_view::npos);
    GLINTFX_CHECK(common.find("clip_block") == std::string_view::npos);
    GLINTFX_CHECK(common.find("#ifdef CLIP_SHAPE") != std::string_view::npos);
}

} // namespace

GLINTFX_TEST(embedded_clip_variant_define_and_snippet) {
    clip_variant_has_the_define_and_the_snippet();
}
GLINTFX_TEST(embedded_clip_coverage_before_discard) {
    clip_coverage_comes_before_the_stencil_discard();
}
GLINTFX_TEST(embedded_clip_program_owns_block_buffer) { clip_program_owns_its_block_buffer(); }
GLINTFX_TEST(embedded_clip_program_refuses_without_block) {
    clip_program_refuses_a_program_without_the_block();
}
GLINTFX_TEST(embedded_default_source_has_no_clip) { default_program_source_has_no_clip_define(); }

// --- R2D-CLIP-SHAPE F3: the clip variant of the FRAME program. The same define and snippet as the
// common variant; the coverage goes after the derivatives, the texture read and the pixel-art
// snap, and before the stencil discard; the block is bound and owned by the program. ---

namespace {

void clip_frame_variant_has_the_define_and_the_snippet() {
    reset_driver();
    shader_text[2].clear();
    block_present = true;
    gl_function_table table = fake_table();
    auto result = glintfx::draw2d::create_clip_frame_program(table);
    GLINTFX_CHECK(!result.has_error());
    const std::string &text = shader_text[2];
    GLINTFX_CHECK(text.starts_with("#version 330 core\n#define CLIP_SHAPE 1\n"));
    GLINTFX_CHECK(text.find("layout(std140) uniform clip_block") != std::string::npos);
    GLINTFX_CHECK(text.find("float clip_coverage(vec2 pixel)") != std::string::npos);
    GLINTFX_CHECK(text.find("flat in vec4 v_limits;") != std::string::npos);
    destroy_embedded_program(table, result.value());
}

// The coverage is multiplied in after dFdx, fwidth and the last textureGrad, and before the
// discard.
void clip_frame_coverage_comes_after_the_read_and_before_the_discard() {
    reset_driver();
    shader_text[2].clear();
    block_present = true;
    gl_function_table table = fake_table();
    auto result = glintfx::draw2d::create_clip_frame_program(table);
    GLINTFX_CHECK(!result.has_error());
    const std::string &text = shader_text[2];
    const std::size_t derivative = text.find("dFdx(uv)");
    const std::size_t width = text.find("fwidth(t)");
    const std::size_t last_read = text.rfind("textureGrad(");
    const std::size_t coverage = text.find("color *= clip_coverage(");
    const std::size_t discard = text.find("u_stencil_discard == 1 && color.a");
    GLINTFX_CHECK(derivative != std::string::npos);
    GLINTFX_CHECK(width != std::string::npos);
    GLINTFX_CHECK(last_read != std::string::npos);
    GLINTFX_CHECK(coverage != std::string::npos);
    GLINTFX_CHECK(discard != std::string::npos);
    GLINTFX_CHECK(derivative < coverage);
    GLINTFX_CHECK(width < coverage);
    GLINTFX_CHECK(last_read < coverage);
    GLINTFX_CHECK(coverage < discard);
    destroy_embedded_program(table, result.value());
}

// The clip block is bound and its buffer belongs to the frame program: destroy deletes the buffer.
void clip_frame_program_owns_its_block_buffer() {
    reset_driver();
    buffers_deleted = 0;
    block_present = true;
    gl_function_table table = fake_table();
    auto result = glintfx::draw2d::create_clip_frame_program(table);
    GLINTFX_CHECK(!result.has_error());
    GLINTFX_CHECK(result.value().clip_block.buffer == 77);
    GLINTFX_CHECK(buffers_deleted == 0);
    destroy_embedded_program(table, result.value());
    GLINTFX_CHECK(buffers_deleted == 1);
    GLINTFX_CHECK(!driver.program_alive);
}

// A frame program without the clip block is refused, and nothing is left alive.
void clip_frame_program_refuses_a_program_without_the_block() {
    reset_driver();
    buffers_deleted = 0;
    block_present = false;
    gl_function_table table = fake_table();
    const auto result = glintfx::draw2d::create_clip_frame_program(table);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(!driver.program_alive);
    GLINTFX_CHECK_EQ(live_shaders(), 0);
    block_present = true;
}

// The plain frame source keeps no clip define: the hook sits behind #ifdef CLIP_SHAPE, as in the
// common source.
void plain_frame_source_has_no_clip_define() {
    const std::string_view frame = glintfx::draw2d::frame_fragment_shader_source();
    GLINTFX_CHECK(frame.find("#define CLIP_SHAPE") == std::string_view::npos);
    GLINTFX_CHECK(frame.find("clip_block") == std::string_view::npos);
    GLINTFX_CHECK(frame.find("#ifdef CLIP_SHAPE") != std::string_view::npos);
}

} // namespace

GLINTFX_TEST(embedded_clip_frame_variant_define_and_snippet) {
    clip_frame_variant_has_the_define_and_the_snippet();
}
GLINTFX_TEST(embedded_clip_frame_coverage_after_read_before_discard) {
    clip_frame_coverage_comes_after_the_read_and_before_the_discard();
}
GLINTFX_TEST(embedded_clip_frame_program_owns_block_buffer) {
    clip_frame_program_owns_its_block_buffer();
}
GLINTFX_TEST(embedded_clip_frame_program_refuses_without_block) {
    clip_frame_program_refuses_a_program_without_the_block();
}
GLINTFX_TEST(embedded_frame_source_has_no_clip) { plain_frame_source_has_no_clip_define(); }
