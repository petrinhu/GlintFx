# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# examples/manual_loop/CMakeLists.txt
#
# Single subject: the loading screen example, a plain consumer program. It links glintfx::glintfx and
# nothing else (the same shape as examples/walk/CMakeLists.txt).
add_executable(manual_loop manual_loop.cpp)
target_link_libraries(manual_loop PRIVATE glintfx::glintfx)
set_target_properties(manual_loop PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(WIN32)
    add_custom_command(TARGET manual_loop POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E
            "$<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:manual_loop>>,copy_if_different,true>"
            "$<TARGET_RUNTIME_DLLS:manual_loop>" "$<TARGET_FILE_DIR:manual_loop>"
        COMMAND_EXPAND_LISTS
    )
endif()
