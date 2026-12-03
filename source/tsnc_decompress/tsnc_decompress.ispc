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

#include <host/tsnc_shared/tsnc_bc1.h>

#define LAYER_COUNT (3)

// decode a BC1 block.
extern void ispcDecodeBc1Block(const TsncBc1Block uniform block[], uniform uint32 uniform outPixels[]);

struct Dimensions {
    uniform uint32 output;          // x component  -- output
    uniform uint32 input;           // y component  -- input
};

enum Activation {
    TSNC_ACTIVATION_RELU = 0,       // Recitified linear unit.
    TSNC_ACTIVATION_SILU = 1,       // Sigmoid linear unit.
    TSNC_ACTIVATION_GELU = 2        // MSE linear unit.
};

// rectified linear unit
static inline float activationRelu(float x)
{
    return max(x, 0.0f);
}

// sigmoid linear unit
static inline float activationSilu(float x)
{
    return (x * (1.0f / (1.0f + exp(-x))));
}

// gaussian error linear unit
static inline float activationGelu(float x)
{
    const float p = 0.544790f;
    return 0.5f * x * (1.0f + x / sqrt(p + x * x));
}

// implement activation function.
static inline float activation(uniform Activation activationFunction, float x)
{
    switch (activationFunction)
    {
    case TSNC_ACTIVATION_RELU:
        return activationRelu(x);
    case TSNC_ACTIVATION_SILU:
        return activationSilu(x);
    case TSNC_ACTIVATION_GELU:
        return activationGelu(x);
    }
}

static inline void storeRgba8(
    uniform TsncColorRgba8 uniform* uniform outPixel,
    uniform float r,
    uniform float g,
    uniform float b)
{
    outPixel->r = (uint8)(clamp(r, 0.0f, 1.0f) * 255.0f);
    outPixel->g = (uint8)(clamp(g, 0.0f, 1.0f) * 255.0f);
    outPixel->b = (uint8)(clamp(b, 0.0f, 1.0f) * 255.0f);
    outPixel->a = 255;
}

static inline void evaluteMlpFp16(
    uniform const float channels[],
    uniform Activation activationFunction,
    uniform Dimensions dims[LAYER_COUNT],
    uniform const float16* uniform weights[LAYER_COUNT],
    uniform const float16* uniform biases[LAYER_COUNT],
    uniform float output[])
{
    uniform float16 ping[64];
    uniform float16 pong[64];

    // Layer 0
    foreach (x = 0 ... dims[0].output)
    {
        varying float16 accumulator =  biases[0][x];

        for (uniform uint32 l = 0; l < dims[0].input; ++l)
        {
            const uint32 weightIndex = l * dims[0].output + x;
            accumulator += channels[l] * weights[0][weightIndex];
        }

        accumulator = activation(activationFunction, accumulator);
        ping[x] = accumulator;
    }

    // Layer 1
    foreach (x = 0 ... dims[1].output)
    {
        varying float16 accumulator = biases[1][x];

        for (uniform uint32 l = 0; l < dims[1].input; ++l)
        {
            const uint32 weightIndex = l * dims[1].output + x;
            accumulator += ping[l] * weights[1][weightIndex];
        }

        accumulator = activation(activationFunction, accumulator);
        pong[x] = accumulator;
    }

    // Layer 2
    foreach (x = 0 ... dims[2].output)
    {
        varying float16 accumulator = biases[2][x];

        for (uniform uint32 l = 0; l < dims[2].input; ++l)
        {
            const uint32 weightIndex = l * dims[2].output + x;
            accumulator += pong[l] * weights[2][weightIndex];
        }

        output[x] = (float)accumulator;
    }
}


// evaluate an MLP for a set of color channels sampled from a BC1 block
static inline void evaluteMlp(
    uniform const float channels[],
    uniform Activation activationFunction,
    uniform Dimensions dims[LAYER_COUNT],
    uniform const float* uniform weights[LAYER_COUNT],
    uniform const float* uniform biases[LAYER_COUNT],
    uniform float output[])
{
    uniform float ping[64];
    uniform float pong[64];

    // Layer 0
    foreach (x = 0 ... dims[0].output)
    {
        varying float accumulator = 0.0f;

        for (uniform uint32 l = 0; l < dims[0].input; ++l)
        {
            varying uint32 weightIndex = l * dims[0].output + x;
            accumulator += channels[l]  * weights[0][weightIndex];
        }

        accumulator += biases[0][x];
        accumulator = activation(activationFunction, accumulator);
        ping[x] = accumulator;
    }

    // Layer 1
    foreach (x = 0 ... dims[1].output)
    {
        varying float accumulator = 0.0f;

        for (uniform uint32 l = 0; l < dims[0].output; ++l)
        {
            const uint32 weightIndex = l * dims[1].output + x;
            accumulator += ping[l] * weights[1][weightIndex];
        }

        accumulator += biases[1][x];
        accumulator = activation(activationFunction, accumulator);
        pong[x] = accumulator;
    }

    // Layer 2
    foreach (x = 0 ... dims[2].output)
    {
        float accumulator = 0.0f;
        
        // Apply weights to all inputs.
        for (uniform uint32 l = 0; l < dims[1].output; ++l)
        {
            const uint32 weightIndex = l * dims[2].output + x;
            accumulator += pong[l] * weights[2][weightIndex];
        }
    
        accumulator += biases[2][x];
    
        output[x] = accumulator;
    }
}

