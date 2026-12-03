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

#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_shared/tsnc_prefilter.h>
#include <host/tsnc_shared/tsnc_texture.h>
#include <math.h>

#define ENABLE_ISPC_PREFILTER       1
#define PREFILTER_RGB_CHANNEL_COUNT (3)
#define PREFILTER_MAX_CHANNEL_COUNT (4)

typedef struct DataSource
{
    const void* data;
    uint32_t    width;
    uint32_t    height;
    uint32_t    mipLevel;
    uint32_t    channelCount;
} DataSource;

// function pointer type for filtering function
typedef void (*FilterFunction)(const DataSource* source, DataSource* destination);

#if ENABLE_ISPC_PREFILTER
// Forward declarations of ISPC implemented functions.
extern "C"
{
void ispcFilterPointRgb8(const DataSource* source, DataSource* destination);
void ispcFilterPointRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterBilinearRgb8(const DataSource* source, DataSource* destination);
void ispcFilterBilinearRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterTriangleRgb8(const DataSource* source, DataSource* destination);
void ispcFilterTriangleRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterGaussianRgb8(const DataSource* source, DataSource* destination);
void ispcFilterGaussianRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterLanczos2Rgb8(const DataSource* source, DataSource* destination);
void ispcFilterLanczos2Rgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterLanczos3Rgb8(const DataSource* source, DataSource* destination);
void ispcFilterLanczos3Rgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterKaiserRgb8(const DataSource* source, DataSource* destination);
void ispcFilterKaiserRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterToksvigRgb8(const DataSource* source, DataSource* destination);
void ispcFilterToksvigRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterBicubicRgb8(const DataSource* source, DataSource* destination);
void ispcFilterBicubicRgb32Float(const DataSource* source, DataSource* destination);
void ispcFilterSharpenRgb8(const DataSource* source, DataSource* destination);
void ispcFilterSharpenRgb32Float(const DataSource* source, DataSource* destination);
}

// Table of filters indexed by TsncPrefilterType, TsncPixelFormat
static FilterFunction s_filterFunctionTable[TSNC_PREFILTER_COUNT][TSNC_PIXEL_FORMAT_COUNT] = {

    {NULL, NULL, NULL, NULL, ispcFilterPointRgb8, ispcFilterPointRgb32Float, NULL, NULL},        // TSNC_PREFILTER_POINT
    {NULL, NULL, NULL, NULL, ispcFilterBilinearRgb8, ispcFilterBilinearRgb32Float, NULL, NULL},  // TSNC_PREFILTER_BILINEAR
    {NULL, NULL, NULL, NULL, ispcFilterTriangleRgb8, ispcFilterTriangleRgb32Float, NULL, NULL},  // TSNC_PREFILTER_TRIANGLE
    {NULL, NULL, NULL, NULL, ispcFilterGaussianRgb8, ispcFilterGaussianRgb32Float, NULL, NULL},  // TSNC_PREFILTER_GAUSSIAN
    {NULL, NULL, NULL, NULL, ispcFilterLanczos2Rgb8, ispcFilterLanczos2Rgb32Float, NULL, NULL},  // TSNC_PREFILTER_LANCZOS2
    {NULL, NULL, NULL, NULL, ispcFilterLanczos3Rgb8, ispcFilterLanczos3Rgb32Float, NULL, NULL},  // TSNC_PREFILTER_LANCZOS3
    {NULL, NULL, NULL, NULL, ispcFilterKaiserRgb8, ispcFilterKaiserRgb32Float, NULL, NULL},      // TSNC_PREFILTER_KAISER
    {NULL, NULL, NULL, NULL, ispcFilterToksvigRgb8, ispcFilterToksvigRgb32Float, NULL, NULL},    // TSNC_PREFILTER_TOKSVIG
    {NULL, NULL, NULL, NULL, ispcFilterBicubicRgb8, ispcFilterBicubicRgb32Float, NULL, NULL},    // TSNC_PREFILTER_BICUBIC
    {NULL, NULL, NULL, NULL, ispcFilterSharpenRgb8, ispcFilterSharpenRgb32Float, NULL, NULL},    // TSNC_PREFILTER_SHARPEN
};

#else

#    define KAISER_BETA       6.0f
#    define KAISER_HALF_WIDTH 3

static inline float besselI0(float x)
{
    // Polynomial approximation — accurate enough for Kaiser window generation
    const float xHalf = x * 0.5f;
    float       sum   = 1.0f;
    float       term  = 1.0f;

    for (uint32_t k = 1U; k <= 10U; ++k)
    {
        term *= (xHalf / (float)k);
        sum += term * term;
    }

    return sum;
}

static inline float kaiserWindow(float t, float beta)
{
    const float x = 1.0f - (t * t);
    return (x > 0.0f) ? besselI0(beta * sqrtf(x)) / besselI0(beta) : 0.0f;
}

// Triangle filter weight function: tent/linear falloff
// weight = max(0, 1 - |d|) over the support [-1, 1]
static inline float triangleWeight(const float d)
{
    const float absd = fabsf(d);
    return (absd < 1.0f) ? (1.0f - absd) : 0.0f;
}

static inline void getBicubicWeights(float f, float w[4], float tc[4])
{
    const float f2 = f * f;
    const float f3 = f2 * f;

    // Catmull-Rom basis weights
    w[0] = -0.5f * f3 + f2 - 0.5f * f;
    w[1] = 1.5f * f3 - 2.5f * f2 + 1.0f;
    w[2] = -1.5f * f3 + 2.0f * f2 + 0.5f * f;
    w[3] = 0.5f * f3 - 0.5f * f2;

    // Merge adjacent weights to collapse 4 taps down to 2 bilinear taps per axis
    const float w01 = w[0] + w[1];
    const float w23 = w[2] + w[3];

    tc[0] = -1.0f + w[1] / w01;  // offset for first  bilinear tap
    tc[1] = 1.0f + w[3] / w23;   // offset for second bilinear tap
    tc[2] = w01;                 // combined weight   first  tap
    tc[3] = w23;                 // combined weight   second tap
}

static inline float sincf(float x)
{
    if (x == 0.0f)
        return 1.0f;
    const float px = TSNC_PI * x;
    return sinf(px) / px;
}

static inline float lanczos2Weight(float x)
{
    if (x < -2.0f || x > 2.0f)
        return 0.0f;
    return sincf(x) * sincf(x * 0.5f);
}

static inline float lanczos3Weight(float x)
{
    if (x < -3.0f || x > 3.0f)
        return 0.0f;
    return sincf(x) * sincf(x / 3.0f);
}

// prototypes for the filter functions so we can build the dispatch table.
static void filterPointRgb8(const DataSource* source, DataSource* destination);
static void filterPointRgb32Float(const DataSource* source, DataSource* destination);
static void filterBilinearRgb8(const DataSource* source, DataSource* destination);
static void filterBilinearRgb32Float(const DataSource* source, DataSource* destination);
static void filterTriangleRgb8(const DataSource* source, DataSource* destination);
static void filterTriangleRgb32Float(const DataSource* source, DataSource* destination);
static void filterGaussianRgb8(const DataSource* source, DataSource* destination);
static void filterGaussianRgb32Float(const DataSource* source, DataSource* destination);
static void filterLanczos2Rgb8(const DataSource* source, DataSource* destination);
static void filterLanczos2Rgb32Float(const DataSource* source, DataSource* destination);
static void filterLanczos3Rgb8(const DataSource* source, DataSource* destination);
static void filterLanczos3Rgb32Float(const DataSource* source, DataSource* destination);
static void filterKaiserRgb8(const DataSource* source, DataSource* destination);
static void filterKaiserRgb32Float(const DataSource* source, DataSource* destination);
static void filterToksvigRgb8(const DataSource* source, DataSource* destination);
static void filterToksvigRgb32Float(const DataSource* source, DataSource* destination);
static void filterBicubicRgb8(const DataSource* source, DataSource* destination);
static void filterBicubicRgb32Float(const DataSource* source, DataSource* destination);
static void filterSharpenRgb8(const DataSource* source, DataSource* destination);
static void filterSharpenRgb32Float(const DataSource* source, DataSource* destination);

