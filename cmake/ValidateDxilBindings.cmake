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

foreach(requiredVariable DXC_EXECUTABLE DXIL_FILE EXPECTED_BINDINGS EXPECTED_CBUFFER_SIZE)
    if(NOT DEFINED ${requiredVariable})
        message(FATAL_ERROR "${requiredVariable} is required")
    endif()
endforeach()

execute_process(
    COMMAND "${DXC_EXECUTABLE}" -dumpbin "${DXIL_FILE}" RESULT_VARIABLE dumpResult
    OUTPUT_VARIABLE dumpOutput ERROR_VARIABLE dumpError
)
if(NOT dumpResult EQUAL 0)
    message(FATAL_ERROR "Failed to reflect ${DXIL_FILE}: ${dumpError}")
endif()

string(REGEX MATCHALL "[ \t](cb|s|t|u)[0-9]+[ \t]+[0-9]+\r?\n" bindingMatches "${dumpOutput}")
set(actualBindings)
foreach(bindingMatch IN LISTS bindingMatches)
    string(REGEX REPLACE "^[ \t]*((cb|s|t|u)[0-9]+)[ \t]+[0-9]+\r?\n$" "\\1" binding
                         "${bindingMatch}"
    )
    list(APPEND actualBindings "${binding}")
endforeach()
list(REMOVE_DUPLICATES actualBindings)
list(SORT actualBindings)

string(REPLACE "," ";" expectedBindings "${EXPECTED_BINDINGS}")
list(REMOVE_DUPLICATES expectedBindings)
list(SORT expectedBindings)

if(NOT actualBindings STREQUAL expectedBindings)
    message(
        FATAL_ERROR
            "DXIL binding mismatch for ${DXIL_FILE}. Expected [${expectedBindings}], found [${actualBindings}]"
    )
endif()

string(REGEX MATCH "\} [^;\r\n]+;[ \t]+; Offset:[ \t]+0 Size:[ \t]+([0-9]+)" cbufferMatch
             "${dumpOutput}"
)
if(NOT cbufferMatch)
    message(FATAL_ERROR "No constant-buffer size found in ${DXIL_FILE}")
endif()
if(NOT CMAKE_MATCH_1 STREQUAL EXPECTED_CBUFFER_SIZE)
    message(
        FATAL_ERROR
            "DXIL constant-buffer size mismatch for ${DXIL_FILE}. Expected ${EXPECTED_CBUFFER_SIZE}, found ${CMAKE_MATCH_1}"
    )
endif()
