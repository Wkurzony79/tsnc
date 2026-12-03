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

#if !defined(TSNC_CORE_HLSL)
#define TSNC_CORE_HLSL

// The maximum number of channels in TSNC latent data.
#define TSNC_MAX_CHANNELS           (12)

// The number of layers in the TSNC network.
#define TSNC_TEXTURE_BUNDLE_LAYERS  (3)

// The input width is fixed at four three-channel latent textures.
#define TSNC_MODEL_LAYER0_IN         (TSNC_MAX_CHANNELS)

#if !defined(TSNC_MODEL_LAYER1_IN)
#pragma message ("No value was defined for TSNC_MODEL_LAYER1_IN. Defaulting to 32.")
#define TSNC_MODEL_LAYER1_IN         (32)
#endif

#if !defined(TSNC_MODEL_LAYER2_IN)
#pragma message ("No value was defined for TSNC_MODEL_LAYER2_IN. Defaulting to 32.")
#define TSNC_MODEL_LAYER2_IN         (32)
#endif

#if !defined(TSNC_MODEL_LAYER2_OUT)
#pragma message ("No value was defined for TSNC_MODEL_LAYER2_OUT. Defaulting to 9.")
#define TSNC_MODEL_LAYER2_OUT        (9)
#endif

#define TSNC_MODEL_LAYER0_OUT        (TSNC_MODEL_LAYER1_IN)
#define TSNC_MODEL_LAYER1_OUT        (TSNC_MODEL_LAYER2_IN)
#define TSNC_MAX_LAYER_SIZE          ((TSNC_MODEL_LAYER0_OUT) > (TSNC_MODEL_LAYER1_OUT) ? (TSNC_MODEL_LAYER0_OUT) : (TSNC_MODEL_LAYER1_OUT))

#if !((TSNC_MODEL_LAYER2_OUT == 6) || (TSNC_MODEL_LAYER2_OUT == 9) || (TSNC_MODEL_LAYER2_OUT == 12))
#error Only 6, 9 or 12 output channels are supported for TSNC_MODEL_LAYER2_OUT.
#endif

#if !((TSNC_MODEL_LAYER1_IN == 16) || (TSNC_MODEL_LAYER1_IN == 32) || (TSNC_MODEL_LAYER1_IN == 64))
#error Only 16, 32 or 64 input channels are supported for TSNC_MODEL_LAYER1_IN.
#endif

#if !((TSNC_MODEL_LAYER2_IN == 16) || (TSNC_MODEL_LAYER2_IN == 32) || (TSNC_MODEL_LAYER2_IN == 64))
#error Only 16, 32 or 64 input channels are supported for TSNC_MODEL_LAYER2_IN.
#endif

#if (defined(TSNC_ACTIVATION_RELU) + defined(TSNC_ACTIVATION_SILU) + defined(TSNC_ACTIVATION_GELU)) > 1
#error Choose only one TSNC activation function.
#elif !defined(TSNC_ACTIVATION_RELU) && !defined(TSNC_ACTIVATION_SILU) && !defined(TSNC_ACTIVATION_GELU)
#pragma message ("No value activation function was defined. Falling back to TSNC_ACTIVATION_RELU. You should define either TSNC_ACTIVATION_RELU, TSNC_ACTIVATION_SILU or TSNC_ACTIVATION_GELU.")
#define TSNC_ACTIVATION_RELU (1)
#endif

#if (defined(TSNC_FMA_IMPLEMENTATION) + defined(TSNC_LINALG_IMPLEMENTATION) + defined(TSNC_CPU_IMPLEMENTATION)) != 1
#error Choose exactly one of TSNC_FMA_IMPLEMENTATION, TSNC_LINALG_IMPLEMENTATION or TSNC_CPU_IMPLEMENTATION.
#endif

#if defined(TSNC_FMA_IMPLEMENTATION)
#if !(((__SHADER_TARGET_MAJOR > 6) || (__SHADER_TARGET_MAJOR == 6 && __SHADER_TARGET_MINOR >= 2)) && (__HLSL_VERSION >= 2021))
#error Using TSNC_FMA_IMPLEMENTATION requires a profile with at least Shader Model 6.2.
#endif
#endif