//#define TSNC_DIAGNOSTIC_DUMP_RAW_LATENT

// decode a set of color channels.
export void ispcDecodeFloat16(
    uniform const float channels[],
    uniform Activation activationFunction,
    uniform Dimensions dims[LAYER_COUNT],
    uniform const float16* uniform weights[LAYER_COUNT],
    uniform const float16* uniform biases[LAYER_COUNT],
    uniform float output[])
{
#if defined(TSNC_DIAGNOSTIC_DUMP_RAW_LATENT)
    output[0] = channels[0];
    output[1] = channels[1];
    output[2] = channels[2];
    output[3] = channels[3];
    output[4] = channels[4];
    output[5] = channels[5];
    output[6] = channels[6];
    output[7] = channels[7];
    output[8] = channels[8];
    output[9] = channels[9];
    output[10] = channels[10];
    output[11] = channels[11];
#else
    evaluteMlpFp16(channels, activationFunction, dims, weights, biases, output);
    for (uniform uint32 currentPixelIndex = 0; currentPixelIndex < TSNC_BC1_BLOCK_PIXELS; ++currentPixelIndex)
    {
        output[currentPixelIndex] = clamp(output[currentPixelIndex], 0.0f, 1.0f);
    }

#endif // #if defined(TSNC_DIAGNOSTIC_DUMP_RAW_LATENT)
}

// decode a set of color channels.
export void ispcDecodeFloat32(
    uniform const float channels[],
    uniform Activation activationFunction,
    uniform Dimensions dims[LAYER_COUNT],
    uniform const float* uniform weights[LAYER_COUNT],
    uniform const float* uniform biases[LAYER_COUNT],
    uniform float output[])
{
#if defined(TSNC_DIAGNOSTIC_DUMP_RAW_LATENT)
    output[0] = channels[0];
    output[1] = channels[1];
    output[2] = channels[2];
    output[3] = channels[3];
    output[4] = channels[4];
    output[5] = channels[5];
    output[6] = channels[6];
    output[7] = channels[7];
    output[8] = channels[8];
    output[9] = channels[9];
    output[10] = channels[10];
    output[11] = channels[11];
#else
    evaluteMlp(channels, activationFunction, dims, weights, biases, output);
    for (uniform uint32 currentPixelIndex = 0; currentPixelIndex < TSNC_BC1_BLOCK_PIXELS; ++currentPixelIndex)
    {
        output[currentPixelIndex] = clamp(output[currentPixelIndex], 0.0f, 1.0f);
    }
#endif // #if defined(TSNC_DIAGNOSTIC_DUMP_RAW_LATENT)
}

