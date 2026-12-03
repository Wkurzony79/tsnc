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

#include "tsnc_core.hlsl"
#include "tsnc_inference.hlsl"

Texture2D       latentSpace[LATENT_COUNT] : register(LATENT_BINDING_SLOT);
TsncBufferReal  layerBiases[LAYER_COUNT] : register(BIASES_BINDING_SLOT);
TsncBufferReal  layerWeight[LAYER_COUNT] : register(WEIGHT_BINDING_SLOT);

SamplerState g_sampler : register(s0);

struct PSInput
{
    TsncFloat4 pos : SV_POSITION;
    TsncFloat2 uv  : TEXCOORD;
};

TsncFloat4 PSMain(PSInput input) : SV_TARGET
{
    TsncModel       model;
    TsncChannels    channels;
    
    for (TsncUInt32 layerIndex = 0; layerIndex < LAYER_COUNT; ++layerIndex)
    {
        model.layers[layerIndex].biasesBuffer = layerBiases[layerIndex];
        model.layers[layerIndex].weightBuffer = layerWeight[layerIndex];
    }
    
    for (TsncUInt32 i = 0; i < LATENT_COUNT; ++i)
    {
        TsncFloat2 quadrantUV = input.uv * 0.25f;
        TsncFloat4 sample = latentSpace[i].Sample(g_sampler, quadrantUV);
        
        tsncSetChannelData(channels, i * 3 + 0, (TsncReal)sample.r);
        tsncSetChannelData(channels, i * 3 + 1, (TsncReal)sample.g);
        tsncSetChannelData(channels, i * 3 + 2, (TsncReal)sample.b);
    }
    
    TsncUInt32 quadrantIndex = 0;
    
    if (input.uv.x >= 0.5f)
        quadrantIndex += 1;
    if (input.uv.y >= 0.5f)
        quadrantIndex += 2;
    
    TsncUInt32 channelOffset = quadrantIndex * 3;
    
    tsncDecode(channels, model);
    
    return TsncFloat4(channels.data[channelOffset + 0], channels.data[channelOffset + 1], channels.data[channelOffset + 2], 1.0f);  
}