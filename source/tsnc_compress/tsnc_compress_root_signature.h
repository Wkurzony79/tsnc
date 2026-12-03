// Copyright (C) 2026 Intel Corporation

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom
// the Software is furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES
// OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
// ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE
// OR OTHER DEALINGS IN THE SOFTWARE.

#pragma once

#include <d3d12.h>

#define MAX_DESCRIPTOR_RANGES (3)
#define MAX_ROOT_PARAMETERS   (4)

TSNC_FORWARD_DECLARE_STRUCT(D3D12_ROOT_SIGNATURE_DESC);

typedef enum TsncShaderBindingLayout
{
    TSNC_SHADER_BINDING_LAYOUT_BACKWARD_6  = 0,
    TSNC_SHADER_BINDING_LAYOUT_BACKWARD_9  = 1,
    TSNC_SHADER_BINDING_LAYOUT_BACKWARD_12 = 2,
    TSNC_SHADER_BINDING_LAYOUT_ADAM        = 3,
    TSNC_SHADER_BINDING_LAYOUT_INIT_LATENT = 4
} TsncShaderBindingLayout;

enum
{
    TSNC_BACKWARD_LATENT_SRV_COUNT = 8,
    TSNC_BACKWARD_6_SRV_COUNT      = 10,
    TSNC_BACKWARD_9_SRV_COUNT      = 11,
    TSNC_BACKWARD_12_SRV_COUNT     = 12,
    TSNC_BACKWARD_UAV_COUNT        = 8,
    TSNC_ADAM_UAV_COUNT            = 1,
    TSNC_INIT_LATENT_SRV_COUNT     = 2,
    TSNC_INIT_LATENT_UAV_COUNT     = 1
};

enum
{
    TSNC_BACKWARD_ROOT_CBV     = 0,
    TSNC_BACKWARD_ROOT_SRV     = 1,
    TSNC_BACKWARD_ROOT_UAV     = 2,
    TSNC_BACKWARD_ROOT_SAMPLER = 3,
    TSNC_ADAM_ROOT_CBV         = 0,
    TSNC_ADAM_ROOT_UAV         = 1,
    TSNC_INIT_LATENT_ROOT_CBV  = 0,
    TSNC_INIT_LATENT_ROOT_SRV  = 1,
    TSNC_INIT_LATENT_ROOT_UAV  = 2
};

typedef struct RootSignatureBuildContext
{
    D3D12_DESCRIPTOR_RANGE ranges[MAX_DESCRIPTOR_RANGES];
    uint32_t               rangeCount;
    D3D12_ROOT_PARAMETER   parameters[MAX_ROOT_PARAMETERS];
    uint32_t               parameterCount;
} RootSignatureBuildContext;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

TsncReturnCode buildRootSignatureDescription(RootSignatureBuildContext* buildContext, TsncShaderBindingLayout layout, D3D12_ROOT_SIGNATURE_DESC* outDescription);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus