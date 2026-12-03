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

#include <host/tsnc_shared/tsnc_texture.h>
#include <host/tsnc_shared/tsnc_texture_bundle.h>

typedef struct TsncLatentSurface_Private
{
    TsncTextureFormat textureFormat;
    uint32_t          width;
    uint32_t          height;
    uint32_t          mipLevelOffsets[TSNC_TEXTURE_MAX_MIP_LEVELS];
    uint32_t          mipCount;
    uint32_t          shiftX;
    uint32_t          shiftY;
    uint32_t          padding;
    void*             pixelData;
    size_t            pixelDataSize;
} TsncLatentSurface_Private;

typedef struct TsncNetworkLayer_Private
{
    uint32_t        outputCount;
    uint32_t        inputCount;
    TsncValueFormat format;
    uint32_t        index;
    void*           weightBuffer;
    void*           biasBuffer;
    uint32_t        weightCount;
    uint32_t        biasCount;
} TsncNetworkLayer_Private;

typedef struct TsncTextureBundle_Private
{
    uint64_t                  hash;
    TsncNetworkLayer_Private  layers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS];
    TsncLatentSurface_Private latents[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    uint32_t                  layerCount;
    uint32_t                  latentCount;
    TsncValueFormat           format;
    TsncActiviationFunction   activationFunction;
} TsncTextureBundle_Private;