// Table of filters indexed by TsncPrefilterType, TsncPixelFormat
static FilterFunction s_filterFunctionTable[TSNC_PREFILTER_COUNT][TSNC_PIXEL_FORMAT_COUNT] = {

    {NULL, NULL, NULL, NULL, filterPointRgb8, filterPointRgb32Float, NULL, NULL},        // TSNC_PREFILTER_POINT
    {NULL, NULL, NULL, NULL, filterBilinearRgb8, filterBilinearRgb32Float, NULL, NULL},  // TSNC_PREFILTER_BILINEAR
    {NULL, NULL, NULL, NULL, filterTriangleRgb8, filterTriangleRgb32Float, NULL, NULL},  // TSNC_PREFILTER_TRIANGLE
    {NULL, NULL, NULL, NULL, filterGaussianRgb8, filterGaussianRgb32Float, NULL, NULL},  // TSNC_PREFILTER_GAUSSIAN
    {NULL, NULL, NULL, NULL, filterLanczos2Rgb8, filterLanczos2Rgb32Float, NULL, NULL},  // TSNC_PREFILTER_LANCZOS2
    {NULL, NULL, NULL, NULL, filterLanczos3Rgb8, filterLanczos3Rgb32Float, NULL, NULL},  // TSNC_PREFILTER_LANCZOS3
    {NULL, NULL, NULL, NULL, filterKaiserRgb8, filterKaiserRgb32Float, NULL, NULL},      // TSNC_PREFILTER_KAISER
    {NULL, NULL, NULL, NULL, filterToksvigRgb8, filterToksvigRgb32Float, NULL, NULL},    // TSNC_PREFILTER_TOKSVIG
    {NULL, NULL, NULL, NULL, filterBicubicRgb8, filterBicubicRgb32Float, NULL, NULL},    // TSNC_PREFILTER_BICUBIC
    {NULL, NULL, NULL, NULL, filterSharpenRgb8, filterSharpenRgb32Float, NULL, NULL},    // TSNC_PREFILTER_SHARPEN
};

// Perform a point filter on 8bit per element RGB image.
static void filterPointRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
            const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);
            const uint8_t* sample  = (uint8_t*)source->data + ((((size_t)sampleY * source->width) + sampleX) * 3U);

            uint8_t* currentDataAddress = (uint8_t*)destination->data + ((((size_t)currentY * destination->width) + currentX) * 3U);

            currentDataAddress[0] = sample[0];
            currentDataAddress[1] = sample[1];
            currentDataAddress[2] = sample[2];
        }
    }
}

// Perform a point filter on 32bit per element RGB image.
static void filterPointRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
            const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);
            const float*   sample  = (float*)source->data + ((((size_t)sampleY * source->width) + sampleX) * 3U);

            float* currentDataAddress = (float*)destination->data + ((((size_t)currentY * destination->width) + currentX) * 3U);

            currentDataAddress[0] = sample[0];
            currentDataAddress[1] = sample[1];
            currentDataAddress[2] = sample[2];
        }
    }
}

// Perform a box filter on 8bit per element RGB image.
static void filterBilinearRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const float sourceX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float sourceY = ((float)currentY + 0.5f) * scaleY - 0.5f;
            uint32_t    x0      = (int32_t)floorf(sourceX);
            uint32_t    y0      = (int32_t)floorf(sourceY);
            uint32_t    x1      = x0 + 1;
            uint32_t    y1      = y0 + 1;
            x0                  = TSNC_CLAMP(x0, 0, source->width - 1);
            x1                  = TSNC_CLAMP(x1, 0, source->width - 1);
            y0                  = TSNC_CLAMP(y0, 0, source->height - 1);
            y1                  = TSNC_CLAMP(y1, 0, source->height - 1);
            const float fracX   = sourceX - floorf(sourceX);
            const float fracY   = sourceY - floorf(sourceY);

            const uint8_t* sample0 = (const uint8_t*)source->data + ((((size_t)y0 * source->width) + x0) * 3U);
            const uint8_t* sample1 = (const uint8_t*)source->data + ((((size_t)y0 * source->width) + x1) * 3U);
            const uint8_t* sample2 = (const uint8_t*)source->data + ((((size_t)y1 * source->width) + x0) * 3U);
            const uint8_t* sample3 = (const uint8_t*)source->data + ((((size_t)y1 * source->width) + x1) * 3U);

            const float weight00 = (1.0f - fracX) * (1.0f - fracY);
            const float weight10 = fracX * (1.0f - fracY);
            const float weight01 = (1.0f - fracX) * fracY;
            const float weight11 = fracX * fracY;

            uint8_t* currentDataAddress = (uint8_t*)destination->data + ((((size_t)currentY * destination->width) + currentX) * 3U);

            for (uint32_t channel = 0; channel < 3U; ++channel)
            {
                const float value           = ((float)sample0[channel] * weight00) + ((float)sample1[channel] * weight10) + ((float)sample2[channel] * weight01) + ((float)sample3[channel] * weight11);
                currentDataAddress[channel] = (uint8_t)(value + 0.5f);
            }
        }
    }
}

// Perform a box filter on 32bit float image.
static void filterBilinearRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const float sourceX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float sourceY = ((float)currentY + 0.5f) * scaleY - 0.5f;
            uint32_t    x0      = (int32_t)floorf(sourceX);
            uint32_t    y0      = (int32_t)floorf(sourceY);
            uint32_t    x1      = x0 + 1;
            uint32_t    y1      = y0 + 1;
            x0                  = TSNC_CLAMP(x0, 0, source->width - 1);
            x1                  = TSNC_CLAMP(x1, 0, source->width - 1);
            y0                  = TSNC_CLAMP(y0, 0, source->height - 1);
            y1                  = TSNC_CLAMP(y1, 0, source->height - 1);
            const float fracX   = sourceX - floorf(sourceX);
            const float fracY   = sourceY - floorf(sourceY);

            const uint8_t* sample0 = (const uint8_t*)source->data + ((((size_t)y0 * source->width) + x0) * 3U);
            const uint8_t* sample1 = (const uint8_t*)source->data + ((((size_t)y0 * source->width) + x1) * 3U);
            const uint8_t* sample2 = (const uint8_t*)source->data + ((((size_t)y1 * source->width) + x0) * 3U);
            const uint8_t* sample3 = (const uint8_t*)source->data + ((((size_t)y1 * source->width) + x1) * 3U);

            const float weight00 = (1.0f - fracX) * (1.0f - fracY);
            const float weight10 = fracX * (1.0f - fracY);
            const float weight01 = (1.0f - fracX) * fracY;
            const float weight11 = fracX * fracY;

            float* currentDataAddress = (float*)destination->data + ((((size_t)currentY * destination->width) + currentX) * 3U);

            for (uint32_t channel = 0; channel < 3U; ++channel)
            {
                const float value           = ((float)sample0[channel] * weight00) + ((float)sample1[channel] * weight10) + ((float)sample2[channel] * weight01) + ((float)sample3[channel] * weight11);
                currentDataAddress[channel] = (value + 0.5f);
            }
        }
    }
}

// calculate triangle filter for RGB8
static void filterTriangleRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    // Radius is the filter support in source space.
    // When downscaling (scale > 1), we widen the filter to cover the footprint.
    // When upscaling (scale <= 1), the support is 1 source pixel in each direction.
    const float radiusX = TSNC_MAX(1.0f, scaleX);
    const float radiusY = TSNC_MAX(1.0f, scaleY);

    const int32_t iRadiusX = (int32_t)ceilf(radiusX);
    const int32_t iRadiusY = (int32_t)ceilf(radiusY);

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const float centerX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float centerY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t centerXi = (int32_t)floorf(centerX + 0.5f);
            const int32_t centerYi = (int32_t)floorf(centerY + 0.5f);

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            for (int32_t offsetY = -iRadiusY; offsetY <= iRadiusY; ++offsetY)
            {
                const int32_t sampleY = TSNC_CLAMP(centerYi + offsetY, 0, (int32_t)source->height - 1);

                // Normalise the offset into the [-1, 1] triangle kernel space
                const float weightY = triangleWeight((float)offsetY / radiusY);

                for (int32_t offsetX = -iRadiusX; offsetX <= iRadiusX; ++offsetX)
                {
                    const int32_t sampleX = TSNC_CLAMP(centerXi + offsetX, 0, (int32_t)source->width - 1);

                    const float weightX = triangleWeight((float)offsetX / radiusX);

                    const float weight = weightX * weightY;

                    const uint8_t* sample = (const uint8_t*)source->data + ((((size_t)sampleY * source->width) + (size_t)sampleX) * 3U);

                    redSum += (float)sample[0] * weight;
                    greenSum += (float)sample[1] * weight;
                    blueSum += (float)sample[2] * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum     = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;
            uint8_t*    destinationPixel = (uint8_t*)destination->data + ((((size_t)currentY * destination->width) + (size_t)currentX) * 3U);

            destinationPixel[0] = (uint8_t)(redSum * invWeightSum + 0.5f);
            destinationPixel[1] = (uint8_t)(greenSum * invWeightSum + 0.5f);
            destinationPixel[2] = (uint8_t)(blueSum * invWeightSum + 0.5f);
        }
    }
}

