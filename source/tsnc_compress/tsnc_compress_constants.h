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

#include <host/tsnc_compress/tsnc_compress.h>
#include <host/tsnc_shared/tsnc_bc1.h>
#include <host/tsnc_shared/tsnc_texture_bundle.h>

#define LATENT_BC_BLOCK_SIZE                (22)
#define COMPRESS_PACKED_CHANNEL_COUNT       (3)
#define COMPRESS_MAX_PACKED_TEXTURE_COUNT   (4)
#define COMPRESS_MAX_PACKED_OUTPUT_CHANNELS (COMPRESS_PACKED_CHANNEL_COUNT * COMPRESS_MAX_PACKED_TEXTURE_COUNT)

typedef struct BufferGradient
{
    float    x;
    uint32_t y;
    float    z;
    float    w;
} BufferGradient;

typedef struct ConstantDimension
{
    uint32_t x;
    uint32_t y;
} ConstantDimension;

typedef struct ConstantDiffTexture
{
    uint32_t texDimsLength;
    float    uvShift[2];
    uint32_t padding;
} ConstantDiffTexture;

typedef struct ConstantLatent
{
    uint32_t            dispatchSize[3];
    uint32_t            lod;
    ConstantDiffTexture diffTexture;
} ConstantLatent;

typedef struct ConstantTsncLatent
{
    ConstantDiffTexture latents[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
} ConstantTsncLatent;

// Constants for backward
typedef struct ConstantBackward
{
    uint32_t           dispatchSize[2];
    float              lodMax;
    uint32_t           padding;
    ConstantTsncLatent latent;
    float              lossScales[COMPRESS_MAX_PACKED_OUTPUT_CHANNELS];

} ConstantBackward;

// Constants for adam.
typedef struct ConstantAdam
{
    uint32_t cumulativeSize;
    uint32_t dispatchSize[3];
    float    learningRate;
    float    beta1;
    float    beta2;
    float    invBias1;
    float    invBias2;
    uint32_t step;
} ConstantAdam;

typedef struct MlpBcBlock
{
    union
    {
        struct
        {
            BufferGradient interpolants[TSNC_BC1_BLOCK_PIXELS];  // 4x4 grid of interpolants
            BufferGradient endPoint0[3];                         // RGB endpoint
            BufferGradient endPoint1[3];                         // RGB endpoint
        };

        BufferGradient values[LATENT_BC_BLOCK_SIZE];
    };
} MlpBcBlock;