#if defined(TSNC_LINALG_IMPLEMENTATION)
#if !(((__SHADER_TARGET_MAJOR > 6) || (__SHADER_TARGET_MAJOR == 6 && __SHADER_TARGET_MINOR >= 10)) && (__HLSL_VERSION >= 2021))
#error Using TSNC_LINALG_IMPLEMENTATION requires a profile with at least Shader Model 6.10.
#endif
#endif

#if (defined(TSNC_FP32) + defined(TSNC_FP16)) != 1
#error Choose exactly one of TSNC_FP32 or TSNC_FP16.
#endif

#if defined(TSNC_FMA_IMPLEMENTATION) || defined(TSNC_LINALG_IMPLEMENTATION)

#define TSNC_PARAMETER_IN                   in
#define TSNC_PARAMETER_OUT                  out
#define TSNC_PARAMETER_INOUT                inout
#define TSNC_PARAMETER_UNIFORM              uniform
#define TSNC_STATIC                         static
#define TSNC_UNROLL                         [unroll]

#if (((__SHADER_TARGET_MAJOR > 6) || (__SHADER_TARGET_MAJOR == 6 && __SHADER_TARGET_MINOR >= 2)) && (__HLSL_VERSION >= 2021))
typedef int2                                TsncInt32x2;
typedef uint                                TsncUInt32;
typedef uint2                               TsncUInt32x2;
typedef uint3                               TsncUInt32x3;
typedef uint4                               TsncUInt32x4;
typedef float2                              TsncFloat2;
typedef float3                              TsncFloat3;
typedef float4                              TsncFloat4;
typedef float16_t                           TsncHalf;
#ifdef TSNC_FP32
typedef float                               TsncReal;
typedef float4                              TsncReal4;
#else
typedef float16_t                           TsncReal;
typedef half4                               TsncReal4;
#endif
#endif
#endif

#if defined(TSNC_FMA_IMPLEMENTATION)
#if (((__SHADER_TARGET_MAJOR > 6) || (__SHADER_TARGET_MAJOR == 6 && __SHADER_TARGET_MINOR >= 2)) && (__HLSL_VERSION >= 2021))
typedef StructuredBuffer<TsncReal4>         TsncBufferReal;
typedef StructuredBuffer<TsncReal>          TsncBufferRealScalar;
#endif
#endif

#if defined(TSNC_LINALG_IMPLEMENTATION)
#include "linalg.h"
#if (((__SHADER_TARGET_MAJOR > 6) || (__SHADER_TARGET_MAJOR == 6 && __SHADER_TARGET_MINOR >= 2)) && (__HLSL_VERSION >= 2021))
typedef ByteAddressBuffer                   TsncBufferReal;
#endif
#endif

#if defined(TSNC_CPU_IMPLEMENTATION)
#define TSNC_PARAMETER_IN
#define TSNC_PARAMETER_OUT
#define TSNC_PARAMETER_INOUT
#define TSNC_PARAMETER_UNIFORM
#define TSNC_STATIC                         static
#define TSNC_UNROLL

typedef struct TsncUInt32x2
{
    uint32_t x;
    uint32_t y;
} TsncUInt32x2;

typedef struct TsncUInt32x3
{
    uint32_t x;
    uint32_t y;
    uint32_t z;
} TsncUInt32x3;

typedef struct TsncUInt32x4
{
    uint32_t x;
    uint32_t y;
    uint32_t z;
    uint32_t w;
} TsncUInt32x4;

typedef struct TsncInt32x2
{
    int32_t x;
    int32_t y;
} TsncInt32x2;

typedef struct TsncFloat2
{
    float x;
    float y;
} TsncFloat2;

typedef struct TsncFloat3
{
    float x;
    float y;
    float z;
} TsncFloat3;

typedef struct TsncFloat4
{
    float x;
    float y;
    float z;
    float w;
} TsncFloat4;