// calculate triangle filter for RGB32F
static void filterTriangleRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    const float radiusX = TSNC_MAX(1.0f, scaleX);
    const float radiusY = TSNC_MAX(1.0f, scaleY);

    const int32_t iRadiusX = (int32_t)ceilf(radiusX);
    const int32_t iRadiusY = (int32_t)ceilf(radiusY);

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const float centerX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float centerY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t centerXi = (int32_t)floorf(centerX + 0.5f);
            const int32_t centerYi = (int32_t)floorf(centerY + 0.5f);

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            for (int32_t offsetY = -iRadiusY; offsetY <= iRadiusY; ++offsetY)
            {
                const int32_t sampleY = TSNC_CLAMP(centerYi + offsetY, 0, (int32_t)source->height - 1);

                const float weightY = triangleWeight((float)offsetY / radiusY);

                for (int32_t offsetX = -iRadiusX; offsetX <= iRadiusX; ++offsetX)
                {
                    const int32_t sampleX = TSNC_CLAMP(centerXi + offsetX, 0, (int32_t)source->width - 1);

                    const float weightX = triangleWeight((float)offsetX / radiusX);

                    const float weight = weightX * weightY;

                    const float* sample = (const float*)source->data + ((((size_t)sampleY * source->width) + (size_t)sampleX) * 3U);

                    redSum += sample[0] * weight;
                    greenSum += sample[1] * weight;
                    blueSum += sample[2] * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum     = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;
            float*      destinationPixel = (float*)destination->data + ((((size_t)currentY * destination->width) + (size_t)currentX) * 3U);

            destinationPixel[0] = redSum * invWeightSum;
            destinationPixel[1] = greenSum * invWeightSum;
            destinationPixel[2] = blueSum * invWeightSum;
        }
    }
}

// calculate gaussian filter for RGB8
static void filterGaussianRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float   scaleX     = (float)source->width / (float)destination->width;
    const float   scaleY     = (float)source->height / (float)destination->height;
    const float   sigmaX     = TSNC_MAX(0.5f, scaleX * 0.28867513459f);
    const float   sigmaY     = TSNC_MAX(0.5f, scaleY * 0.28867513459f);
    const int32_t radiusX    = (int32_t)ceilf(3.0f * sigmaX);
    const int32_t radiusY    = (int32_t)ceilf(3.0f * sigmaY);
    const float   invSigma2X = 1.0f / (2.0f * sigmaX * sigmaX);
    const float   invSigma2Y = 1.0f / (2.0f * sigmaY * sigmaY);

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const float centerX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float centerY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            const int32_t centerXi = (int32_t)floorf(centerX + 0.5f);
            const int32_t centerYi = (int32_t)floorf(centerY + 0.5f);

            for (int32_t offsetY = -radiusY; offsetY <= radiusY; ++offsetY)
            {
                const int32_t sampleY = TSNC_CLAMP(centerYi + offsetY, 0, (int32_t)source->height - 1);

                const float dy      = (float)offsetY;
                const float weightY = expf(-(dy * dy) * invSigma2Y);

                for (int32_t offsetX = -radiusX; offsetX <= radiusX; ++offsetX)
                {
                    const int32_t sampleX = TSNC_CLAMP(centerXi + offsetX, 0, (int32_t)source->width - 1);

                    const float dx      = (float)offsetX;
                    const float weightX = expf(-(dx * dx) * invSigma2X);

                    const float weight = weightX * weightY;

                    const uint8_t* sample = (const uint8_t*)source->data + ((((size_t)sampleY * source->width) + (size_t)sampleX) * 3U);

                    redSum += (float)sample[0] * weight;
                    greenSum += (float)sample[1] * weight;
                    blueSum += (float)sample[2] * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum     = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;
            uint8_t*    destinationPixel = (uint8_t*)destination->data + ((((size_t)currentY * destination->width) + (size_t)currentX) * 3U);

            destinationPixel[0] = (uint8_t)(redSum * invWeightSum + 0.5f);
            destinationPixel[1] = (uint8_t)(greenSum * invWeightSum + 0.5f);
            destinationPixel[2] = (uint8_t)(blueSum * invWeightSum + 0.5f);
        }
    }
}

// calculate gaussian filter for RGB32
static void filterGaussianRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float   scaleX     = (float)source->width / (float)destination->width;
    const float   scaleY     = (float)source->height / (float)destination->height;
    const float   sigmaX     = TSNC_MAX(0.5f, scaleX * 0.28867513459f);
    const float   sigmaY     = TSNC_MAX(0.5f, scaleY * 0.28867513459f);
    const int32_t radiusX    = (int32_t)ceilf(3.0f * sigmaX);
    const int32_t radiusY    = (int32_t)ceilf(3.0f * sigmaY);
    const float   invSigma2X = 1.0f / (2.0f * sigmaX * sigmaX);
    const float   invSigma2Y = 1.0f / (2.0f * sigmaY * sigmaY);

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const float centerX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float centerY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            const int32_t centerXi = (int32_t)floorf(centerX + 0.5f);
            const int32_t centerYi = (int32_t)floorf(centerY + 0.5f);

            for (int32_t offsetY = -radiusY; offsetY <= radiusY; ++offsetY)
            {
                const int32_t sampleY = TSNC_CLAMP(centerYi + offsetY, 0, (int32_t)source->height - 1);

                const float dy      = (float)offsetY;
                const float weightY = expf(-(dy * dy) * invSigma2Y);

                for (int32_t offsetX = -radiusX; offsetX <= radiusX; ++offsetX)
                {
                    const int32_t sampleX = TSNC_CLAMP(centerXi + offsetX, 0, (int32_t)source->width - 1);

                    const float dx      = (float)offsetX;
                    const float weightX = expf(-(dx * dx) * invSigma2X);

                    const float weight = weightX * weightY;

                    const float* sample = (const float*)source->data + ((((size_t)sampleY * source->width) + (size_t)sampleX) * 3U);

                    redSum += sample[0] * weight;
                    greenSum += sample[1] * weight;
                    blueSum += sample[2] * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum     = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;
            float*      destinationPixel = (float*)destination->data + ((((size_t)currentY * destination->width) + (size_t)currentX) * 3U);

            destinationPixel[0] = redSum * invWeightSum;
            destinationPixel[1] = greenSum * invWeightSum;
            destinationPixel[2] = blueSum * invWeightSum;
        }
    }
}

static void filterLanczos2Rgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Centre of this destination pixel in source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t originX = (int32_t)floorf(srcX);
            const int32_t originY = (int32_t)floorf(srcY);

            // Fractional offset from the origin texel
            const float fx = srcX - (float)originX;
            const float fy = srcY - (float)originY;

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // 4x4 kernel footprint — Lanczos2 has a 2-texel radius per axis
            for (int32_t ky = -1; ky <= 2; ++ky)
            {
                const float wy = lanczos2Weight((float)ky - fy);

                const uint32_t tapY = TSNC_MIN((uint32_t)TSNC_MAX(originY + ky, 0), source->height - 1U);

                for (int32_t kx = -1; kx <= 2; ++kx)
                {
                    const float wx = lanczos2Weight((float)kx - fx);

                    const uint32_t tapX = TSNC_MIN((uint32_t)TSNC_MAX(originX + kx, 0), source->width - 1U);

                    const uint8_t* tap = (const uint8_t*)source->data + (((size_t)tapY * source->width) + tapX) * 3U;

                    // Separable 2D weight is the product of the two 1D weights
                    const float w = wx * wy;

                    accumR += (float)tap[0] * w;
                    accumG += (float)tap[1] * w;
                    accumB += (float)tap[2] * w;
                    accumW += w;
                }
            }

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            uint8_t* currentDataAddress = (uint8_t*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // Lanczos can overshoot [0, 255] so clamp before writing
            currentDataAddress[0] = (uint8_t)TSNC_CLAMP((int32_t)(accumR * invW + 0.5f), 0, 255);
            currentDataAddress[1] = (uint8_t)TSNC_CLAMP((int32_t)(accumG * invW + 0.5f), 0, 255);
            currentDataAddress[2] = (uint8_t)TSNC_CLAMP((int32_t)(accumB * invW + 0.5f), 0, 255);
        }
    }
}

static void filterLanczos2Rgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Centre of this destination pixel in source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t originX = (int32_t)floorf(srcX);
            const int32_t originY = (int32_t)floorf(srcY);

            // Fractional offset from the origin texel
            const float fx = srcX - (float)originX;
            const float fy = srcY - (float)originY;

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // 4x4 kernel footprint — Lanczos2 has a 2-texel radius per axis
            for (int32_t ky = -1; ky <= 2; ++ky)
            {
                const float wy = lanczos2Weight((float)ky - fy);

                const uint32_t tapY = TSNC_MIN((uint32_t)TSNC_MAX(originY + ky, 0), source->height - 1U);

                for (int32_t kx = -1; kx <= 2; ++kx)
                {
                    const float wx = lanczos2Weight((float)kx - fx);

                    const uint32_t tapX = TSNC_MIN((uint32_t)TSNC_MAX(originX + kx, 0), source->width - 1U);

                    const float* tap = (const float*)source->data + (((size_t)tapY * source->width) + tapX) * 3U;

                    // Separable 2D weight is the product of the two 1D weights
                    const float w = wx * wy;

                    accumR += tap[0] * w;
                    accumG += tap[1] * w;
                    accumB += tap[2] * w;
                    accumW += w;
                }
            }

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            float* currentDataAddress = (float*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // No clamp or round needed — float32 holds the full filtered range
            currentDataAddress[0] = accumR * invW;
            currentDataAddress[1] = accumG * invW;
            currentDataAddress[2] = accumB * invW;
        }
    }
}

