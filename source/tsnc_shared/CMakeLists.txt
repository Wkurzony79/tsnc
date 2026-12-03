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

set(TARGET tsnc_shared)

add_library(
    ${TARGET} STATIC
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_assert.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_bc1.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_debug.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_error.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_file_format.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_format.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_half.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_prefilter.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_serializer.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_texture.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_texture_bundle.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_types.h
    ${CMAKE_SOURCE_DIR}/include/host/tsnc_shared/tsnc_util.h
    tsnc_assert.cpp
    tsnc_bc1.cpp
    tsnc_block.ispc
    tsnc_debug.cpp
    tsnc_filters.ispc
    tsnc_half.cpp
    tsnc_prefilter.cpp
    tsnc_serializer.cpp
    tsnc_texture_bundle.cpp
    tsnc_texture_bundle_private.h
)

target_include_directories(
    ${TARGET}
    PUBLIC ${CMAKE_SOURCE_DIR}/external/
    PUBLIC ${CMAKE_SOURCE_DIR}/include/
)

target_link_libraries(
    ${TARGET}
)

target_enable_ispc(tsnc_shared)