typedef uint32_t                            TsncUInt32;
typedef float                               TsncHalf;
#ifdef TSNC_FP32
typedef float                               TsncReal;
#else
typedef TsncHalf                            TsncReal;
#endif
typedef TsncReal*                           TsncBufferReal;
#endif

typedef struct TsncChannels
{
#if defined(TSNC_LINALG_IMPLEMENTATION)
    // Define a cooperative vector from linalg.
    vector<TsncReal, TSNC_MAX_CHANNELS> data;
#elif defined(TSNC_FMA_IMPLEMENTATION)
    TsncReal data[TSNC_MAX_CHANNELS];
#elif defined(TSNC_CPU_IMPLEMENTATION)
    TsncReal data[TSNC_MAX_CHANNELS];
#endif
} TsncChannels;

typedef struct TsncModelLayer
{
    TsncBufferReal weightBuffer;
    TsncBufferReal biasesBuffer;
} TsncModelLayer;

typedef struct TsncModel
{
    TsncModelLayer layers[TSNC_TEXTURE_BUNDLE_LAYERS];
} TsncModel;

#ifndef TSNC_TYPES_ONLY
#if defined(TSNC_LINALG_IMPLEMENTATION)
vector<TsncReal, TSNC_MAX_CHANNELS> tsncFMA(TSNC_PARAMETER_IN TsncReal firstValue, TSNC_PARAMETER_IN TsncReal secondValue, TSNC_PARAMETER_IN TsncReal accumulator)
{
    return firstValue * secondValue + accumulator;
}

vector<TsncReal, TSNC_MAX_CHANNELS> tsncMax(TSNC_PARAMETER_IN vector<TsncReal, TSNC_MAX_CHANNELS> value, TSNC_PARAMETER_IN TsncReal minimumValue)
{
    return max(value, minimumValue);
}

vector<TsncReal, 16> tsncMax(TSNC_PARAMETER_IN vector<TsncReal, 16> value, TSNC_PARAMETER_IN TsncReal minimumValue)
{
    return max(value, minimumValue);
}

vector<TsncReal, 32> tsncMax(TSNC_PARAMETER_IN vector<TsncReal, 32> value, TSNC_PARAMETER_IN TsncReal minimumValue)
{
    return max(value, minimumValue);
}

vector<TsncReal, 64> tsncMax(TSNC_PARAMETER_IN vector<TsncReal, 64> value, TSNC_PARAMETER_IN TsncReal minimumValue)
{
    return max(value, minimumValue);
}

vector<TsncReal, TSNC_MAX_CHANNELS> tsncExp(TSNC_PARAMETER_IN vector<TsncReal, TSNC_MAX_CHANNELS> value)
{
    return exp(value);
}

vector<TsncReal, 16> tsncExp(TSNC_PARAMETER_IN vector<TsncReal, 16> value)
{
    return exp(value);
}

vector<TsncReal, 32> tsncExp(TSNC_PARAMETER_IN vector<TsncReal, 32> value)
{
    return exp(value);
}

vector<TsncReal, 64> tsncExp(TSNC_PARAMETER_IN vector<TsncReal, 64> value)
{
    return exp(value);
}

vector<TsncReal, TSNC_MAX_CHANNELS> tsncTanh(TSNC_PARAMETER_IN vector<TsncReal, TSNC_MAX_CHANNELS> value)
{
    return tanh(value);
}

vector<TsncReal, TSNC_MAX_CHANNELS> tsncSqrt(TSNC_PARAMETER_IN vector<TsncReal, TSNC_MAX_CHANNELS> value)
{
    return sqrt(value);
}

vector<TsncReal, 16> tsncSqrt(TSNC_PARAMETER_IN vector<TsncReal, 16> value)
{
    return sqrt(value);
}

vector<TsncReal, 32> tsncSqrt(TSNC_PARAMETER_IN vector<TsncReal, 32> value)
{
    return sqrt(value);
}

vector<TsncReal, 64> tsncSqrt(TSNC_PARAMETER_IN vector<TsncReal, 64> value)
{
    return sqrt(value);
}
#elif defined(TSNC_FMA_IMPLEMENTATION)
TsncReal tsncFMA(TSNC_PARAMETER_IN TsncReal firstValue, TSNC_PARAMETER_IN TsncReal secondValue, TSNC_PARAMETER_IN TsncReal accumulator)
{
    return firstValue * secondValue + accumulator;
}