static void filterLanczos3Rgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Centre of this destination pixel in source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t originX = (int32_t)floorf(srcX);
            const int32_t originY = (int32_t)floorf(srcY);

            // Fractional offset from the origin texel
            const float fx = srcX - (float)originX;
            const float fy = srcY - (float)originY;

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // 6x6 kernel footprint — Lanczos3 has a 3-texel radius per axis
            for (int32_t ky = -2; ky <= 3; ++ky)
            {
                const float wy = lanczos3Weight((float)ky - fy);

                const uint32_t tapY = TSNC_MIN((uint32_t)TSNC_MAX(originY + ky, 0), source->height - 1U);

                for (int32_t kx = -2; kx <= 3; ++kx)
                {
                    const float wx = lanczos3Weight((float)kx - fx);

                    const uint32_t tapX = TSNC_MIN((uint32_t)TSNC_MAX(originX + kx, 0), source->width - 1U);

                    const uint8_t* tap = (const uint8_t*)source->data + (((size_t)tapY * source->width) + tapX) * 3U;

                    // Separable 2D weight is the product of the two 1D weights
                    const float w = wx * wy;

                    accumR += (float)tap[0] * w;
                    accumG += (float)tap[1] * w;
                    accumB += (float)tap[2] * w;
                    accumW += w;
                }
            }

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            uint8_t* currentDataAddress = (uint8_t*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // Lanczos can overshoot [0, 255] so clamp before writing
            currentDataAddress[0] = (uint8_t)TSNC_CLAMP((int32_t)(accumR * invW + 0.5f), 0, 255);
            currentDataAddress[1] = (uint8_t)TSNC_CLAMP((int32_t)(accumG * invW + 0.5f), 0, 255);
            currentDataAddress[2] = (uint8_t)TSNC_CLAMP((int32_t)(accumB * invW + 0.5f), 0, 255);
        }
    }
}

static void filterLanczos3Rgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Centre of this destination pixel in source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t originX = (int32_t)floorf(srcX);
            const int32_t originY = (int32_t)floorf(srcY);

            // Fractional offset from the origin texel
            const float fx = srcX - (float)originX;
            const float fy = srcY - (float)originY;

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // 6x6 kernel footprint — Lanczos3 has a 3-texel radius per axis
            for (int32_t ky = -2; ky <= 3; ++ky)
            {
                const float wy = lanczos3Weight((float)ky - fy);

                const uint32_t tapY = TSNC_MIN((uint32_t)TSNC_MAX(originY + ky, 0), source->height - 1U);

                for (int32_t kx = -2; kx <= 3; ++kx)
                {
                    const float wx = lanczos3Weight((float)kx - fx);

                    const uint32_t tapX = TSNC_MIN((uint32_t)TSNC_MAX(originX + kx, 0), source->width - 1U);

                    const float* tap = (const float*)source->data + (((size_t)tapY * source->width) + tapX) * 3U;

                    // Separable 2D weight is the product of the two 1D weights
                    const float w = wx * wy;

                    accumR += tap[0] * w;
                    accumG += tap[1] * w;
                    accumB += tap[2] * w;
                    accumW += w;
                }
            }

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            float* currentDataAddress = (float*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // No clamp or round needed — float32 holds the full filtered range
            currentDataAddress[0] = accumR * invW;
            currentDataAddress[1] = accumG * invW;
            currentDataAddress[2] = accumB * invW;
        }
    }
}

static void filterKaiserRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Centre of this destination pixel in source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t originX = (int32_t)floorf(srcX);
            const int32_t originY = (int32_t)floorf(srcY);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            for (int32_t ky = -KAISER_HALF_WIDTH; ky <= KAISER_HALF_WIDTH; ++ky)
            {
                // Normalised Y distance from the kernel centre to this tap
                const float ty = (float)ky / (float)KAISER_HALF_WIDTH;
                const float wy = kaiserWindow(ty, KAISER_BETA);

                const uint32_t tapY = TSNC_MIN((uint32_t)TSNC_MAX(originY + ky, 0), source->height - 1U);

                for (int32_t kx = -KAISER_HALF_WIDTH; kx <= KAISER_HALF_WIDTH; ++kx)
                {
                    // Normalised X distance from the kernel centre to this tap
                    const float tx = (float)kx / (float)KAISER_HALF_WIDTH;
                    const float wx = kaiserWindow(tx, KAISER_BETA);

                    const uint32_t tapX = TSNC_MIN((uint32_t)TSNC_MAX(originX + kx, 0), source->width - 1U);

                    const uint8_t* tap = (const uint8_t*)source->data + (((size_t)tapY * source->width) + tapX) * 3U;

                    // Separable 2D weight is the product of the two 1D weights
                    const float w = wx * wy;

                    accumR += (float)tap[0] * w;
                    accumG += (float)tap[1] * w;
                    accumB += (float)tap[2] * w;
                    accumW += w;
                }
            }

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            uint8_t* currentDataAddress = (uint8_t*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            currentDataAddress[0] = (uint8_t)TSNC_CLAMP((int32_t)(accumR * invW + 0.5f), 0, 255);
            currentDataAddress[1] = (uint8_t)TSNC_CLAMP((int32_t)(accumG * invW + 0.5f), 0, 255);
            currentDataAddress[2] = (uint8_t)TSNC_CLAMP((int32_t)(accumB * invW + 0.5f), 0, 255);
        }
    }
}

static void filterKaiserRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Centre of this destination pixel in source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const int32_t originX = (int32_t)floorf(srcX);
            const int32_t originY = (int32_t)floorf(srcY);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            for (int32_t ky = -KAISER_HALF_WIDTH; ky <= KAISER_HALF_WIDTH; ++ky)
            {
                // Normalised Y distance from the kernel centre to this tap
                const float ty = (float)ky / (float)KAISER_HALF_WIDTH;
                const float wy = kaiserWindow(ty, KAISER_BETA);

                const uint32_t tapY = TSNC_MIN((uint32_t)TSNC_MAX(originY + ky, 0), source->height - 1U);

                for (int32_t kx = -KAISER_HALF_WIDTH; kx <= KAISER_HALF_WIDTH; ++kx)
                {
                    // Normalised X distance from the kernel centre to this tap
                    const float tx = (float)kx / (float)KAISER_HALF_WIDTH;
                    const float wx = kaiserWindow(tx, KAISER_BETA);

                    const uint32_t tapX = TSNC_MIN((uint32_t)TSNC_MAX(originX + kx, 0), source->width - 1U);

                    const float* tap = (const float*)source->data + (((size_t)tapY * source->width) + tapX) * 3U;

                    // Separable 2D weight is the product of the two 1D weights
                    const float w = wx * wy;

                    accumR += tap[0] * w;
                    accumG += tap[1] * w;
                    accumB += tap[2] * w;
                    accumW += w;
                }
            }

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            float* currentDataAddress = (float*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // No clamp or round needed — float32 holds the full filtered range
            currentDataAddress[0] = accumR * invW;
            currentDataAddress[1] = accumG * invW;
            currentDataAddress[2] = accumB * invW;
        }
    }
}

