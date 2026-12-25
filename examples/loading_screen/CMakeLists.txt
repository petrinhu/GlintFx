# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# examples/loading_screen/CMakeLists.txt
#
# Single subject: the loading screen example, a plain consumer program. It links glintfx::glintfx and
# nothing else (the same shape as examples/walk/CMakeLists.txt).
add_executable(loading_screen loading_screen.cpp)
target_link_libraries(loading_screen PRIVATE glintfx::glintfx)
set_target_properties(loading_screen PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(WIN32)
    add_custom_command(TARGET loading_screen POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E
            "$<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:loading_screen>>,copy_if_different,true>"
            "$<TARGET_RUNTIME_DLLS:loading_screen>" "$<TARGET_FILE_DIR:loading_screen>"
        COMMAND_EXPAND_LISTS
    )
endif()
