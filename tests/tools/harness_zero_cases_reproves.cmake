# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
# harness_zero_cases_reproves.cmake - proves that a test executable with ZERO registered cases refuses to pass
# FOR THE RIGHT REASON (HARNESS-ZERO-CASOS, GL-40).
#
# Usage: cmake -DEXE=<absolute path of harness_zero_cases_fixture> -P harness_zero_cases_reproves.cmake
#
# Why not WILL_FAIL: CTest only inverts the verdict, so ANY non-zero exit passes (a crash, an exit(2), a
# reworded refusal). This script requires both: the exit code is EXACTLY 1, and the output holds the
# refusal line, starting with the literal below, exactly once. Literal matching only (string(FIND), no
# regex, no list). CR is removed first so Windows output compares equal. A failure prints the whole output.
#
# Run through ctest, so it is cross-platform: the executable comes as $<TARGET_FILE:...>, which carries
# the ".exe" suffix on Windows.

if(NOT DEFINED EXE OR "${EXE}" STREQUAL "")
  message(FATAL_ERROR "harness_zero_cases_reproves: FALHOU - -DEXE vazio ou ausente")
endif()

set(expected_rc 1)
set(expected_prefix "harness: 0 cases registered")

# stdout and stderr land in the same variable, as in expect_exit_and_line.cmake, so the refusal line is seen.
execute_process(
  COMMAND "${EXE}"
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output
  TIMEOUT 120)

if(NOT "${rc}" MATCHES "^[0-9]+$")
  message(FATAL_ERROR "harness_zero_cases_reproves: FALHOU - processo nao terminou normalmente (sinal, timeout): ${rc}\n${output}")
endif()
if(NOT "${rc}" EQUAL "${expected_rc}")
  message(FATAL_ERROR "harness_zero_cases_reproves: FALHOU - rc=${rc}, esperado=${expected_rc}\n${output}")
endif()

string(REPLACE "\r" "" output "${output}")
set(rest "\n${output}")
set(needle "\n${expected_prefix}")
set(count 0)
while(TRUE)
  string(FIND "${rest}" "${needle}" found)
  if(found EQUAL -1)
    break()
  endif()
  math(EXPR count "${count} + 1")
  math(EXPR cut "${found} + 1")
  string(SUBSTRING "${rest}" ${cut} -1 rest)
endwhile()

if(NOT "${count}" EQUAL 1)
  message(FATAL_ERROR "harness_zero_cases_reproves: FALHOU - a linha de recusa aparece ${count} vez(es), esperado 1\n${output}")
endif()

message("harness_zero_cases_reproves: rc=${rc} esperado=${expected_rc} linha de recusa=${count} esperado=1")