static void filterToksvigRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
            const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);

            // Clamp the 2x2 block of source texels to the border
            const uint32_t sampleXEast  = (sampleX < source->width - 1U) ? sampleX + 1U : source->width - 1U;
            const uint32_t sampleYSouth = (sampleY < source->height - 1U) ? sampleY + 1U : source->height - 1U;

            // Fetch the 4 source texels of the 2x2 footprint
            const uint8_t* s00 = (const uint8_t*)source->data + (((size_t)sampleY * source->width) + sampleX) * 3U;
            const uint8_t* s10 = (const uint8_t*)source->data + (((size_t)sampleY * source->width) + sampleXEast) * 3U;
            const uint8_t* s01 = (const uint8_t*)source->data + (((size_t)sampleYSouth * source->width) + sampleX) * 3U;
            const uint8_t* s11 = (const uint8_t*)source->data + (((size_t)sampleYSouth * source->width) + sampleXEast) * 3U;

            // Unpack RGB8 normals from [0, 255] to [-1, 1]
            const float nx0 = ((float)s00[0] / 127.5f) - 1.0f;
            const float ny0 = ((float)s00[1] / 127.5f) - 1.0f;
            const float nz0 = ((float)s00[2] / 127.5f) - 1.0f;

            const float nx1 = ((float)s10[0] / 127.5f) - 1.0f;
            const float ny1 = ((float)s10[1] / 127.5f) - 1.0f;
            const float nz1 = ((float)s10[2] / 127.5f) - 1.0f;

            const float nx2 = ((float)s01[0] / 127.5f) - 1.0f;
            const float ny2 = ((float)s01[1] / 127.5f) - 1.0f;
            const float nz2 = ((float)s01[2] / 127.5f) - 1.0f;

            const float nx3 = ((float)s11[0] / 127.5f) - 1.0f;
            const float ny3 = ((float)s11[1] / 127.5f) - 1.0f;
            const float nz3 = ((float)s11[2] / 127.5f) - 1.0f;

            // Average the 4 normals — the length of this vector will be < 1
            // if the normals in the block diverge from each other
            const float avgX = (nx0 + nx1 + nx2 + nx3) * 0.25f;
            const float avgY = (ny0 + ny1 + ny2 + ny3) * 0.25f;
            const float avgZ = (nz0 + nz1 + nz2 + nz3) * 0.25f;

            // Length of the average normal — the Toksvig "r" term.
            // r == 1.0 means all normals were identical (no smoothing needed).
            // r ~~ 0.0 means the normals were wildly divergent (very rough surface).
            const float r = sqrtf(avgX * avgX + avgY * avgY + avgZ * avgZ);

            // Renormalise the averaged normal so it can be stored as a unit vector
            const float invR  = (r > 0.0001f) ? (1.0f / r) : 0.0f;
            const float normX = avgX * invR;
            const float normY = avgY * invR;
            const float normZ = avgZ * invR;

            // Toksvig factor — scales down the stored shininess to account for
            // the variance in the normal block. Derived from the original paper:
            //   f = r / (r + shininess * (1 - r))
            // We store r itself here so the shader can apply shininess at runtime,
            // which is the most flexible form for a general-purpose mip filter.
            // Clamp r to [0, 1] to guard against any floating point error.
            const float toksvigR = TSNC_CLAMP(r, 0.0f, 1.0f);

            uint8_t* currentDataAddress = (uint8_t*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // Pack the renormalised normal back into [0, 255]
            currentDataAddress[0] = (uint8_t)TSNC_CLAMP((int32_t)((normX + 1.0f) * 127.5f + 0.5f), 0, 255);
            currentDataAddress[1] = (uint8_t)TSNC_CLAMP((int32_t)((normY + 1.0f) * 127.5f + 0.5f), 0, 255);
            currentDataAddress[2] = (uint8_t)TSNC_CLAMP((int32_t)((normZ + 1.0f) * 127.5f + 0.5f), 0, 255);
        }
    }
}

static void filterToksvigRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
            const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);

            // Clamp the 2x2 block of source texels to the border
            const uint32_t sampleXEast  = (sampleX < source->width - 1U) ? sampleX + 1U : source->width - 1U;
            const uint32_t sampleYSouth = (sampleY < source->height - 1U) ? sampleY + 1U : source->height - 1U;

            // Fetch the 4 source texels of the 2x2 footprint
            const float* s00 = (const float*)source->data + (((size_t)sampleY * source->width) + sampleX) * 3U;
            const float* s10 = (const float*)source->data + (((size_t)sampleY * source->width) + sampleXEast) * 3U;
            const float* s01 = (const float*)source->data + (((size_t)sampleYSouth * source->width) + sampleX) * 3U;
            const float* s11 = (const float*)source->data + (((size_t)sampleYSouth * source->width) + sampleXEast) * 3U;

            // Average the 4 normals — the length of this vector will be < 1
            // if the normals in the block diverge from each other
            const float avgX = (s00[0] + s10[0] + s01[0] + s11[0]) * 0.25f;
            const float avgY = (s00[1] + s10[1] + s01[1] + s11[1]) * 0.25f;
            const float avgZ = (s00[2] + s10[2] + s01[2] + s11[2]) * 0.25f;

            // Length of the average normal — the Toksvig "r" term.
            // r == 1.0 means all normals were identical (no smoothing needed).
            // r ~~ 0.0 means the normals were wildly divergent (very rough surface).
            const float r = sqrtf(avgX * avgX + avgY * avgY + avgZ * avgZ);

            // Renormalise the averaged normal so it can be stored as a unit vector
            const float invR = (r > 0.0001f) ? (1.0f / r) : 0.0f;

            float* currentDataAddress = (float*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // Write the renormalised normal — no pack/clamp needed for float32
            currentDataAddress[0] = avgX * invR;
            currentDataAddress[1] = avgY * invR;
            currentDataAddress[2] = avgZ * invR;
        }
    }
}

static void filterBicubicRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Map destination pixel centre into source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const float floorX = floorf(srcX);
            const float floorY = floorf(srcY);

            // Catmull-Rom weights and collapsed bilinear tap offsets per axis
            float wx[4], tcx[4];
            float wy[4], tcy[4];
            getBicubicWeights(srcX - floorX, wx, tcx);
            getBicubicWeights(srcY - floorY, wy, tcy);

            // tcx/tcy layout:
            //   [0],[1] = sub-texel offsets  for the 2 bilinear taps on this axis
            //   [2],[3] = combined weight for the 2 bilinear taps on this axis

            // Resolve the 2 bilinear tap coordinates along X (clamped to border)
            const uint32_t tapX0 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorX + tcx[0] + 0.5f), 0), source->width - 1U);
            const uint32_t tapX1 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorX + tcx[1] + 0.5f), 0), source->width - 1U);

            // Resolve the 2 bilinear tap coordinates along Y (clamped to border)
            const uint32_t tapY0 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorY + tcy[0] + 0.5f), 0), source->height - 1U);
            const uint32_t tapY1 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorY + tcy[1] + 0.5f), 0), source->height - 1U);

            // Fetch the 4 source texels at the 2x2 bilinear tap grid
            const uint8_t* r0c0 = (const uint8_t*)source->data + (((size_t)tapY0 * source->width) + tapX0) * 3U;
            const uint8_t* r0c1 = (const uint8_t*)source->data + (((size_t)tapY0 * source->width) + tapX1) * 3U;
            const uint8_t* r1c0 = (const uint8_t*)source->data + (((size_t)tapY1 * source->width) + tapX0) * 3U;
            const uint8_t* r1c1 = (const uint8_t*)source->data + (((size_t)tapY1 * source->width) + tapX1) * 3U;

            uint8_t* currentDataAddress = (uint8_t*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // Blend the 2x2 grid using the combined cubic weights
            // Mirrors HLSL: (s0*tcx.z + s1*tcx.w)*tcy.z + (s2*tcx.z + s3*tcx.w)*tcy.w
            for (uint32_t ch = 0U; ch < 3U; ++ch)
            {
                const float row0    = (float)r0c0[ch] * tcx[2] + (float)r0c1[ch] * tcx[3];
                const float row1    = (float)r1c0[ch] * tcx[2] + (float)r1c1[ch] * tcx[3];
                const float blended = row0 * tcy[2] + row1 * tcy[3];

                // Catmull-Rom can overshoot [0, 255] so clamp before writing
                currentDataAddress[ch] = (uint8_t)TSNC_CLAMP((int32_t)(blended + 0.5f), 0, 255);
            }
        }
    }
}

static void filterBicubicRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            // Map destination pixel centre into source texel space
            const float srcX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float srcY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            const float floorX = floorf(srcX);
            const float floorY = floorf(srcY);

            // Catmull-Rom weights and collapsed bilinear tap offsets per axis
            float wx[4], tcx[4];
            float wy[4], tcy[4];
            getBicubicWeights(srcX - floorX, wx, tcx);
            getBicubicWeights(srcY - floorY, wy, tcy);

            // tcx/tcy layout:
            //   [0],[1] = sub-texel offsets  for the 2 bilinear taps on this axis
            //   [2],[3] = combined weight for the 2 bilinear taps on this axis

            // Resolve the 2 bilinear tap coordinates along X (clamped to border)
            const uint32_t tapX0 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorX + tcx[0] + 0.5f), 0), source->width - 1U);
            const uint32_t tapX1 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorX + tcx[1] + 0.5f), 0), source->width - 1U);

            // Resolve the 2 bilinear tap coordinates along Y (clamped to border)
            const uint32_t tapY0 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorY + tcy[0] + 0.5f), 0), source->height - 1U);
            const uint32_t tapY1 = TSNC_MIN((uint32_t)TSNC_MAX((int32_t)(floorY + tcy[1] + 0.5f), 0), source->height - 1U);

            // Fetch the 4 source texels at the 2x2 bilinear tap grid
            const float* r0c0 = (const float*)source->data + (((size_t)tapY0 * source->width) + tapX0) * 3U;
            const float* r0c1 = (const float*)source->data + (((size_t)tapY0 * source->width) + tapX1) * 3U;
            const float* r1c0 = (const float*)source->data + (((size_t)tapY1 * source->width) + tapX0) * 3U;
            const float* r1c1 = (const float*)source->data + (((size_t)tapY1 * source->width) + tapX1) * 3U;

            float* currentDataAddress = (float*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            // Blend the 2x2 grid using the combined cubic weights
            // Mirrors HLSL: (s0*tcx.z + s1*tcx.w)*tcy.z + (s2*tcx.z + s3*tcx.w)*tcy.w
            for (uint32_t ch = 0U; ch < 3U; ++ch)
            {
                const float row0 = r0c0[ch] * tcx[2] + r0c1[ch] * tcx[3];
                const float row1 = r1c0[ch] * tcx[2] + r1c1[ch] * tcx[3];

                // No clamp or round needed — float32 holds the full Catmull-Rom range
                currentDataAddress[ch] = row0 * tcy[2] + row1 * tcy[3];
            }
        }
    }
}

