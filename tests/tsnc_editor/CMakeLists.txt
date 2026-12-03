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

set(TARGET tsnc_editor_test)

add_executable(
    ${TARGET}
    ${CMAKE_SOURCE_DIR}/tools/tsnc_editor/tsnc_editor_document.cpp
    ${CMAKE_SOURCE_DIR}/tools/tsnc_editor/tsnc_editor_document.h tsnc_test_editor.cpp
)

target_include_directories(
    ${TARGET}
    PRIVATE ${CMAKE_SOURCE_DIR}/external ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/tools/tsnc_editor
)

target_compile_definitions(${TARGET} PRIVATE TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/data/")

if(MSVC)
    target_compile_definitions(${TARGET} PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

target_link_libraries(
    ${TARGET}
    PRIVATE gtest_main
            tsnc_shared
            tsnc_compress
            tsnc_decompress
            d3d12.lib
)

tsnc_add_unit_test(${TARGET})