// decode full texture of BC1 blocks.
export void ispcDecodeBlocksFloat16(
    const TsncBc1Block uniform block0[],
    const TsncBc1Block uniform block1[],
    const TsncBc1Block uniform block2[],
    const TsncBc1Block uniform block3[],
    uniform Activation activationFunction,
    uniform Dimensions dims[LAYER_COUNT],
    uniform const float16* uniform weights[LAYER_COUNT],
    uniform const float16* uniform biases[LAYER_COUNT],
    uniform TsncColorRgba8 uniform outPixels[])
{
    // Decode all the blocks into a collection of pixels, one per layer.
    uniform uint32 sample0[TSNC_BC1_BLOCK_PIXELS];
    uniform uint32 sample1[TSNC_BC1_BLOCK_PIXELS];
    uniform uint32 sample2[TSNC_BC1_BLOCK_PIXELS];
    uniform uint32 sample3[TSNC_BC1_BLOCK_PIXELS];

    ispcDecodeBc1Block(block0, sample0);
    ispcDecodeBc1Block(block1, sample1);
    ispcDecodeBc1Block(block2, sample2);
    ispcDecodeBc1Block(block3, sample3);

    // Calculate reciprocal to avoid division in inner loop.
    uniform float normalizeScalar = 1.0f / 255.0f;

    for (uniform uint32 currentPixelIndex = 0; currentPixelIndex < TSNC_BC1_BLOCK_PIXELS; ++currentPixelIndex)
    {
        uniform const float channels[] = {
            (float)((sample0[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample0[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample0[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            (float)((sample1[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample1[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample1[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            (float)((sample2[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample2[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample2[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            (float)((sample3[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample3[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample3[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            0.0f,
            0.0f,
            0.0f,
            0.0f,
        };

        uniform TsncColorRgba8 uniform* uniform out0Pixel =
            &outPixels[0 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];
        uniform TsncColorRgba8 uniform* uniform out1Pixel =
            &outPixels[1 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];
        uniform TsncColorRgba8 uniform* uniform out2Pixel =
            &outPixels[2 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];
        uniform TsncColorRgba8 uniform* uniform out3Pixel =
            &outPixels[3 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];

#if defined(TSNC_DIAGNOSTIC_DUMP_RAW_LATENT)
        storeRgba8(out0Pixel, channels[0], channels[1], channels[2]);
        storeRgba8(out1Pixel, channels[3], channels[4], channels[5]);
        storeRgba8(out2Pixel, channels[6], channels[7], channels[8]);
        storeRgba8(out3Pixel, channels[9], channels[10], channels[11]);
#else
        uniform float output[16];
        for (uniform uint32 outputIndex = 0; outputIndex < 16; ++outputIndex)
            output[outputIndex] = 0.0f;
        evaluteMlpFp16(&channels[0], activationFunction, dims, weights, biases, &output[0]);

        storeRgba8(out0Pixel, output[0], output[1], output[2]);
        storeRgba8(out1Pixel, output[3], output[4], output[5]);
        storeRgba8(out2Pixel, output[6], output[7], output[8]);
        storeRgba8(out3Pixel, output[9], output[10], output[11]);
#endif
    }
}


// decode full texture of BC1 blocks.
export void ispcDecodeBlocksFloat32(
    const TsncBc1Block uniform block0[],
    const TsncBc1Block uniform block1[],
    const TsncBc1Block uniform block2[],
    const TsncBc1Block uniform block3[],
    uniform Activation activationFunction,
    uniform Dimensions dims[LAYER_COUNT],
    uniform const float* uniform weights[LAYER_COUNT],
    uniform const float* uniform biases[LAYER_COUNT],
    uniform TsncColorRgba8 uniform outPixels[])
{
    // Decode all the blocks into a collection of pixels, one per layer.
    uniform uint32 sample0[TSNC_BC1_BLOCK_PIXELS];
    uniform uint32 sample1[TSNC_BC1_BLOCK_PIXELS];
    uniform uint32 sample2[TSNC_BC1_BLOCK_PIXELS];
    uniform uint32 sample3[TSNC_BC1_BLOCK_PIXELS];

    ispcDecodeBc1Block(block0, sample0);
    ispcDecodeBc1Block(block1, sample1);
    ispcDecodeBc1Block(block2, sample2);
    ispcDecodeBc1Block(block3, sample3);

    // Calculate reciprocal to avoid division in inner loop.
    uniform float normalizeScalar = 1.0f / 255.0f;

    for (uniform uint32 currentPixelIndex = 0; currentPixelIndex < TSNC_BC1_BLOCK_PIXELS; ++currentPixelIndex)
    {
        uniform const float channels[] = {
            (float)((sample0[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample0[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample0[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            (float)((sample1[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample1[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample1[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            (float)((sample2[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample2[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample2[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            (float)((sample3[currentPixelIndex] >> 0) & 0xff) * normalizeScalar,
            (float)((sample3[currentPixelIndex] >> 8) & 0xff) * normalizeScalar,
            (float)((sample3[currentPixelIndex] >> 16) & 0xff) * normalizeScalar,
            0.0f,
            0.0f,
            0.0f,
            0.0f,
        };

        uniform float output[16];
        for (uniform uint32 outputIndex = 0; outputIndex < 16; ++outputIndex)
            output[outputIndex] = 0.0f;
        evaluteMlp(&channels[0], activationFunction, dims, weights, biases, &output[0]);

        uniform TsncColorRgba8 uniform* uniform out0Pixel =
            &outPixels[0 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];
        
        uniform TsncColorRgba8 uniform* uniform out1Pixel =
            &outPixels[1 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];
        
        uniform TsncColorRgba8 uniform* uniform out2Pixel =
            &outPixels[2 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];

        uniform TsncColorRgba8 uniform* uniform out3Pixel =
            &outPixels[3 * TSNC_BC1_BLOCK_PIXELS + currentPixelIndex];

        storeRgba8(out0Pixel, output[0], output[1], output[2]);
        storeRgba8(out1Pixel, output[3], output[4], output[5]);
        storeRgba8(out2Pixel, output[6], output[7], output[8]);
        storeRgba8(out3Pixel, output[9], output[10], output[11]);
    }
}