static void filterSharpenRgb8(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
            const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);

            const uint32_t sampleXWest  = (sampleX > 0U) ? sampleX - 1U : 0U;
            const uint32_t sampleXEast  = (sampleX < source->width - 1U) ? sampleX + 1U : source->width - 1U;
            const uint32_t sampleYNorth = (sampleY > 0U) ? sampleY - 1U : 0U;
            const uint32_t sampleYSouth = (sampleY < source->height - 1U) ? sampleY + 1U : source->height - 1U;

            const uint8_t* sampleCenter = (const uint8_t*)source->data + (((size_t)sampleY * source->width) + sampleX) * 3U;
            const uint8_t* sampleNorth  = (const uint8_t*)source->data + (((size_t)sampleYNorth * source->width) + sampleX) * 3U;
            const uint8_t* sampleSouth  = (const uint8_t*)source->data + (((size_t)sampleYSouth * source->width) + sampleX) * 3U;
            const uint8_t* sampleEast   = (const uint8_t*)source->data + (((size_t)sampleY * source->width) + sampleXEast) * 3U;
            const uint8_t* sampleWest   = (const uint8_t*)source->data + (((size_t)sampleY * source->width) + sampleXWest) * 3U;

            const float sharpenedR = ((float)sampleCenter[0] * 5.0f) - ((float)sampleNorth[0] + (float)sampleSouth[0] + (float)sampleEast[0] + (float)sampleWest[0]);
            const float sharpenedG = ((float)sampleCenter[1] * 5.0f) - ((float)sampleNorth[1] + (float)sampleSouth[1] + (float)sampleEast[1] + (float)sampleWest[1]);
            const float sharpenedB = ((float)sampleCenter[2] * 5.0f) - ((float)sampleNorth[2] + (float)sampleSouth[2] + (float)sampleEast[2] + (float)sampleWest[2]);

            uint8_t* currentDataAddress = (uint8_t*)destination->data + (((size_t)currentY * destination->width) + currentX) * 3U;

            currentDataAddress[0] = (uint8_t)TSNC_CLAMP((int32_t)(sharpenedR + 0.5f), 0, 255);
            currentDataAddress[1] = (uint8_t)TSNC_CLAMP((int32_t)(sharpenedG + 0.5f), 0, 255);
            currentDataAddress[2] = (uint8_t)TSNC_CLAMP((int32_t)(sharpenedB + 0.5f), 0, 255);
        }
    }
}

static void filterSharpenRgb32Float(const DataSource* source, DataSource* destination)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0U; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0U; currentX < destination->width; ++currentX)
        {
            const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
            const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);

            const uint32_t sampleXWest  = (sampleX > 0U) ? sampleX - 1U : 0U;
            const uint32_t sampleXEast  = (sampleX < source->width - 1U) ? sampleX + 1U : source->width - 1U;
            const uint32_t sampleYNorth = (sampleY > 0U) ? sampleY - 1U : 0U;
            const uint32_t sampleYSouth = (sampleY < source->height - 1U) ? sampleY + 1U : source->height - 1U;

            const float* sampleCenter = (float*)source->data + ((((size_t)sampleY * source->width) + sampleX) * 3U);
            const float* sampleNorth  = (float*)source->data + ((((size_t)sampleYNorth * source->width) + sampleX) * 3U);
            const float* sampleSouth  = (float*)source->data + ((((size_t)sampleYSouth * source->width) + sampleX) * 3U);
            const float* sampleEast   = (float*)source->data + ((((size_t)sampleY * source->width) + sampleXEast) * 3U);
            const float* sampleWest   = (float*)source->data + ((((size_t)sampleY * source->width) + sampleXWest) * 3U);

            const float sharpenedR = (sampleCenter[0] * 5) - (sampleNorth[0] + sampleSouth[0] + sampleEast[0] + sampleWest[0]);
            const float sharpenedG = (sampleCenter[1] * 5) - (sampleNorth[1] + sampleSouth[1] + sampleEast[1] + sampleWest[1]);
            const float sharpenedB = (sampleCenter[2] * 5) - (sampleNorth[2] + sampleSouth[2] + sampleEast[2] + sampleWest[2]);

            float* currentDataAddress = (float*)destination->data + ((((size_t)currentY * destination->width) + currentX) * 3U);

            currentDataAddress[0] = TSNC_CLAMP(sharpenedR, 0.0f, 1.0f);
            currentDataAddress[1] = TSNC_CLAMP(sharpenedG, 0.0f, 1.0f);
            currentDataAddress[2] = TSNC_CLAMP(sharpenedB, 0.0f, 1.0f);
        }
    }
}
#endif

static float readChannelSample(const DataSource* source, uint32_t x, uint32_t y, uint32_t channel, bool floatFormat)
{
    const size_t sampleIndex = (((size_t)y * source->width) + x) * source->channelCount + channel;
    if (floatFormat)
        return ((const float*)source->data)[sampleIndex];

    return (float)((const uint8_t*)source->data)[sampleIndex];
}

static void writeChannelSample(DataSource* destination, uint32_t x, uint32_t y, uint32_t channel, float value, bool floatFormat, bool clampFloat)
{
    const size_t sampleIndex = (((size_t)y * destination->width) + x) * destination->channelCount + channel;
    if (floatFormat)
    {
        ((float*)destination->data)[sampleIndex] = clampFloat ? TSNC_CLAMP(value, 0.0f, 1.0f) : value;
        return;
    }

    ((uint8_t*)destination->data)[sampleIndex] = (uint8_t)TSNC_CLAMP((int32_t)(value + 0.5f), 0, 255);
}

static float channelTriangleWeight(float distance)
{
    const float absoluteDistance = fabsf(distance);
    return absoluteDistance < 1.0f ? 1.0f - absoluteDistance : 0.0f;
}

static float channelSinc(float value)
{
    if (value == 0.0f)
        return 1.0f;

    const float scaledValue = TSNC_PI * value;
    return sinf(scaledValue) / scaledValue;
}

static float channelLanczosWeight(float distance, float support)
{
    if (distance < -support || distance > support)
        return 0.0f;

    return channelSinc(distance) * channelSinc(distance / support);
}

static float channelBesselI0(float value)
{
    const float halfValue = value * 0.5f;
    float       sum       = 1.0f;
    float       term      = 1.0f;

    for (uint32_t index = 1; index <= 10; ++index)
    {
        term *= halfValue / (float)index;
        sum += term * term;
    }

    return sum;
}

static float channelKaiserWeight(float distance)
{
    const float normalizedDistance = distance / 3.0f;
    const float radicand           = 1.0f - normalizedDistance * normalizedDistance;
    return radicand > 0.0f ? channelBesselI0(6.0f * sqrtf(radicand)) / channelBesselI0(6.0f) : 0.0f;
}

static void getChannelBicubicWeights(float fraction, float outWeights[4])
{
    const float fractionSquared = fraction * fraction;
    const float fractionCubed   = fractionSquared * fraction;

    outWeights[0] = -0.5f * fractionCubed + fractionSquared - 0.5f * fraction;
    outWeights[1] = 1.5f * fractionCubed - 2.5f * fractionSquared + 1.0f;
    outWeights[2] = -1.5f * fractionCubed + 2.0f * fractionSquared + 0.5f * fraction;
    outWeights[3] = 0.5f * fractionCubed - 0.5f * fractionSquared;
}

static float getChannelKernelWeight(TsncPrefilterType prefilterType, int32_t offset, float fraction, float scale)
{
    switch (prefilterType)
    {
    case TSNC_PREFILTER_TRIANGLE:
        return channelTriangleWeight((float)offset / TSNC_MAX(1.0f, scale));

    case TSNC_PREFILTER_GAUSSIAN:
    {
        const float sigma = TSNC_MAX(0.5f, scale * 0.28867513459f);
        return expf(-((float)offset * (float)offset) / (2.0f * sigma * sigma));
    }

    case TSNC_PREFILTER_LANCZOS2:
        return channelLanczosWeight((float)offset - fraction, 2.0f);

    case TSNC_PREFILTER_LANCZOS3:
        return channelLanczosWeight((float)offset - fraction, 3.0f);

    case TSNC_PREFILTER_KAISER:
        return channelKaiserWeight((float)offset);

    default:
        return 0.0f;
    }
}

