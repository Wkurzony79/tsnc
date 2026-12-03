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

set(TARGET tsnc_decompress_test)

add_executable(
    ${TARGET}
    tsnc_test_decompress.cpp tsnc_test_decompress.h
)

target_link_libraries(
    ${TARGET}
    PRIVATE gtest_main gmock tsnc_shared tsnc_decompress
)

set(TEST_DATA_DIR ${CMAKE_SOURCE_DIR}/tests/data/)

target_compile_definitions(tsnc_decompress_test PRIVATE TEST_DATA_DIR="${TEST_DATA_DIR}")

tsnc_add_unit_test(${TARGET})

set(TSNC_INFERENCE_CONTRACT_SOURCE ${CMAKE_SOURCE_DIR}/tools/tsnc_decoder/tsnc_decode.hlsl)
set(TSNC_INFERENCE_CONTRACT_INCLUDE_FILES
    ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_shared/tsnc_core.hlsl
    ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_decompress/tsnc_inference.hlsl
    ${CMAKE_SOURCE_DIR}/external/dxc/include/hlsl/dx/linalg.h
)
set(TSNC_INFERENCE_CONTRACT_DEFINES
    LATENT_COUNT=4
    LAYER_COUNT=3
    OUTPUT_IMAGE_COUNT=2
    LATENT_BINDING_SLOT=t0
    BIASES_BINDING_SLOT=t4
    WEIGHT_BINDING_SLOT=t7
    TSNC_MODEL_LAYER2_OUT=6
)
set(TSNC_INFERENCE_CONTRACT_BINDINGS
    cb0
    s0
    t0
    t4
    t7
    u0
)
set(TSNC_INFERENCE_CONTRACT_GENERATED_FILES)

foreach(PRECISION IN ITEMS FP16 FP32)
    foreach(ACTIVATION IN ITEMS RELU SILU GELU)
        string(TOLOWER "${PRECISION}" PRECISION_LOWER)
        string(TOLOWER "${ACTIVATION}" ACTIVATION_LOWER)
        set(SHADER_VARIABLE_NAME
            s_tsnc_inference_contract_fma_${PRECISION_LOWER}_${ACTIVATION_LOWER}
        )

        tsnc_hlsl_compile_dxil(
            OUTPUT
            ${CMAKE_CURRENT_BINARY_DIR}/tsnc_inference_contract_fma_${PRECISION_LOWER}_${ACTIVATION_LOWER}.dxil
            SOURCE
            ${TSNC_INFERENCE_CONTRACT_SOURCE}
            ENTRY
            CSMain
            PROFILE
            cs_6_2
            VARIABLE_NAME
            ${SHADER_VARIABLE_NAME}
            DEFINES
            ${TSNC_INFERENCE_CONTRACT_DEFINES}
            TSNC_MODEL_LAYER1_IN=16
            TSNC_MODEL_LAYER2_IN=16
            TSNC_ACTIVATION_${ACTIVATION}=1
            TSNC_FMA_IMPLEMENTATION=1
            TSNC_${PRECISION}=1
            INCLUDES
            ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_shared
            ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_decompress
            DEPENDS
            ${TSNC_INFERENCE_CONTRACT_INCLUDE_FILES}
            OPTIONS
            -enable-16bit-types
            EXPECTED_BINDINGS
            ${TSNC_INFERENCE_CONTRACT_BINDINGS}
            EXPECTED_CBUFFER_SIZE
            80
        )

        list(APPEND TSNC_INFERENCE_CONTRACT_GENERATED_FILES ${${SHADER_VARIABLE_NAME}_FILES})
    endforeach()
endforeach()

foreach(HIDDEN_LAYER_SIZE IN ITEMS 16 32 64)
    foreach(ACTIVATION IN ITEMS RELU SILU GELU)
        string(TOLOWER "${ACTIVATION}" ACTIVATION_LOWER)
        set(SHADER_VARIABLE_NAME
            s_tsnc_inference_contract_linalg_${HIDDEN_LAYER_SIZE}_${ACTIVATION_LOWER}
        )

        tsnc_hlsl_compile_dxil(
            OUTPUT
            ${CMAKE_CURRENT_BINARY_DIR}/tsnc_inference_contract_linalg_${HIDDEN_LAYER_SIZE}_${ACTIVATION_LOWER}.dxil
            SOURCE
            ${TSNC_INFERENCE_CONTRACT_SOURCE}
            ENTRY
            CSMain
            PROFILE
            cs_6_10
            VARIABLE_NAME
            ${SHADER_VARIABLE_NAME}
            DEFINES
            ${TSNC_INFERENCE_CONTRACT_DEFINES}
            TSNC_MODEL_LAYER1_IN=${HIDDEN_LAYER_SIZE}
            TSNC_MODEL_LAYER2_IN=${HIDDEN_LAYER_SIZE}
            TSNC_ACTIVATION_${ACTIVATION}=1
            TSNC_LINALG_IMPLEMENTATION=1
            TSNC_FP16=1
            INCLUDES
            ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_shared
            ${CMAKE_SOURCE_DIR}/include/gpu/tsnc_decompress
            ${CMAKE_SOURCE_DIR}/external/dxc/include/hlsl/dx
            DEPENDS
            ${TSNC_INFERENCE_CONTRACT_INCLUDE_FILES}
            OPTIONS
            -enable-16bit-types
            EXPECTED_BINDINGS
            ${TSNC_INFERENCE_CONTRACT_BINDINGS}
            EXPECTED_CBUFFER_SIZE
            80
        )

        list(APPEND TSNC_INFERENCE_CONTRACT_GENERATED_FILES ${${SHADER_VARIABLE_NAME}_FILES})
    endforeach()
endforeach()

add_custom_target(
    tsnc_decompress_shader_contracts DEPENDS ${TSNC_INFERENCE_CONTRACT_GENERATED_FILES}
)
add_dependencies(${TARGET} tsnc_decompress_shader_contracts)
