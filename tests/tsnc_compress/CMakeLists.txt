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

set(TARGET tsnc_compress_test)

add_executable(
    ${TARGET}
    tsnc_test_compress.cpp tsnc_test_compress.h tsnc_test_compress_session_header.c
)

target_link_libraries(
    ${TARGET}
    PRIVATE gtest_main
            gmock
            tsnc_shared
            tsnc_compress
            tsnc_decompress
)

set(TEST_DATA_DIR ${CMAKE_SOURCE_DIR}/tests/data/)

target_compile_definitions(tsnc_compress_test PRIVATE TEST_DATA_DIR="${TEST_DATA_DIR}")

tsnc_add_unit_test(${TARGET})