static void getChannelKernelRange(TsncPrefilterType prefilterType, float scale, int32_t* outFirstOffset, int32_t* outLastOffset)
{
    switch (prefilterType)
    {
    case TSNC_PREFILTER_TRIANGLE:
    {
        const int32_t radius = (int32_t)ceilf(TSNC_MAX(1.0f, scale));
        *outFirstOffset      = -radius;
        *outLastOffset       = radius;
        break;
    }

    case TSNC_PREFILTER_GAUSSIAN:
    {
        const float   sigma  = TSNC_MAX(0.5f, scale * 0.28867513459f);
        const int32_t radius = (int32_t)ceilf(3.0f * sigma);
        *outFirstOffset      = -radius;
        *outLastOffset       = radius;
        break;
    }

    case TSNC_PREFILTER_LANCZOS2:
        *outFirstOffset = -1;
        *outLastOffset  = 2;
        break;

    case TSNC_PREFILTER_LANCZOS3:
        *outFirstOffset = -2;
        *outLastOffset  = 3;
        break;

    case TSNC_PREFILTER_KAISER:
        *outFirstOffset = -3;
        *outLastOffset  = 3;
        break;

    default:
        *outFirstOffset = 0;
        *outLastOffset  = 0;
        break;
    }
}

static void filterChannels(const DataSource* source, DataSource* destination, TsncPrefilterType prefilterType, bool floatFormat)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);
    TSNC_ASSERT(source->channelCount == destination->channelCount);
    TSNC_ASSERT(source->channelCount > 0 && source->channelCount <= PREFILTER_MAX_CHANNEL_COUNT);

    const float scaleX = (float)source->width / (float)destination->width;
    const float scaleY = (float)source->height / (float)destination->height;

    for (uint32_t currentY = 0; currentY < destination->height; ++currentY)
    {
        for (uint32_t currentX = 0; currentX < destination->width; ++currentX)
        {
            const float sourceX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float sourceY = ((float)currentY + 0.5f) * scaleY - 0.5f;

            if (prefilterType == TSNC_PREFILTER_POINT)
            {
                const uint32_t sampleX = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
                const uint32_t sampleY = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);
                for (uint32_t channel = 0; channel < source->channelCount; ++channel)
                    writeChannelSample(destination, currentX, currentY, channel, readChannelSample(source, sampleX, sampleY, channel, floatFormat), floatFormat, false);
                continue;
            }

            if (prefilterType == TSNC_PREFILTER_BILINEAR)
            {
                const int32_t sourceFloorX = (int32_t)floorf(sourceX);
                const int32_t sourceFloorY = (int32_t)floorf(sourceY);
                const int32_t x0           = TSNC_CLAMP(sourceFloorX, 0, (int32_t)source->width - 1);
                const int32_t x1           = TSNC_CLAMP(sourceFloorX + 1, 0, (int32_t)source->width - 1);
                const int32_t y0           = TSNC_CLAMP(sourceFloorY, 0, (int32_t)source->height - 1);
                const int32_t y1           = TSNC_CLAMP(sourceFloorY + 1, 0, (int32_t)source->height - 1);
                const float   fractionX    = sourceX - floorf(sourceX);
                const float   fractionY    = sourceY - floorf(sourceY);
                const float   weight00     = (1.0f - fractionX) * (1.0f - fractionY);
                const float   weight10     = fractionX * (1.0f - fractionY);
                const float   weight01     = (1.0f - fractionX) * fractionY;
                const float   weight11     = fractionX * fractionY;

                for (uint32_t channel = 0; channel < source->channelCount; ++channel)
                {
                    const float value = readChannelSample(source, x0, y0, channel, floatFormat) * weight00 + readChannelSample(source, x1, y0, channel, floatFormat) * weight10 +
                                        readChannelSample(source, x0, y1, channel, floatFormat) * weight01 + readChannelSample(source, x1, y1, channel, floatFormat) * weight11;
                    writeChannelSample(destination, currentX, currentY, channel, value, floatFormat, false);
                }
                continue;
            }

            if (prefilterType == TSNC_PREFILTER_BICUBIC)
            {
                const int32_t originX = (int32_t)floorf(sourceX);
                const int32_t originY = (int32_t)floorf(sourceY);
                float         weightsX[4];
                float         weightsY[4];
                getChannelBicubicWeights(sourceX - floorf(sourceX), weightsX);
                getChannelBicubicWeights(sourceY - floorf(sourceY), weightsY);

                for (uint32_t channel = 0; channel < source->channelCount; ++channel)
                {
                    float value = 0.0f;
                    for (int32_t offsetY = -1; offsetY <= 2; ++offsetY)
                    {
                        const uint32_t sampleY = (uint32_t)TSNC_CLAMP(originY + offsetY, 0, (int32_t)source->height - 1);
                        for (int32_t offsetX = -1; offsetX <= 2; ++offsetX)
                        {
                            const uint32_t sampleX = (uint32_t)TSNC_CLAMP(originX + offsetX, 0, (int32_t)source->width - 1);
                            value += readChannelSample(source, sampleX, sampleY, channel, floatFormat) * weightsX[offsetX + 1] * weightsY[offsetY + 1];
                        }
                    }
                    writeChannelSample(destination, currentX, currentY, channel, value, floatFormat, false);
                }
                continue;
            }

            if (prefilterType == TSNC_PREFILTER_SHARPEN)
            {
                const uint32_t sampleX      = TSNC_MIN((uint32_t)(((float)currentX + 0.5f) * scaleX), source->width - 1U);
                const uint32_t sampleY      = TSNC_MIN((uint32_t)(((float)currentY + 0.5f) * scaleY), source->height - 1U);
                const uint32_t sampleXWest  = sampleX > 0 ? sampleX - 1 : 0;
                const uint32_t sampleXEast  = sampleX < source->width - 1 ? sampleX + 1 : source->width - 1;
                const uint32_t sampleYNorth = sampleY > 0 ? sampleY - 1 : 0;
                const uint32_t sampleYSouth = sampleY < source->height - 1 ? sampleY + 1 : source->height - 1;

                for (uint32_t channel = 0; channel < source->channelCount; ++channel)
                {
                    const float value = readChannelSample(source, sampleX, sampleY, channel, floatFormat) * 5.0f - readChannelSample(source, sampleX, sampleYNorth, channel, floatFormat) -
                                        readChannelSample(source, sampleX, sampleYSouth, channel, floatFormat) - readChannelSample(source, sampleXWest, sampleY, channel, floatFormat) -
                                        readChannelSample(source, sampleXEast, sampleY, channel, floatFormat);
                    writeChannelSample(destination, currentX, currentY, channel, value, floatFormat, floatFormat);
                }
                continue;
            }

            int32_t firstOffsetX;
            int32_t lastOffsetX;
            int32_t firstOffsetY;
            int32_t lastOffsetY;
            getChannelKernelRange(prefilterType, scaleX, &firstOffsetX, &lastOffsetX);
            getChannelKernelRange(prefilterType, scaleY, &firstOffsetY, &lastOffsetY);

            const bool    roundedOrigin                     = prefilterType == TSNC_PREFILTER_TRIANGLE || prefilterType == TSNC_PREFILTER_GAUSSIAN;
            const int32_t originX                           = roundedOrigin ? (int32_t)floorf(sourceX + 0.5f) : (int32_t)floorf(sourceX);
            const int32_t originY                           = roundedOrigin ? (int32_t)floorf(sourceY + 0.5f) : (int32_t)floorf(sourceY);
            const float   fractionX                         = roundedOrigin ? 0.0f : sourceX - floorf(sourceX);
            const float   fractionY                         = roundedOrigin ? 0.0f : sourceY - floorf(sourceY);
            float         sums[PREFILTER_MAX_CHANNEL_COUNT] = {0.0f};
            float         weightSum                         = 0.0f;

            for (int32_t offsetY = firstOffsetY; offsetY <= lastOffsetY; ++offsetY)
            {
                const uint32_t sampleY = (uint32_t)TSNC_CLAMP(originY + offsetY, 0, (int32_t)source->height - 1);
                const float    weightY = getChannelKernelWeight(prefilterType, offsetY, fractionY, scaleY);
                for (int32_t offsetX = firstOffsetX; offsetX <= lastOffsetX; ++offsetX)
                {
                    const uint32_t sampleX = (uint32_t)TSNC_CLAMP(originX + offsetX, 0, (int32_t)source->width - 1);
                    const float    weight  = getChannelKernelWeight(prefilterType, offsetX, fractionX, scaleX) * weightY;
                    for (uint32_t channel = 0; channel < source->channelCount; ++channel)
                        sums[channel] += readChannelSample(source, sampleX, sampleY, channel, floatFormat) * weight;
                    weightSum += weight;
                }
            }

            const float inverseWeight = weightSum > 0.0001f ? 1.0f / weightSum : 0.0f;
            const bool  clampNegative = floatFormat && (prefilterType == TSNC_PREFILTER_LANCZOS2 || prefilterType == TSNC_PREFILTER_LANCZOS3 || prefilterType == TSNC_PREFILTER_KAISER);
            for (uint32_t channel = 0; channel < source->channelCount; ++channel)
                writeChannelSample(destination, currentX, currentY, channel, sums[channel] * inverseWeight, floatFormat, clampNegative);
        }
    }
}

