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

set(TARGET hello_tsnc)

set(DXC_SDK_DIR ${CMAKE_SOURCE_DIR}/external/dxc)
set(AGILITY_SDK_DIR ${CMAKE_SOURCE_DIR}/external/agility)
set(HLSL_FILES quadVS.hlsl quadPS.hlsl)

set_source_files_properties(${HLSL_FILES} PROPERTIES VS_TOOL_OVERRIDE "None")

set(HLSL_INCLUDE_FILES ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_shared/tsnc_core.hlsl
                       ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_decompress/tsnc_inference.hlsl
)

set_source_files_properties(
    ${HLSL_INCLUDE_FILES}
    PROPERTIES
        VS_TOOL_OVERRIDE "None"
        VS_SHADER_INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/include/gpu/tsnc_shared;${CMAKE_SOURCE_DIR}/include/gpu/tsnc_decompress"
)

source_group("Shader Files" FILES ${HLSL_FILES} ${HLSL_INCLUDE_FILES})

add_executable(
    ${TARGET}
    ${HLSL_FILES} ${HLSL_INCLUDE_FILES} hello_tsnc.cpp
)

target_include_directories(
    ${TARGET}
    PUBLIC ${CMAKE_SOURCE_DIR}/external/
    PUBLIC ${CMAKE_SOURCE_DIR}/include/
    PUBLIC ${AGILITY_SDK_DIR}/include
)

target_link_libraries(
    ${TARGET}
    PRIVATE tsnc_shared
            tsnc_decompress
            d3d12.lib
            dxgi.lib
            dxguid.lib
            ${DXC_SDK_DIR}/lib/dxcompiler.lib
)

add_custom_command(
    TARGET ${TARGET}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/quadVS.hlsl
            $<TARGET_FILE_DIR:${TARGET}>/quadVS.hlsl
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/quadPS.hlsl
            $<TARGET_FILE_DIR:${TARGET}>/quadPS.hlsl
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/tests/data/test2.tsnc
            $<TARGET_FILE_DIR:${TARGET}>/test2.tsnc
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${TARGET}>/tsnc_hlsl
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${HLSL_INCLUDE_FILES}
            $<TARGET_FILE_DIR:${TARGET}>/tsnc_hlsl
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${TARGET}>/dxc_hlsl
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${DXC_SDK_DIR}/include/hlsl/dx/linalg.h
            $<TARGET_FILE_DIR:${TARGET}>/dxc_hlsl/linalg.h
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${DXC_SDK_DIR}/bin/dxcompiler.dll
            $<TARGET_FILE_DIR:${TARGET}>/dxcompiler.dll
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${DXC_SDK_DIR}/bin/dxil.dll
            $<TARGET_FILE_DIR:${TARGET}>/dxil.dll
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${TARGET}>/D3D12
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${AGILITY_SDK_DIR}/bin/D3D12Core.dll
            $<TARGET_FILE_DIR:${TARGET}>/D3D12/D3D12Core.dll
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${AGILITY_SDK_DIR}/bin/d3d12SDKLayers.dll
            $<TARGET_FILE_DIR:${TARGET}>/D3D12/d3d12SDKLayers.dll
)
