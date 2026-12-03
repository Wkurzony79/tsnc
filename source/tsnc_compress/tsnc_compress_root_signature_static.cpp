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

// clang-format off
#include <host/tsnc_shared/tsnc_error.h>
#include "tsnc_compress_root_signature.h"
#include <d3d12.h>
// clang-format on

static void addCbv(RootSignatureBuildContext* context, uint32_t shaderRegister)
{
    D3D12_ROOT_PARAMETER* parameter      = &context->parameters[context->parameterCount++];
    parameter->ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV;
    parameter->Descriptor.ShaderRegister = shaderRegister;
    parameter->Descriptor.RegisterSpace  = 0;
    parameter->ShaderVisibility          = D3D12_SHADER_VISIBILITY_ALL;
}

static void addDescriptorTable(RootSignatureBuildContext* context, D3D12_DESCRIPTOR_RANGE_TYPE type, uint32_t descriptorCount)
{
    D3D12_DESCRIPTOR_RANGE* range            = &context->ranges[context->rangeCount++];
    range->RangeType                         = type;
    range->NumDescriptors                    = descriptorCount;
    range->BaseShaderRegister                = 0;
    range->RegisterSpace                     = 0;
    range->OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER* parameter                = &context->parameters[context->parameterCount++];
    parameter->ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameter->DescriptorTable.NumDescriptorRanges = 1;
    parameter->DescriptorTable.pDescriptorRanges   = range;
    parameter->ShaderVisibility                    = D3D12_SHADER_VISIBILITY_ALL;
}

TsncReturnCode buildRootSignatureDescription(RootSignatureBuildContext* context, TsncShaderBindingLayout layout, D3D12_ROOT_SIGNATURE_DESC* outDescription)
{
    TSNC_RETURN_ON_ERROR(context, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outDescription, TSNC_ERROR_NULL_POINTER);

    memset(context, 0, sizeof(*context));
    memset(outDescription, 0, sizeof(*outDescription));

    addCbv(context, 0);

    switch (layout)
    {
    case TSNC_SHADER_BINDING_LAYOUT_BACKWARD_6:
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SRV, TSNC_BACKWARD_6_SRV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, TSNC_BACKWARD_UAV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1);
        break;
    case TSNC_SHADER_BINDING_LAYOUT_BACKWARD_9:
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SRV, TSNC_BACKWARD_9_SRV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, TSNC_BACKWARD_UAV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1);
        break;
    case TSNC_SHADER_BINDING_LAYOUT_BACKWARD_12:
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SRV, TSNC_BACKWARD_12_SRV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, TSNC_BACKWARD_UAV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1);
        break;
    case TSNC_SHADER_BINDING_LAYOUT_ADAM:
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, TSNC_ADAM_UAV_COUNT);
        break;
    case TSNC_SHADER_BINDING_LAYOUT_INIT_LATENT:
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_SRV, TSNC_INIT_LATENT_SRV_COUNT);
        addDescriptorTable(context, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, TSNC_INIT_LATENT_UAV_COUNT);
        break;
    default:
        return TSNC_ERROR_INVALID_ARGUMENT;
    }

    outDescription->NumParameters     = context->parameterCount;
    outDescription->pParameters       = context->parameters;
    outDescription->NumStaticSamplers = 0;
    outDescription->pStaticSamplers   = NULL;
    outDescription->Flags             = D3D12_ROOT_SIGNATURE_FLAG_NONE;
    return TSNC_OK;
}