// Dipsatcher for filtering based on prefilter type and pixel format.
static TsncReturnCode generateMipLevel(DataSource* source, DataSource* destination, TsncPixelFormat pixelFormat, TsncPrefilterType prefilterType)
{
    TSNC_ASSERT(source);
    TSNC_ASSERT(destination);

    TSNC_RETURN_ON_ERROR(prefilterType >= TSNC_PREFILTER_POINT && prefilterType < TSNC_PREFILTER_COUNT, TSNC_ERROR_INVALID_ARGUMENT);
    const uint32_t channelCount = tsncGetPixelChannelCount(pixelFormat);
    TSNC_RETURN_ON_ERROR(channelCount > 0, TSNC_ERROR_INVALID_ARGUMENT);
    source->channelCount      = channelCount;
    destination->channelCount = channelCount;

    if (channelCount != PREFILTER_RGB_CHANNEL_COUNT)
    {
        TSNC_RETURN_ON_ERROR(prefilterType != TSNC_PREFILTER_TOKSVIG, TSNC_ERROR_INVALID_ARGUMENT);
        const bool floatFormat = pixelFormat == TSNC_PIXEL_FORMAT_R32_FLOAT || pixelFormat == TSNC_PIXEL_FORMAT_RG32_FLOAT || pixelFormat == TSNC_PIXEL_FORMAT_RGBA32_FLOAT;
        filterChannels(source, destination, prefilterType, floatFormat);
        return TSNC_OK;
    }

    FilterFunction filterFunction = s_filterFunctionTable[prefilterType][pixelFormat];
    TSNC_RETURN_ON_ERROR(filterFunction, TSNC_ERROR_INVALID_ARGUMENT);

    filterFunction(source, destination);

    return TSNC_OK;
}

// Get the total size of the pyramid given the number of mips required.
TSNC_INTERFACE tsncMipPyramidGetTotalSize(const TsncMipPyramidGeneratorSource* source, uint32_t mipLevelCount, size_t* outSize)
{
    TSNC_RETURN_ON_ERROR(source, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outSize, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(source->mipLevel + mipLevelCount <= TSNC_TEXTURE_MAX_MIP_LEVELS, TSNC_ERROR_OUT_OF_BOUNDS);

    size_t       totalSize = 0U;
    const size_t pixelSize = tsncGetPixelSize(source->pixelFormat);
    TSNC_RETURN_ON_ERROR(pixelSize > 0, TSNC_ERROR_INVALID_ARGUMENT);

    for (uint32_t currentLevelIndex = 0U; currentLevelIndex < mipLevelCount; ++currentLevelIndex)
    {
        const uint32_t mipLevel  = source->mipLevel + currentLevelIndex;
        const uint32_t mipWidth  = tsncTextureGetMipDimension(source->width, mipLevel);
        const uint32_t mipHeight = tsncTextureGetMipDimension(source->height, mipLevel);
        totalSize += (size_t)mipWidth * (size_t)mipHeight * pixelSize;
    }

    *outSize = totalSize;

    return TSNC_OK;
}

static TsncReturnCode generateMipPyramid(const TsncMipPyramidGeneratorSource* source,
                                         TsncMipPyramidGeneratorDestination*  destination,
                                         TsncPrefilterType                    prefilterType,
                                         TsncMipGenerationMode                generationMode,
                                         uint32_t                             startIndex,
                                         uint32_t                             count,
                                         TsncMipPyramidDescription*           outDescriptions,
                                         TsncMipPyramidProgressCallback       progressCallback,
                                         void*                                userContext)
{
    TSNC_RETURN_ON_ERROR(destination, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(source, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(count > 0, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(startIndex > source->mipLevel, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(count + startIndex <= TSNC_TEXTURE_MAX_MIP_LEVELS, TSNC_ERROR_OUT_OF_BOUNDS);

    TsncReturnCode returnCode = TSNC_OK;

    uint8_t* outputBase = (uint8_t*)destination->outBuffer;

    const void* sourceData   = source->imageData;
    uint32_t    sourceWidth  = source->width;
    uint32_t    sourceHeight = source->height;

    size_t writeOffset = 0;

    if (outDescriptions)
        outDescriptions->descriptionCount = 0;

    void*    destinationAddress = (void*)sourceData;
    uint32_t sourceMipLevel     = 0;

    for (uint32_t currentLevelIndex = startIndex; currentLevelIndex < (startIndex + count); ++currentLevelIndex)
    {
        switch (generationMode)
        {
        case TSNC_MIP_GENERATION_RECURSIVE:
            sourceMipLevel = currentLevelIndex - 1;
            break;

        case TSNC_MIP_GENERATION_DIRECT_FROM_BASE:
            sourceData   = source->imageData;
            sourceWidth  = source->width;
            sourceHeight = source->height;
            break;
        }

        const uint32_t mipWidth  = TSNC_MAX(1U, source->width >> currentLevelIndex);
        const uint32_t mipHeight = TSNC_MAX(1U, source->height >> currentLevelIndex);
        const size_t   mipSize   = (size_t)mipWidth * (size_t)mipHeight * tsncGetPixelSize(source->pixelFormat);

        TSNC_RETURN_ON_ERROR((writeOffset + mipSize) <= destination->outBufferSize, TSNC_ERROR_NOT_ENOUGH_MEMORY);

        destinationAddress = outputBase + writeOffset;

        DataSource sourceDataSource;
        sourceDataSource.data     = sourceData;
        sourceDataSource.width    = sourceWidth;
        sourceDataSource.height   = sourceHeight;
        sourceDataSource.mipLevel = sourceMipLevel;

        DataSource destinationDataSource;
        destinationDataSource.data     = destinationAddress;
        destinationDataSource.width    = mipWidth;
        destinationDataSource.height   = mipHeight;
        destinationDataSource.mipLevel = currentLevelIndex;

        returnCode = generateMipLevel(&sourceDataSource, &destinationDataSource, source->pixelFormat, prefilterType);
        TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, returnCode);

        if (outDescriptions)
        {
            outDescriptions->descriptions[currentLevelIndex - startIndex].width  = mipWidth;
            outDescriptions->descriptions[currentLevelIndex - startIndex].height = mipHeight;
            outDescriptions->descriptions[currentLevelIndex - startIndex].offset = (uint64_t)writeOffset;
            outDescriptions->descriptions[currentLevelIndex - startIndex].size   = (uint64_t)mipSize;
            outDescriptions->descriptionCount++;
        }

        sourceData   = destinationAddress;
        sourceWidth  = mipWidth;
        sourceHeight = mipHeight;
        writeOffset += mipSize;

        if (progressCallback)
            progressCallback(userContext, currentLevelIndex - startIndex + 1, count);
    }

    return TSNC_OK;
}

// Main entry point for generating mip pyramid.
TSNC_INTERFACE tsncMipPyramidGenerator(const TsncMipPyramidGeneratorSource* source,
                                       TsncMipPyramidGeneratorDestination*  destination,
                                       TsncPrefilterType                    prefilterType,
                                       TsncMipGenerationMode                generationMode,
                                       uint32_t                             startIndex,
                                       uint32_t                             count,
                                       TsncMipPyramidDescription*           outDescriptions)
{
    return generateMipPyramid(source, destination, prefilterType, generationMode, startIndex, count, outDescriptions, NULL, NULL);
}

TSNC_INTERFACE tsncMipPyramidGeneratorWithProgress(const TsncMipPyramidGeneratorSource* source,
                                                   TsncMipPyramidGeneratorDestination*  destination,
                                                   TsncPrefilterType                    prefilterType,
                                                   TsncMipGenerationMode                generationMode,
                                                   uint32_t                             startIndex,
                                                   uint32_t                             count,
                                                   TsncMipPyramidDescription*           outDescriptions,
                                                   TsncMipPyramidProgressCallback       progressCallback,
                                                   void*                                userContext)
{
    TSNC_RETURN_ON_ERROR(progressCallback, TSNC_ERROR_NULL_POINTER);
    return generateMipPyramid(source, destination, prefilterType, generationMode, startIndex, count, outDescriptions, progressCallback, userContext);
}
