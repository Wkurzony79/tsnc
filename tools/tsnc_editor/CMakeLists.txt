# Copyright (C) 2026 Intel Corporation

# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"),
# to deal in the Software without restriction, including without limitation
# the rights to use, copy, modify, merge, publish, distribute, sublicense,
# and/or sell copies of the Software, and to permit persons to whom
# the Software is furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included
# in all copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
# OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
# THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES
# OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
# ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE
# OR OTHER DEALINGS IN THE SOFTWARE.

set(TARGET tsnc_editor)

set(AGILITY_SDK_DIR ${CMAKE_SOURCE_DIR}/external/agility)

add_executable(
    ${TARGET} WIN32
    tsnc_editor.cpp
    tsnc_editor_document.cpp
    tsnc_editor_document.h
    tsnc_editor_renderer.cpp
    tsnc_editor_renderer.h
    tsnc_editor_ui.cpp
    tsnc_editor_ui.h
)

target_include_directories(
    ${TARGET}
    PRIVATE ${CMAKE_SOURCE_DIR}/external ${CMAKE_SOURCE_DIR}/include ${AGILITY_SDK_DIR}/include
)

target_link_libraries(
    ${TARGET}
    PRIVATE imgui
            tsnc_shared
            tsnc_compress
            tsnc_decompress
            d3d12.lib
            dxgi.lib
            dxguid.lib
            shell32.lib
)

if(MSVC)
    target_compile_options(${TARGET} PRIVATE /std:c++17 /W3)
    target_compile_definitions(${TARGET} PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

add_custom_command(
    TARGET ${TARGET}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${TARGET}>/D3D12
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${AGILITY_SDK_DIR}/bin/D3D12Core.dll
            $<TARGET_FILE_DIR:${TARGET}>/D3D12/D3D12Core.dll
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${AGILITY_SDK_DIR}/bin/d3d12SDKLayers.dll
            $<TARGET_FILE_DIR:${TARGET}>/D3D12/d3d12SDKLayers.dll
)
