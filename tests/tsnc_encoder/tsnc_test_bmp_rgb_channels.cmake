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

file(REMOVE "${OUTPUT}")

execute_process(
    COMMAND "${TSNC_ENCODER}" --input "${INPUT_A}" --input "${INPUT_B}" --output "${OUTPUT}" --force
            --gpu gpu-999
    RESULT_VARIABLE encoder_result
    OUTPUT_VARIABLE encoder_output
    ERROR_VARIABLE encoder_error
    TIMEOUT 30
)

set(encoder_log "${encoder_output}${encoder_error}")

if(encoder_result EQUAL 0)
    message(FATAL_ERROR "Encoder unexpectedly found gpu-999.\n${encoder_log}")
endif()

if(NOT encoder_log MATCHES "GPU 'gpu-999' is not available")
    message(FATAL_ERROR "Encoder failed before GPU selection.\n${encoder_log}")
endif()

if(EXISTS "${OUTPUT}")
    message(
        FATAL_ERROR "Encoder wrote an output bundle despite GPU selection failure.\n${encoder_log}"
    )
endif()

string(REGEX MATCHALL "256x256, 3 channels" rgb_channel_matches "${encoder_log}")
list(LENGTH rgb_channel_matches rgb_channel_match_count)
if(NOT rgb_channel_match_count EQUAL 2)
    message(FATAL_ERROR "Expected both BI_RGB BMP inputs to load with 3 channels.\n${encoder_log}")
endif()

if(encoder_log MATCHES "256x256, 4 channels")
    message(FATAL_ERROR "A BI_RGB BMP input was loaded with 4 channels.\n${encoder_log}")
endif()