TsncReal tsncMax(TSNC_PARAMETER_IN TsncReal value, TSNC_PARAMETER_IN TsncReal minimumValue)
{
    return max(value, minimumValue);
}

TsncReal tsncExp(TSNC_PARAMETER_IN TsncReal value)
{
    return TsncReal(exp(value));
}

TsncReal tsncTanh(TSNC_PARAMETER_IN TsncReal value)
{
    return TsncReal(tanh(value));
}

TsncReal tsncSqrt(TSNC_PARAMETER_IN TsncReal value)
{
    return TsncReal(sqrt(value));
}
#elif defined(TSNC_CPU_IMPLEMENTATION)
__forceinline TsncReal tsncFMA(TsncReal firstValue, TsncReal secondValue, TsncReal accumulator)
{
    return firstValue * secondValue + accumulator;
}

TsncReal tsncMax(TsncReal value, TsncReal minimumValue)
{
    return fmax(value, minimumValue);
}

TsncReal tsncExp(TsncReal value)
{
    return exp(value);
}

TsncReal tsncTanh(TsncReal value)
{
    return TsncReal(tanh(value));
}

TsncReal tsncSqrt(TsncReal value)
{
    return TsncReal(sqrt(value));
}
#endif

#if defined(TSNC_ACTIVATION_RELU)
#define TSNC_ACTIVATION_EXPRESSION(VALUE) tsncMax((VALUE), (TsncReal)0.0f)
#elif defined(TSNC_ACTIVATION_SILU)
#define TSNC_ACTIVATION_EXPRESSION(VALUE) ((VALUE) * ((TsncReal)1.0f / ((TsncReal)1.0f + tsncExp(-(VALUE)))))
#elif defined(TSNC_ACTIVATION_GELU)
#define TSNC_ACTIVATION_EXPRESSION(VALUE) ((TsncReal)0.5f * (VALUE) * ((TsncReal)1.0f + (VALUE) / tsncSqrt((TsncReal)0.544790f + (VALUE) * (VALUE))))
#endif

#if defined(TSNC_LINALG_IMPLEMENTATION)
vector<TsncReal, 16> tsncActivation(TSNC_PARAMETER_IN vector<TsncReal, 16> value)
{
    return TSNC_ACTIVATION_EXPRESSION(value);
}

vector<TsncReal, 32> tsncActivation(TSNC_PARAMETER_IN vector<TsncReal, 32> value)
{
    return TSNC_ACTIVATION_EXPRESSION(value);
}

vector<TsncReal, 64> tsncActivation(TSNC_PARAMETER_IN vector<TsncReal, 64> value)
{
    return TSNC_ACTIVATION_EXPRESSION(value);
}
#else
TsncReal tsncActivation(TSNC_PARAMETER_IN TsncReal value)
{
    return TSNC_ACTIVATION_EXPRESSION(value);
}

TsncReal tsncActivationDerivative(TSNC_PARAMETER_IN TsncReal value)
{
#if defined(TSNC_ACTIVATION_RELU)
    return value > (TsncReal)0.0f ? (TsncReal)1.0f : (TsncReal)0.0f;
#elif defined(TSNC_ACTIVATION_SILU)
    const TsncReal sigmoid = (TsncReal)1.0f / ((TsncReal)1.0f + tsncExp(-value));
    return sigmoid + value * sigmoid * ((TsncReal)1.0f - sigmoid);
#elif defined(TSNC_ACTIVATION_GELU)
    const TsncReal radiusSquared = (TsncReal)0.544790f + value * value;
    const TsncReal radius        = tsncSqrt(radiusSquared);
    return (TsncReal)0.5f * ((TsncReal)1.0f + value / radius) + (TsncReal)0.5f * value * (TsncReal)0.544790f / (radiusSquared * radius);
#endif
}
#endif

#undef TSNC_ACTIVATION_EXPRESSION
#endif
#endif