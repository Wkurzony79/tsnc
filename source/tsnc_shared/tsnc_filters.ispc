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

#include <host/tsnc_shared/tsnc_types.h>
#include <host/tsnc_shared/tsnc_util.h>

uniform struct DataSource
{
    uniform const uint8* uniform data;
    uniform int32_t    width;
    uniform int32_t    height;
    uniform int32_t    mipLevel;
    uniform int32_t    channelCount;
};

#define KAISER_BETA       6.0f
#define KAISER_HALF_WIDTH 3

static inline uint8 loadRgbTap(uniform const uint8* uniform values, int32 index)
{
    // Filter taps vary by lane and address interleaved RGB source pixels.
#pragma ignore warning(perf)
    return values[index];
}

static inline float loadRgbTap(uniform const float* uniform values, int32 index)
{
    // Filter taps vary by lane and address interleaved RGB source pixels.
#pragma ignore warning(perf)
    return values[index];
}

static inline void storeRgb(
    uniform uint8* uniform values,
    int32 base,
    uint8 red,
    uint8 green,
    uint8 blue)
{
#if TARGET_WIDTH == 8
    if (lanemask() == 0xff)
    {
        uniform const int32 uniformBase = extract(base, 0);
        const int32 rgPermutation0 = {0, 8, 0, 1, 9, 0, 2, 10};
        const int32 bluePermutation0 = {0, 0, 0, 0, 0, 1, 0, 0};
        const int32 rgPermutation1 = {0, 3, 11, 0, 4, 12, 0, 5};
        const int32 bluePermutation1 = {2, 0, 0, 3, 0, 0, 4, 0};
        const int32 rgPermutation2 = {13, 0, 6, 14, 0, 7, 15, 0};
        const int32 bluePermutation2 = {0, 5, 0, 0, 6, 0, 0, 7};

        const uint8 packed0 = select(programIndex == 2 | programIndex == 5,
                                     shuffle(blue, bluePermutation0),
                                     shuffle(red, green, rgPermutation0));
        const uint8 packed1 = select(programIndex == 0 | programIndex == 3 | programIndex == 6,
                                     shuffle(blue, bluePermutation1),
                                     shuffle(red, green, rgPermutation1));
        const uint8 packed2 = select(programIndex == 1 | programIndex == 4 | programIndex == 7,
                                     shuffle(blue, bluePermutation2),
                                     shuffle(red, green, rgPermutation2));

        packed_store_active(&values[uniformBase + 0], packed0);
        packed_store_active(&values[uniformBase + 8], packed1);
        packed_store_active(&values[uniformBase + 16], packed2);
        return;
    }
#endif

    // A partial gang cannot use an unmasked AoS transpose without overrunning the row.
#pragma ignore warning(perf)
    values[base + 0] = red;
#pragma ignore warning(perf)
    values[base + 1] = green;
#pragma ignore warning(perf)
    values[base + 2] = blue;
}

static inline void storeRgb(
    uniform float* uniform values,
    int32 base,
    float red,
    float green,
    float blue)
{
#if TARGET_WIDTH == 8
    if (lanemask() == 0xff)
    {
        uniform const int32 uniformBase = extract(base, 0);
        soa_to_aos3(red, green, blue, &values[uniformBase]);
        return;
    }
#endif

    // A partial gang cannot use an unmasked AoS transpose without overrunning the row.
#pragma ignore warning(perf)
    values[base + 0] = red;
#pragma ignore warning(perf)
    values[base + 1] = green;
#pragma ignore warning(perf)
    values[base + 2] = blue;
}

static const uniform float ispcTriangleWeight(uniform float d)
{
    const uniform float absd = abs(d);
    return (absd < 1.0f) ? (1.0f - absd) : 0.0f;
}

static inline float sincf(float x)
{
    const float px     = PI * x;
    const float result = sin(px) / px;
    return select(x == 0.0f, 1.0f, result);
}

static inline float lanczos2Weight(float x)
{
    const float result = sincf(x) * sincf(x * 0.5f);
    return select(x < -2.0f | x > 2.0f, 0.0f, result);
}

static inline float lanczos3Weight(float x)
{
    const float result = sincf(x) * sincf(x / 3.0f);
    return select(x < -3.0f | x > 3.0f, 0.0f, result);
}

static inline float besselI0(float x)
{
    const float xHalf = x * 0.5f;
    float       sum   = 1.0f;
    float       term  = 1.0f;

    for (int32 k = 1; k <= 10; ++k)
    {
        term *= (xHalf / (float)k);
        sum += term * term;
    }

    return sum;
}

static inline float kaiserWindow(float t, uniform float beta)
{
    const float x      = 1.0f - (t * t);
    const float result = besselI0(beta * sqrt(x)) / besselI0(beta);
    return select(x > 0.0f, result, 0.0f);
}

static inline void getBicubicWeights(uniform float f, uniform float w[], uniform float tc[])
{
    const uniform float f2 = f * f;
    const uniform float f3 = f2 * f;

    w[0] = -0.5f * f3 + f2 - 0.5f * f;
    w[1] = 1.5f * f3 - 2.5f * f2 + 1.0f;
    w[2] = -1.5f * f3 + 2.0f * f2 + 0.5f * f;
    w[3] = 0.5f * f3 - 0.5f * f2;

    const uniform float w01 = w[0] + w[1];
    const uniform float w23 = w[2] + w[3];

    tc[0] = -1.0f + w[1] / w01;
    tc[1] = 1.0f + w[3] / w23;
    tc[2] = w01;
    tc[3] = w23;
}

static inline void getBicubicWeights(float f, float w[], float tc[])
{
    const float f2 = f * f;
    const float f3 = f2 * f;

    w[0] = -0.5f * f3 + f2 - 0.5f * f;
    w[1] = 1.5f * f3 - 2.5f * f2 + 1.0f;
    w[2] = -1.5f * f3 + 2.0f * f2 + 0.5f * f;
    w[3] = 0.5f * f3 - 0.5f * f2;

    const float w01 = w[0] + w[1];
    const float w23 = w[2] + w[3];

    tc[0] = -1.0f + w[1] / w01;
    tc[1] = 1.0f + w[3] / w23;
    tc[2] = w01;
    tc[3] = w23;
}

export void ispcFilterPointRgb8(uniform const DataSource &source, uniform DataSource &destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;
    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        uniform int32 sampleY = min((uniform int32)(((uniform float)currentY + 0.5f) * scaleY), source.height - 1);
        uniform const uint8* uniform srcRow = src + ((uniform int64)sampleY * source.width * 3);
        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);
    
        foreach (currentX = 0 ... destination.width)
        {
            varying int32 sampleX = min((int32)(((float)currentX + 0.5f) * scaleX), source.width - 1);
    
            varying uint8 r = loadRgbTap(srcRow, sampleX * 3 + 0);
            varying uint8 g = loadRgbTap(srcRow, sampleX * 3 + 1);
            varying uint8 b = loadRgbTap(srcRow, sampleX * 3 + 2);
    
            storeRgb(dstRow, currentX * 3, r, g, b);
        }
    }
}

export void ispcFilterBilinearRgb8(uniform const DataSource &source, uniform DataSource &destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;
    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float sourceY  = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 y0       = clamp((uniform int32)floor(sourceY),     0, source.height - 1);
        const uniform int32 y1       = clamp((uniform int32)floor(sourceY) + 1, 0, source.height - 1);
        const uniform float fracY    = sourceY - floor(sourceY);

        uniform const uint8* uniform srcRow0 = src + ((uniform int64)y0 * source.width * 3);
        uniform const uint8* uniform srcRow1 = src + ((uniform int64)y1 * source.width * 3);
        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float sourceX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 x0      = clamp((int32)floor(sourceX),     0, source.width - 1);
            const int32 x1      = clamp((int32)floor(sourceX) + 1, 0, source.width - 1);
            const float fracX   = sourceX - floor(sourceX);

            const float weight00 = (1.0f - fracX) * (1.0f - fracY);
            const float weight10 = fracX           * (1.0f - fracY);
            const float weight01 = (1.0f - fracX)  * fracY;
            const float weight11 = fracX            * fracY;

            varying uint8 r = (uint8)(((float)loadRgbTap(srcRow0, x0 * 3 + 0) * weight00)
                                    + ((float)loadRgbTap(srcRow0, x1 * 3 + 0) * weight10)
                                    + ((float)loadRgbTap(srcRow1, x0 * 3 + 0) * weight01)
                                    + ((float)loadRgbTap(srcRow1, x1 * 3 + 0) * weight11) + 0.5f);

            varying uint8 g = (uint8)(((float)loadRgbTap(srcRow0, x0 * 3 + 1) * weight00)
                                    + ((float)loadRgbTap(srcRow0, x1 * 3 + 1) * weight10)
                                    + ((float)loadRgbTap(srcRow1, x0 * 3 + 1) * weight01)
                                    + ((float)loadRgbTap(srcRow1, x1 * 3 + 1) * weight11) + 0.5f);

            varying uint8 b = (uint8)(((float)loadRgbTap(srcRow0, x0 * 3 + 2) * weight00)
                                    + ((float)loadRgbTap(srcRow0, x1 * 3 + 2) * weight10)
                                    + ((float)loadRgbTap(srcRow1, x0 * 3 + 2) * weight01)
                                    + ((float)loadRgbTap(srcRow1, x1 * 3 + 2) * weight11) + 0.5f);

            storeRgb(dstRow, currentX * 3, r, g, b);
        }
    }
}

export void ispcFilterTriangleRgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    // Widen the filter radius in source space when downscaling
    const uniform float radiusX = max(1.0f, scaleX);
    const uniform float radiusY = max(1.0f, scaleY);

    const uniform int32 iRadiusX = (uniform int32)ceil(radiusX);
    const uniform int32 iRadiusY = (uniform int32)ceil(radiusY);

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float centerY  = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 centerYi = (uniform int32)floor(centerY + 0.5f);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float centerX  = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 centerXi = (int32)floor(centerX + 0.5f);

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            for (uniform int32 offsetY = -iRadiusY; offsetY <= iRadiusY; ++offsetY)
            {
                const uniform int32  sampleY = clamp(centerYi + offsetY, 0, source.height - 1);
                const uniform float  weightY = ispcTriangleWeight((uniform float)offsetY / radiusY);
                uniform const uint8* uniform srcRow  = src + ((uniform int64)sampleY * source.width * 3);

                for (uniform int32 offsetX = -iRadiusX; offsetX <= iRadiusX; ++offsetX)
                {
                    const int32 sampleX = clamp(centerXi + offsetX, 0, source.width - 1);
                    const float weightX = ispcTriangleWeight((uniform float)offsetX / radiusX);
                    const float weight  = weightX * weightY;

                    redSum += (float)loadRgbTap(srcRow, sampleX * 3 + 0) * weight;
                    greenSum += (float)loadRgbTap(srcRow, sampleX * 3 + 1) * weight;
                    blueSum += (float)loadRgbTap(srcRow, sampleX * 3 + 2) * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;

            storeRgb(dstRow, currentX * 3, (uint8)(redSum * invWeightSum + 0.5f), (uint8)(greenSum * invWeightSum + 0.5f), (uint8)(blueSum * invWeightSum + 0.5f));
        }
    }
}

export void ispcFilterGaussianRgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX     = (float)source.width / (float)destination.width;
    const uniform float scaleY     = (float)source.height / (float)destination.height;
    const uniform float sigmaX     = max(0.5f, scaleX * 0.28867513459f);
    const uniform float sigmaY     = max(0.5f, scaleY * 0.28867513459f);
    const uniform int32 radiusX    = (uniform int32)ceil(3.0f * sigmaX);
    const uniform int32 radiusY    = (uniform int32)ceil(3.0f * sigmaY);
    const uniform float invSigma2X = 1.0f / (2.0f * sigmaX * sigmaX);
    const uniform float invSigma2Y = 1.0f / (2.0f * sigmaY * sigmaY);

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float centerY  = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 centerYi = (uniform int32)floor(centerY + 0.5f);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float centerX  = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 centerXi = (int32)floor(centerX + 0.5f);

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            for (uniform int32 offsetY = -radiusY; offsetY <= radiusY; ++offsetY)
            {
                const uniform int32  sampleY = clamp(centerYi + offsetY, 0, source.height - 1);
                const uniform float  dy      = (float)offsetY;
                const uniform float  weightY = exp(-(dy * dy) * invSigma2Y);
                uniform const uint8* uniform srcRow  = src + ((uniform int64)sampleY * source.width * 3);

                for (uniform int32 offsetX = -radiusX; offsetX <= radiusX; ++offsetX)
                {
                    const int32 sampleX = clamp(centerXi + offsetX, 0, source.width - 1);
                    const float dx      = (float)offsetX;
                    const float weightX = exp(-(dx * dx) * invSigma2X);
                    const float weight  = weightX * weightY;

                    redSum += (float)loadRgbTap(srcRow, sampleX * 3 + 0) * weight;
                    greenSum += (float)loadRgbTap(srcRow, sampleX * 3 + 1) * weight;
                    blueSum += (float)loadRgbTap(srcRow, sampleX * 3 + 2) * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;

            storeRgb(dstRow, currentX * 3, (uint8)(redSum * invWeightSum + 0.5f), (uint8)(greenSum * invWeightSum + 0.5f), (uint8)(blueSum * invWeightSum + 0.5f));
        }
    }
}

export void ispcFilterLanczos2Rgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY    = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 originY = (uniform int32)floor(srcY);
        const uniform float fy      = srcY - (float)originY;

        // Hoist the 4 Y-axis Lanczos2 weights out of the X loop — they are
        // uniform across the entire row
        const float wy0 = lanczos2Weight(-1.0f - fy);
        const float wy1 = lanczos2Weight(0.0f - fy);
        const float wy2 = lanczos2Weight(1.0f - fy);
        const float wy3 = lanczos2Weight(2.0f - fy);

        // Resolve and clamp the 4 Y tap indices once per row
        const uniform int32 tapY0 = clamp(originY - 1, 0, source.height - 1);
        const uniform int32 tapY1 = clamp(originY, 0, source.height - 1);
        const uniform int32 tapY2 = clamp(originY + 1, 0, source.height - 1);
        const uniform int32 tapY3 = clamp(originY + 2, 0, source.height - 1);

        uniform const uint8* uniform srcRow0 = src + ((uniform int64)tapY0 * source.width * 3);
        uniform const uint8* uniform srcRow1 = src + ((uniform int64)tapY1 * source.width * 3);
        uniform const uint8* uniform srcRow2 = src + ((uniform int64)tapY2 * source.width * 3);
        uniform const uint8* uniform srcRow3 = src + ((uniform int64)tapY3 * source.width * 3);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX    = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 originX = (int32)floor(srcX);
            const float fx      = srcX - (float)originX;

            // Resolve and clamp the 4 X tap indices
            const int32 tapX0 = clamp(originX - 1, 0, source.width - 1);
            const int32 tapX1 = clamp(originX, 0, source.width - 1);
            const int32 tapX2 = clamp(originX + 1, 0, source.width - 1);
            const int32 tapX3 = clamp(originX + 2, 0, source.width - 1);

            // X-axis Lanczos2 weights
            const float wx0 = lanczos2Weight(-1.0f - fx);
            const float wx1 = lanczos2Weight(0.0f - fx);
            const float wx2 = lanczos2Weight(1.0f - fx);
            const float wx3 = lanczos2Weight(2.0f - fx);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // Unroll the 4x4 kernel — each row uses its hoisted uniform srcRow pointer
            // Row 0
            accumR += (float)loadRgbTap(srcRow0, tapX0 * 3 + 0) * wx0 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX1 * 3 + 0) * wx1 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX2 * 3 + 0) * wx2 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX3 * 3 + 0) * wx3 * wy0;

            accumG += (float)loadRgbTap(srcRow0, tapX0 * 3 + 1) * wx0 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX1 * 3 + 1) * wx1 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX2 * 3 + 1) * wx2 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX3 * 3 + 1) * wx3 * wy0;

            accumB += (float)loadRgbTap(srcRow0, tapX0 * 3 + 2) * wx0 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX1 * 3 + 2) * wx1 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX2 * 3 + 2) * wx2 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX3 * 3 + 2) * wx3 * wy0;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy0;

            // Row 1
            accumR += (float)loadRgbTap(srcRow1, tapX0 * 3 + 0) * wx0 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX1 * 3 + 0) * wx1 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX2 * 3 + 0) * wx2 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX3 * 3 + 0) * wx3 * wy1;

            accumG += (float)loadRgbTap(srcRow1, tapX0 * 3 + 1) * wx0 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX1 * 3 + 1) * wx1 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX2 * 3 + 1) * wx2 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX3 * 3 + 1) * wx3 * wy1;

            accumB += (float)loadRgbTap(srcRow1, tapX0 * 3 + 2) * wx0 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX1 * 3 + 2) * wx1 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX2 * 3 + 2) * wx2 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX3 * 3 + 2) * wx3 * wy1;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy1;

            // Row 2
            accumR += (float)loadRgbTap(srcRow2, tapX0 * 3 + 0) * wx0 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX1 * 3 + 0) * wx1 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX2 * 3 + 0) * wx2 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX3 * 3 + 0) * wx3 * wy2;

            accumG += (float)loadRgbTap(srcRow2, tapX0 * 3 + 1) * wx0 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX1 * 3 + 1) * wx1 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX2 * 3 + 1) * wx2 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX3 * 3 + 1) * wx3 * wy2;

            accumB += (float)loadRgbTap(srcRow2, tapX0 * 3 + 2) * wx0 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX1 * 3 + 2) * wx1 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX2 * 3 + 2) * wx2 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX3 * 3 + 2) * wx3 * wy2;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy2;

            // Row 3
            accumR += (float)loadRgbTap(srcRow3, tapX0 * 3 + 0) * wx0 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX1 * 3 + 0) * wx1 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX2 * 3 + 0) * wx2 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX3 * 3 + 0) * wx3 * wy3;

            accumG += (float)loadRgbTap(srcRow3, tapX0 * 3 + 1) * wx0 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX1 * 3 + 1) * wx1 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX2 * 3 + 1) * wx2 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX3 * 3 + 1) * wx3 * wy3;

            accumB += (float)loadRgbTap(srcRow3, tapX0 * 3 + 2) * wx0 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX1 * 3 + 2) * wx1 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX2 * 3 + 2) * wx2 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX3 * 3 + 2) * wx3 * wy3;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy3;

            // Normalise by the total accumulated weight to avoid brightness shifts
            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            // Lanczos can overshoot [0, 255] so clamp before writing
            storeRgb(dstRow, currentX * 3, (uint8)clamp((int32)(accumR * invW + 0.5f), 0, 255), (uint8)clamp((int32)(accumG * invW + 0.5f), 0, 255), (uint8)clamp((int32)(accumB * invW + 0.5f), 0, 255));
        }
    }
}

export void ispcFilterLanczos3Rgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY    = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 originY = (uniform int32)floor(srcY);
        const uniform float fy      = srcY - (float)originY;

        // Hoist the 6 Y-axis Lanczos3 weights out of the X loop — uniform across the row
        const float wy0 = lanczos3Weight(-2.0f - fy);
        const float wy1 = lanczos3Weight(-1.0f - fy);
        const float wy2 = lanczos3Weight(0.0f - fy);
        const float wy3 = lanczos3Weight(1.0f - fy);
        const float wy4 = lanczos3Weight(2.0f - fy);
        const float wy5 = lanczos3Weight(3.0f - fy);

        // Resolve and clamp the 6 Y tap indices once per row
        const uniform int32 tapY0 = clamp(originY - 2, 0, source.height - 1);
        const uniform int32 tapY1 = clamp(originY - 1, 0, source.height - 1);
        const uniform int32 tapY2 = clamp(originY, 0, source.height - 1);
        const uniform int32 tapY3 = clamp(originY + 1, 0, source.height - 1);
        const uniform int32 tapY4 = clamp(originY + 2, 0, source.height - 1);
        const uniform int32 tapY5 = clamp(originY + 3, 0, source.height - 1);

        uniform const uint8* uniform srcRow0 = src + ((uniform int64)tapY0 * source.width * 3);
        uniform const uint8* uniform srcRow1 = src + ((uniform int64)tapY1 * source.width * 3);
        uniform const uint8* uniform srcRow2 = src + ((uniform int64)tapY2 * source.width * 3);
        uniform const uint8* uniform srcRow3 = src + ((uniform int64)tapY3 * source.width * 3);
        uniform const uint8* uniform srcRow4 = src + ((uniform int64)tapY4 * source.width * 3);
        uniform const uint8* uniform srcRow5 = src + ((uniform int64)tapY5 * source.width * 3);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX    = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 originX = (int32)floor(srcX);
            const float fx      = srcX - (float)originX;

            // Resolve and clamp the 6 X tap indices
            const int32 tapX0 = clamp(originX - 2, 0, source.width - 1);
            const int32 tapX1 = clamp(originX - 1, 0, source.width - 1);
            const int32 tapX2 = clamp(originX, 0, source.width - 1);
            const int32 tapX3 = clamp(originX + 1, 0, source.width - 1);
            const int32 tapX4 = clamp(originX + 2, 0, source.width - 1);
            const int32 tapX5 = clamp(originX + 3, 0, source.width - 1);

            // X-axis Lanczos3 weights
            const float wx0 = lanczos3Weight(-2.0f - fx);
            const float wx1 = lanczos3Weight(-1.0f - fx);
            const float wx2 = lanczos3Weight(0.0f - fx);
            const float wx3 = lanczos3Weight(1.0f - fx);
            const float wx4 = lanczos3Weight(2.0f - fx);
            const float wx5 = lanczos3Weight(3.0f - fx);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // Row 0
            accumR += (float)loadRgbTap(srcRow0, tapX0 * 3 + 0) * wx0 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX1 * 3 + 0) * wx1 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX2 * 3 + 0) * wx2 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX3 * 3 + 0) * wx3 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX4 * 3 + 0) * wx4 * wy0;
            accumR += (float)loadRgbTap(srcRow0, tapX5 * 3 + 0) * wx5 * wy0;

            accumG += (float)loadRgbTap(srcRow0, tapX0 * 3 + 1) * wx0 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX1 * 3 + 1) * wx1 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX2 * 3 + 1) * wx2 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX3 * 3 + 1) * wx3 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX4 * 3 + 1) * wx4 * wy0;
            accumG += (float)loadRgbTap(srcRow0, tapX5 * 3 + 1) * wx5 * wy0;

            accumB += (float)loadRgbTap(srcRow0, tapX0 * 3 + 2) * wx0 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX1 * 3 + 2) * wx1 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX2 * 3 + 2) * wx2 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX3 * 3 + 2) * wx3 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX4 * 3 + 2) * wx4 * wy0;
            accumB += (float)loadRgbTap(srcRow0, tapX5 * 3 + 2) * wx5 * wy0;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy0;

            // Row 1
            accumR += (float)loadRgbTap(srcRow1, tapX0 * 3 + 0) * wx0 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX1 * 3 + 0) * wx1 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX2 * 3 + 0) * wx2 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX3 * 3 + 0) * wx3 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX4 * 3 + 0) * wx4 * wy1;
            accumR += (float)loadRgbTap(srcRow1, tapX5 * 3 + 0) * wx5 * wy1;

            accumG += (float)loadRgbTap(srcRow1, tapX0 * 3 + 1) * wx0 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX1 * 3 + 1) * wx1 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX2 * 3 + 1) * wx2 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX3 * 3 + 1) * wx3 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX4 * 3 + 1) * wx4 * wy1;
            accumG += (float)loadRgbTap(srcRow1, tapX5 * 3 + 1) * wx5 * wy1;

            accumB += (float)loadRgbTap(srcRow1, tapX0 * 3 + 2) * wx0 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX1 * 3 + 2) * wx1 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX2 * 3 + 2) * wx2 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX3 * 3 + 2) * wx3 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX4 * 3 + 2) * wx4 * wy1;
            accumB += (float)loadRgbTap(srcRow1, tapX5 * 3 + 2) * wx5 * wy1;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy1;

            // Row 2
            accumR += (float)loadRgbTap(srcRow2, tapX0 * 3 + 0) * wx0 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX1 * 3 + 0) * wx1 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX2 * 3 + 0) * wx2 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX3 * 3 + 0) * wx3 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX4 * 3 + 0) * wx4 * wy2;
            accumR += (float)loadRgbTap(srcRow2, tapX5 * 3 + 0) * wx5 * wy2;

            accumG += (float)loadRgbTap(srcRow2, tapX0 * 3 + 1) * wx0 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX1 * 3 + 1) * wx1 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX2 * 3 + 1) * wx2 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX3 * 3 + 1) * wx3 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX4 * 3 + 1) * wx4 * wy2;
            accumG += (float)loadRgbTap(srcRow2, tapX5 * 3 + 1) * wx5 * wy2;

            accumB += (float)loadRgbTap(srcRow2, tapX0 * 3 + 2) * wx0 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX1 * 3 + 2) * wx1 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX2 * 3 + 2) * wx2 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX3 * 3 + 2) * wx3 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX4 * 3 + 2) * wx4 * wy2;
            accumB += (float)loadRgbTap(srcRow2, tapX5 * 3 + 2) * wx5 * wy2;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy2;

            // Row 3
            accumR += (float)loadRgbTap(srcRow3, tapX0 * 3 + 0) * wx0 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX1 * 3 + 0) * wx1 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX2 * 3 + 0) * wx2 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX3 * 3 + 0) * wx3 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX4 * 3 + 0) * wx4 * wy3;
            accumR += (float)loadRgbTap(srcRow3, tapX5 * 3 + 0) * wx5 * wy3;

            accumG += (float)loadRgbTap(srcRow3, tapX0 * 3 + 1) * wx0 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX1 * 3 + 1) * wx1 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX2 * 3 + 1) * wx2 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX3 * 3 + 1) * wx3 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX4 * 3 + 1) * wx4 * wy3;
            accumG += (float)loadRgbTap(srcRow3, tapX5 * 3 + 1) * wx5 * wy3;

            accumB += (float)loadRgbTap(srcRow3, tapX0 * 3 + 2) * wx0 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX1 * 3 + 2) * wx1 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX2 * 3 + 2) * wx2 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX3 * 3 + 2) * wx3 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX4 * 3 + 2) * wx4 * wy3;
            accumB += (float)loadRgbTap(srcRow3, tapX5 * 3 + 2) * wx5 * wy3;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy3;

            // Row 4
            accumR += (float)loadRgbTap(srcRow4, tapX0 * 3 + 0) * wx0 * wy4;
            accumR += (float)loadRgbTap(srcRow4, tapX1 * 3 + 0) * wx1 * wy4;
            accumR += (float)loadRgbTap(srcRow4, tapX2 * 3 + 0) * wx2 * wy4;
            accumR += (float)loadRgbTap(srcRow4, tapX3 * 3 + 0) * wx3 * wy4;
            accumR += (float)loadRgbTap(srcRow4, tapX4 * 3 + 0) * wx4 * wy4;
            accumR += (float)loadRgbTap(srcRow4, tapX5 * 3 + 0) * wx5 * wy4;

            accumG += (float)loadRgbTap(srcRow4, tapX0 * 3 + 1) * wx0 * wy4;
            accumG += (float)loadRgbTap(srcRow4, tapX1 * 3 + 1) * wx1 * wy4;
            accumG += (float)loadRgbTap(srcRow4, tapX2 * 3 + 1) * wx2 * wy4;
            accumG += (float)loadRgbTap(srcRow4, tapX3 * 3 + 1) * wx3 * wy4;
            accumG += (float)loadRgbTap(srcRow4, tapX4 * 3 + 1) * wx4 * wy4;
            accumG += (float)loadRgbTap(srcRow4, tapX5 * 3 + 1) * wx5 * wy4;

            accumB += (float)loadRgbTap(srcRow4, tapX0 * 3 + 2) * wx0 * wy4;
            accumB += (float)loadRgbTap(srcRow4, tapX1 * 3 + 2) * wx1 * wy4;
            accumB += (float)loadRgbTap(srcRow4, tapX2 * 3 + 2) * wx2 * wy4;
            accumB += (float)loadRgbTap(srcRow4, tapX3 * 3 + 2) * wx3 * wy4;
            accumB += (float)loadRgbTap(srcRow4, tapX4 * 3 + 2) * wx4 * wy4;
            accumB += (float)loadRgbTap(srcRow4, tapX5 * 3 + 2) * wx5 * wy4;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy4;

            // Row 5
            accumR += (float)loadRgbTap(srcRow5, tapX0 * 3 + 0) * wx0 * wy5;
            accumR += (float)loadRgbTap(srcRow5, tapX1 * 3 + 0) * wx1 * wy5;
            accumR += (float)loadRgbTap(srcRow5, tapX2 * 3 + 0) * wx2 * wy5;
            accumR += (float)loadRgbTap(srcRow5, tapX3 * 3 + 0) * wx3 * wy5;
            accumR += (float)loadRgbTap(srcRow5, tapX4 * 3 + 0) * wx4 * wy5;
            accumR += (float)loadRgbTap(srcRow5, tapX5 * 3 + 0) * wx5 * wy5;

            accumG += (float)loadRgbTap(srcRow5, tapX0 * 3 + 1) * wx0 * wy5;
            accumG += (float)loadRgbTap(srcRow5, tapX1 * 3 + 1) * wx1 * wy5;
            accumG += (float)loadRgbTap(srcRow5, tapX2 * 3 + 1) * wx2 * wy5;
            accumG += (float)loadRgbTap(srcRow5, tapX3 * 3 + 1) * wx3 * wy5;
            accumG += (float)loadRgbTap(srcRow5, tapX4 * 3 + 1) * wx4 * wy5;
            accumG += (float)loadRgbTap(srcRow5, tapX5 * 3 + 1) * wx5 * wy5;

            accumB += (float)loadRgbTap(srcRow5, tapX0 * 3 + 2) * wx0 * wy5;
            accumB += (float)loadRgbTap(srcRow5, tapX1 * 3 + 2) * wx1 * wy5;
            accumB += (float)loadRgbTap(srcRow5, tapX2 * 3 + 2) * wx2 * wy5;
            accumB += (float)loadRgbTap(srcRow5, tapX3 * 3 + 2) * wx3 * wy5;
            accumB += (float)loadRgbTap(srcRow5, tapX4 * 3 + 2) * wx4 * wy5;
            accumB += (float)loadRgbTap(srcRow5, tapX5 * 3 + 2) * wx5 * wy5;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy5;

            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            storeRgb(dstRow, currentX * 3, (uint8)clamp((int32)(accumR * invW + 0.5f), 0, 255), (uint8)clamp((int32)(accumG * invW + 0.5f), 0, 255), (uint8)clamp((int32)(accumB * invW + 0.5f), 0, 255));
        }
    }
}

export void ispcFilterKaiserRgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY    = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 originY = (uniform int32)floor(srcY);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX    = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 originX = (int32)floor(srcX);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            for (uniform int32 ky = -KAISER_HALF_WIDTH; ky <= KAISER_HALF_WIDTH; ++ky)
            {
                const uniform float  ty     = (float)ky / (float)KAISER_HALF_WIDTH;
                const uniform float  wy     = extract(kaiserWindow(ty, KAISER_BETA), 0);
                const uniform int32  tapY   = clamp(originY + ky, 0, source.height - 1);
                uniform const uint8* uniform srcRow = src + ((uniform int64)tapY * source.width * 3);

                for (uniform int32 kx = -KAISER_HALF_WIDTH; kx <= KAISER_HALF_WIDTH; ++kx)
                {
                    const uniform float tx = (float)kx / (float)KAISER_HALF_WIDTH;
                    const uniform float wx = extract(kaiserWindow(tx, KAISER_BETA), 0);

                    const int32 tapX = clamp(originX + kx, 0, source.width - 1);
                    const float w    = wx * wy;

                    accumR += (float)loadRgbTap(srcRow, tapX * 3 + 0) * w;
                    accumG += (float)loadRgbTap(srcRow, tapX * 3 + 1) * w;
                    accumB += (float)loadRgbTap(srcRow, tapX * 3 + 2) * w;
                    accumW += w;
                }
            }

            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            storeRgb(dstRow, currentX * 3, (uint8)clamp((int32)(accumR * invW + 0.5f), 0, 255), (uint8)clamp((int32)(accumG * invW + 0.5f), 0, 255), (uint8)clamp((int32)(accumB * invW + 0.5f), 0, 255));
        }
    }
}

export void ispcFilterToksvigRgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform int32 sampleY      = min((uniform int32)(((uniform float)currentY + 0.5f) * scaleY), source.height - 1);
        const uniform int32 sampleYSouth = (sampleY < source.height - 1) ? sampleY + 1 : source.height - 1;

        uniform const uint8* uniform srcRow0 = src + ((uniform int64)sampleY * source.width * 3);
        uniform const uint8* uniform srcRow1 = src + ((uniform int64)sampleYSouth * source.width * 3);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const int32 sampleX     = min((int32)(((float)currentX + 0.5f) * scaleX), source.width - 1);
            const int32 sampleXEast = (sampleX < source.width - 1) ? sampleX + 1 : source.width - 1;

            // Fetch the 4 source texels of the 2x2 footprint
            const float nx0 = ((float)loadRgbTap(srcRow0, sampleX * 3 + 0) / 127.5f) - 1.0f;
            const float ny0 = ((float)loadRgbTap(srcRow0, sampleX * 3 + 1) / 127.5f) - 1.0f;
            const float nz0 = ((float)loadRgbTap(srcRow0, sampleX * 3 + 2) / 127.5f) - 1.0f;

            const float nx1 = ((float)loadRgbTap(srcRow0, sampleXEast * 3 + 0) / 127.5f) - 1.0f;
            const float ny1 = ((float)loadRgbTap(srcRow0, sampleXEast * 3 + 1) / 127.5f) - 1.0f;
            const float nz1 = ((float)loadRgbTap(srcRow0, sampleXEast * 3 + 2) / 127.5f) - 1.0f;

            const float nx2 = ((float)loadRgbTap(srcRow1, sampleX * 3 + 0) / 127.5f) - 1.0f;
            const float ny2 = ((float)loadRgbTap(srcRow1, sampleX * 3 + 1) / 127.5f) - 1.0f;
            const float nz2 = ((float)loadRgbTap(srcRow1, sampleX * 3 + 2) / 127.5f) - 1.0f;

            const float nx3 = ((float)loadRgbTap(srcRow1, sampleXEast * 3 + 0) / 127.5f) - 1.0f;
            const float ny3 = ((float)loadRgbTap(srcRow1, sampleXEast * 3 + 1) / 127.5f) - 1.0f;
            const float nz3 = ((float)loadRgbTap(srcRow1, sampleXEast * 3 + 2) / 127.5f) - 1.0f;

            // Average the 4 normals
            const float avgX = (nx0 + nx1 + nx2 + nx3) * 0.25f;
            const float avgY = (ny0 + ny1 + ny2 + ny3) * 0.25f;
            const float avgZ = (nz0 + nz1 + nz2 + nz3) * 0.25f;

            // Length of the average normal — the Toksvig "r" term
            const float r    = sqrt(avgX * avgX + avgY * avgY + avgZ * avgZ);
            const float invR = (r > 0.0001f) ? (1.0f / r) : 0.0f;

            // Renormalise the averaged normal
            const float normX = avgX * invR;
            const float normY = avgY * invR;
            const float normZ = avgZ * invR;

            // Pack the renormalised normal back into [0, 255]
            storeRgb(dstRow, currentX * 3, (uint8)clamp((int32)((normX + 1.0f) * 127.5f + 0.5f), 0, 255), (uint8)clamp((int32)((normY + 1.0f) * 127.5f + 0.5f), 0, 255), (uint8)clamp((int32)((normZ + 1.0f) * 127.5f + 0.5f), 0, 255));
        }
    }
}

export void ispcFilterBicubicRgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY   = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform float floorY = floor(srcY);

        // Catmull-Rom weights and collapsed bilinear tap offsets for Y — uniform across the row
        uniform float wy[4];
        uniform float tcy[4];
        getBicubicWeights(srcY - floorY, &wy[0], &tcy[0]);

        // Resolve the 2 bilinear tap coordinates along Y (clamped to border)
        const uniform int32 tapY0 = clamp((uniform int32)(floorY + tcy[0] + 0.5f), 0, source.height - 1);
        const uniform int32 tapY1 = clamp((uniform int32)(floorY + tcy[1] + 0.5f), 0, source.height - 1);

        uniform const uint8* uniform srcRow0 = src + ((uniform int64)tapY0 * source.width * 3);
        uniform const uint8* uniform srcRow1 = src + ((uniform int64)tapY1 * source.width * 3);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX   = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float floorX = floor(srcX);

            // Catmull-Rom weights and collapsed bilinear tap offsets for X
            float wx[4];
            float tcx[4];
            getBicubicWeights(srcX - floorX, &wx[0], &tcx[0]);

            // Resolve the 2 bilinear tap coordinates along X (clamped to border)
            const int32 tapX0 = clamp((int32)(floorX + tcx[0] + 0.5f), 0, source.width - 1);
            const int32 tapX1 = clamp((int32)(floorX + tcx[1] + 0.5f), 0, source.width - 1);

            // Blend the 2x2 grid using the combined cubic weights
            // Mirrors HLSL: (s0*tcx.z + s1*tcx.w)*tcy.z + (s2*tcx.z + s3*tcx.w)*tcy.w
            const float row0R = (float)loadRgbTap(srcRow0, tapX0 * 3 + 0) * tcx[2] + (float)loadRgbTap(srcRow0, tapX1 * 3 + 0) * tcx[3];
            const float row1R = (float)loadRgbTap(srcRow1, tapX0 * 3 + 0) * tcx[2] + (float)loadRgbTap(srcRow1, tapX1 * 3 + 0) * tcx[3];

            const float row0G = (float)loadRgbTap(srcRow0, tapX0 * 3 + 1) * tcx[2] + (float)loadRgbTap(srcRow0, tapX1 * 3 + 1) * tcx[3];
            const float row1G = (float)loadRgbTap(srcRow1, tapX0 * 3 + 1) * tcx[2] + (float)loadRgbTap(srcRow1, tapX1 * 3 + 1) * tcx[3];

            const float row0B = (float)loadRgbTap(srcRow0, tapX0 * 3 + 2) * tcx[2] + (float)loadRgbTap(srcRow0, tapX1 * 3 + 2) * tcx[3];
            const float row1B = (float)loadRgbTap(srcRow1, tapX0 * 3 + 2) * tcx[2] + (float)loadRgbTap(srcRow1, tapX1 * 3 + 2) * tcx[3];

            // Catmull-Rom can overshoot [0, 255] so clamp before writing
            storeRgb(dstRow, currentX * 3, (uint8)clamp((int32)(row0R * tcy[2] + row1R * tcy[3] + 0.5f), 0, 255), (uint8)clamp((int32)(row0G * tcy[2] + row1G * tcy[3] + 0.5f), 0, 255), (uint8)clamp((int32)(row0B * tcy[2] + row1B * tcy[3] + 0.5f), 0, 255));
        }
    }
}

export void ispcFilterSharpenRgb8(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const uint8* uniform src = (uniform const uint8* uniform)source.data;
    uniform uint8* uniform dst = (uniform uint8* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform int32 sampleY      = min((uniform int32)(((uniform float)currentY + 0.5f) * scaleY), source.height - 1);
        const uniform int32 sampleYNorth = (sampleY > 0) ? sampleY - 1 : 0;
        const uniform int32 sampleYSouth = (sampleY < source.height - 1) ? sampleY + 1 : source.height - 1;

        uniform const uint8* uniform srcRowCenter = src + ((uniform int64)sampleY * source.width * 3);
        uniform const uint8* uniform srcRowNorth  = src + ((uniform int64)sampleYNorth * source.width * 3);
        uniform const uint8* uniform srcRowSouth  = src + ((uniform int64)sampleYSouth * source.width * 3);

        uniform uint8* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const int32 sampleX     = min((int32)(((float)currentX + 0.5f) * scaleX), source.width - 1);
            const int32 sampleXWest = (sampleX > 0) ? sampleX - 1 : 0;
            const int32 sampleXEast = (sampleX < source.width - 1) ? sampleX + 1 : source.width - 1;

            const float sharpenedR = ((float)loadRgbTap(srcRowCenter, sampleX * 3 + 0) * 5.0f) -
                                     ((float)loadRgbTap(srcRowNorth, sampleX * 3 + 0) + (float)loadRgbTap(srcRowSouth, sampleX * 3 + 0) + (float)loadRgbTap(srcRowCenter, sampleXEast * 3 + 0) + (float)loadRgbTap(srcRowCenter, sampleXWest * 3 + 0));

            const float sharpenedG = ((float)loadRgbTap(srcRowCenter, sampleX * 3 + 1) * 5.0f) -
                                     ((float)loadRgbTap(srcRowNorth, sampleX * 3 + 1) + (float)loadRgbTap(srcRowSouth, sampleX * 3 + 1) + (float)loadRgbTap(srcRowCenter, sampleXEast * 3 + 1) + (float)loadRgbTap(srcRowCenter, sampleXWest * 3 + 1));

            const float sharpenedB = ((float)loadRgbTap(srcRowCenter, sampleX * 3 + 2) * 5.0f) -
                                     ((float)loadRgbTap(srcRowNorth, sampleX * 3 + 2) + (float)loadRgbTap(srcRowSouth, sampleX * 3 + 2) + (float)loadRgbTap(srcRowCenter, sampleXEast * 3 + 2) + (float)loadRgbTap(srcRowCenter, sampleXWest * 3 + 2));

            storeRgb(dstRow, currentX * 3, (uint8)clamp((int32)(sharpenedR + 0.5f), 0, 255), (uint8)clamp((int32)(sharpenedG + 0.5f), 0, 255), (uint8)clamp((int32)(sharpenedB + 0.5f), 0, 255));
        }
    }
}

export void ispcFilterPointRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src    = (uniform const float* uniform)source.data;
    uniform float* uniform dst    = (uniform float* uniform)destination.data;
    const uniform float  scaleX = (float)source.width / (float)destination.width;
    const uniform float  scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        uniform int32        sampleY = min((uniform int32)(((uniform float)currentY + 0.5f) * scaleY), source.height - 1);
        uniform const float* uniform srcRow  = src + ((uniform int64)sampleY * source.width * 3);
        uniform float* uniform dstRow  = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            varying int32 sampleX = min((int32)(((float)currentX + 0.5f) * scaleX), source.width - 1);

            varying float r = loadRgbTap(srcRow, sampleX * 3 + 0);
            varying float g = loadRgbTap(srcRow, sampleX * 3 + 1);
            varying float b = loadRgbTap(srcRow, sampleX * 3 + 2);

            storeRgb(dstRow, currentX * 3, r, g, b);
        }
    }
}

export void ispcFilterBilinearRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src    = (uniform const float* uniform)source.data;
    uniform float* uniform dst    = (uniform float* uniform)destination.data;
    const uniform float  scaleX = (float)source.width / (float)destination.width;
    const uniform float  scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float sourceY = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 y0      = clamp((uniform int32)floor(sourceY), 0, source.height - 1);
        const uniform int32 y1      = clamp((uniform int32)floor(sourceY) + 1, 0, source.height - 1);
        const uniform float fracY   = sourceY - floor(sourceY);

        uniform const float* uniform srcRow0 = src + ((uniform int64)y0 * source.width * 3);
        uniform const float* uniform srcRow1 = src + ((uniform int64)y1 * source.width * 3);
        uniform float* uniform dstRow  = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float sourceX = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 x0      = clamp((int32)floor(sourceX), 0, source.width - 1);
            const int32 x1      = clamp((int32)floor(sourceX) + 1, 0, source.width - 1);
            const float fracX   = sourceX - floor(sourceX);

            const float weight00 = (1.0f - fracX) * (1.0f - fracY);
            const float weight10 = fracX * (1.0f - fracY);
            const float weight01 = (1.0f - fracX) * fracY;
            const float weight11 = fracX * fracY;

            // gather base indices for the two sample columns
            const int32 base00 = x0 * 3;
            const int32 base10 = x1 * 3;

            // no cast or rounding bias needed — floats interpolate directly
            varying float r = (loadRgbTap(srcRow0, base00 + 0) * weight00) + (loadRgbTap(srcRow0, base10 + 0) * weight10) + (loadRgbTap(srcRow1, base00 + 0) * weight01) + (loadRgbTap(srcRow1, base10 + 0) * weight11);

            varying float g = (loadRgbTap(srcRow0, base00 + 1) * weight00) + (loadRgbTap(srcRow0, base10 + 1) * weight10) + (loadRgbTap(srcRow1, base00 + 1) * weight01) + (loadRgbTap(srcRow1, base10 + 1) * weight11);

            varying float b = (loadRgbTap(srcRow0, base00 + 2) * weight00) + (loadRgbTap(srcRow0, base10 + 2) * weight10) + (loadRgbTap(srcRow1, base00 + 2) * weight01) + (loadRgbTap(srcRow1, base10 + 2) * weight11);

            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, r, g, b);
        }
    }
}

export void ispcFilterTriangleRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    // Widen the filter radius in source space when downscaling
    const uniform float radiusX = max(1.0f, scaleX);
    const uniform float radiusY = max(1.0f, scaleY);

    const uniform int32 iRadiusX = (uniform int32)ceil(radiusX);
    const uniform int32 iRadiusY = (uniform int32)ceil(radiusY);

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float centerY  = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 centerYi = (uniform int32)floor(centerY + 0.5f);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float centerX  = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 centerXi = (int32)floor(centerX + 0.5f);

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            for (uniform int32 offsetY = -iRadiusY; offsetY <= iRadiusY; ++offsetY)
            {
                const uniform int32  sampleY = clamp(centerYi + offsetY, 0, source.height - 1);
                const uniform float  weightY = ispcTriangleWeight((uniform float)offsetY / radiusY);
                uniform const float* uniform srcRow  = src + ((uniform int64)sampleY * source.width * 3);

                for (uniform int32 offsetX = -iRadiusX; offsetX <= iRadiusX; ++offsetX)
                {
                    const int32 sampleX = clamp(centerXi + offsetX, 0, source.width - 1);
                    const float weightX = ispcTriangleWeight((uniform float)offsetX / radiusX);
                    const float weight  = weightX * weightY;

                    // no (float) cast needed — source samples are already float
                    const int32 base = sampleX * 3;
                    redSum += loadRgbTap(srcRow, base + 0) * weight;
                    greenSum += loadRgbTap(srcRow, base + 1) * weight;
                    blueSum += loadRgbTap(srcRow, base + 2) * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;

            // no rounding bias or (uint8) cast — write normalised float directly
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, redSum * invWeightSum, greenSum * invWeightSum, blueSum * invWeightSum);
        }
    }
}

export void ispcFilterGaussianRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX     = (float)source.width / (float)destination.width;
    const uniform float scaleY     = (float)source.height / (float)destination.height;
    const uniform float sigmaX     = max(0.5f, scaleX * 0.28867513459f);
    const uniform float sigmaY     = max(0.5f, scaleY * 0.28867513459f);
    const uniform int32 radiusX    = (uniform int32)ceil(3.0f * sigmaX);
    const uniform int32 radiusY    = (uniform int32)ceil(3.0f * sigmaY);
    const uniform float invSigma2X = 1.0f / (2.0f * sigmaX * sigmaX);
    const uniform float invSigma2Y = 1.0f / (2.0f * sigmaY * sigmaY);

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float centerY  = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 centerYi = (uniform int32)floor(centerY + 0.5f);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float centerX  = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 centerXi = (int32)floor(centerX + 0.5f);

            float redSum    = 0.0f;
            float greenSum  = 0.0f;
            float blueSum   = 0.0f;
            float weightSum = 0.0f;

            for (uniform int32 offsetY = -radiusY; offsetY <= radiusY; ++offsetY)
            {
                const uniform int32  sampleY = clamp(centerYi + offsetY, 0, source.height - 1);
                const uniform float  dy      = (float)offsetY;
                const uniform float  weightY = exp(-(dy * dy) * invSigma2Y);
                uniform const float* uniform srcRow  = src + ((uniform int64)sampleY * source.width * 3);

                for (uniform int32 offsetX = -radiusX; offsetX <= radiusX; ++offsetX)
                {
                    const int32 sampleX = clamp(centerXi + offsetX, 0, source.width - 1);
                    const float dx      = (float)offsetX;
                    const float weightX = exp(-(dx * dx) * invSigma2X);
                    const float weight  = weightX * weightY;

                    // no (float) cast needed — source samples are already float
                    const int32 base = sampleX * 3;
                    redSum += loadRgbTap(srcRow, base + 0) * weight;
                    greenSum += loadRgbTap(srcRow, base + 1) * weight;
                    blueSum += loadRgbTap(srcRow, base + 2) * weight;

                    weightSum += weight;
                }
            }

            const float invWeightSum = (weightSum > 0.0f) ? (1.0f / weightSum) : 0.0f;

            // no rounding bias or (uint8) cast — write float directly
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, redSum * invWeightSum, greenSum * invWeightSum, blueSum * invWeightSum);
        }
    }
}

export void ispcFilterLanczos2Rgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY    = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 originY = (uniform int32)floor(srcY);
        const uniform float fy      = srcY - (float)originY;

        // Hoist the 4 Y-axis Lanczos2 weights out of the X loop — uniform across the row
        const float wy0 = lanczos2Weight(-1.0f - fy);
        const float wy1 = lanczos2Weight(0.0f - fy);
        const float wy2 = lanczos2Weight(1.0f - fy);
        const float wy3 = lanczos2Weight(2.0f - fy);

        const uniform int32 tapY0 = clamp(originY - 1, 0, source.height - 1);
        const uniform int32 tapY1 = clamp(originY, 0, source.height - 1);
        const uniform int32 tapY2 = clamp(originY + 1, 0, source.height - 1);
        const uniform int32 tapY3 = clamp(originY + 2, 0, source.height - 1);

        uniform const float* uniform srcRow0 = src + ((uniform int64)tapY0 * source.width * 3);
        uniform const float* uniform srcRow1 = src + ((uniform int64)tapY1 * source.width * 3);
        uniform const float* uniform srcRow2 = src + ((uniform int64)tapY2 * source.width * 3);
        uniform const float* uniform srcRow3 = src + ((uniform int64)tapY3 * source.width * 3);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX    = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 originX = (int32)floor(srcX);
            const float fx      = srcX - (float)originX;

            const int32 tapX0 = clamp(originX - 1, 0, source.width - 1);
            const int32 tapX1 = clamp(originX, 0, source.width - 1);
            const int32 tapX2 = clamp(originX + 1, 0, source.width - 1);
            const int32 tapX3 = clamp(originX + 2, 0, source.width - 1);

            const float wx0 = lanczos2Weight(-1.0f - fx);
            const float wx1 = lanczos2Weight(0.0f - fx);
            const float wx2 = lanczos2Weight(1.0f - fx);
            const float wx3 = lanczos2Weight(2.0f - fx);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // Precompute gather bases for the 4 X taps
            const int32 bx0 = tapX0 * 3;
            const int32 bx1 = tapX1 * 3;
            const int32 bx2 = tapX2 * 3;
            const int32 bx3 = tapX3 * 3;

            // Row 0 — no (float) cast needed, source is already float
            accumR += loadRgbTap(srcRow0, bx0 + 0) * wx0 * wy0;
            accumR += loadRgbTap(srcRow0, bx1 + 0) * wx1 * wy0;
            accumR += loadRgbTap(srcRow0, bx2 + 0) * wx2 * wy0;
            accumR += loadRgbTap(srcRow0, bx3 + 0) * wx3 * wy0;

            accumG += loadRgbTap(srcRow0, bx0 + 1) * wx0 * wy0;
            accumG += loadRgbTap(srcRow0, bx1 + 1) * wx1 * wy0;
            accumG += loadRgbTap(srcRow0, bx2 + 1) * wx2 * wy0;
            accumG += loadRgbTap(srcRow0, bx3 + 1) * wx3 * wy0;

            accumB += loadRgbTap(srcRow0, bx0 + 2) * wx0 * wy0;
            accumB += loadRgbTap(srcRow0, bx1 + 2) * wx1 * wy0;
            accumB += loadRgbTap(srcRow0, bx2 + 2) * wx2 * wy0;
            accumB += loadRgbTap(srcRow0, bx3 + 2) * wx3 * wy0;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy0;

            // Row 1
            accumR += loadRgbTap(srcRow1, bx0 + 0) * wx0 * wy1;
            accumR += loadRgbTap(srcRow1, bx1 + 0) * wx1 * wy1;
            accumR += loadRgbTap(srcRow1, bx2 + 0) * wx2 * wy1;
            accumR += loadRgbTap(srcRow1, bx3 + 0) * wx3 * wy1;

            accumG += loadRgbTap(srcRow1, bx0 + 1) * wx0 * wy1;
            accumG += loadRgbTap(srcRow1, bx1 + 1) * wx1 * wy1;
            accumG += loadRgbTap(srcRow1, bx2 + 1) * wx2 * wy1;
            accumG += loadRgbTap(srcRow1, bx3 + 1) * wx3 * wy1;

            accumB += loadRgbTap(srcRow1, bx0 + 2) * wx0 * wy1;
            accumB += loadRgbTap(srcRow1, bx1 + 2) * wx1 * wy1;
            accumB += loadRgbTap(srcRow1, bx2 + 2) * wx2 * wy1;
            accumB += loadRgbTap(srcRow1, bx3 + 2) * wx3 * wy1;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy1;

            // Row 2
            accumR += loadRgbTap(srcRow2, bx0 + 0) * wx0 * wy2;
            accumR += loadRgbTap(srcRow2, bx1 + 0) * wx1 * wy2;
            accumR += loadRgbTap(srcRow2, bx2 + 0) * wx2 * wy2;
            accumR += loadRgbTap(srcRow2, bx3 + 0) * wx3 * wy2;

            accumG += loadRgbTap(srcRow2, bx0 + 1) * wx0 * wy2;
            accumG += loadRgbTap(srcRow2, bx1 + 1) * wx1 * wy2;
            accumG += loadRgbTap(srcRow2, bx2 + 1) * wx2 * wy2;
            accumG += loadRgbTap(srcRow2, bx3 + 1) * wx3 * wy2;

            accumB += loadRgbTap(srcRow2, bx0 + 2) * wx0 * wy2;
            accumB += loadRgbTap(srcRow2, bx1 + 2) * wx1 * wy2;
            accumB += loadRgbTap(srcRow2, bx2 + 2) * wx2 * wy2;
            accumB += loadRgbTap(srcRow2, bx3 + 2) * wx3 * wy2;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy2;

            // Row 3
            accumR += loadRgbTap(srcRow3, bx0 + 0) * wx0 * wy3;
            accumR += loadRgbTap(srcRow3, bx1 + 0) * wx1 * wy3;
            accumR += loadRgbTap(srcRow3, bx2 + 0) * wx2 * wy3;
            accumR += loadRgbTap(srcRow3, bx3 + 0) * wx3 * wy3;

            accumG += loadRgbTap(srcRow3, bx0 + 1) * wx0 * wy3;
            accumG += loadRgbTap(srcRow3, bx1 + 1) * wx1 * wy3;
            accumG += loadRgbTap(srcRow3, bx2 + 1) * wx2 * wy3;
            accumG += loadRgbTap(srcRow3, bx3 + 1) * wx3 * wy3;

            accumB += loadRgbTap(srcRow3, bx0 + 2) * wx0 * wy3;
            accumB += loadRgbTap(srcRow3, bx1 + 2) * wx1 * wy3;
            accumB += loadRgbTap(srcRow3, bx2 + 2) * wx2 * wy3;
            accumB += loadRgbTap(srcRow3, bx3 + 2) * wx3 * wy3;

            accumW += (wx0 + wx1 + wx2 + wx3) * wy3;

            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            // Lanczos can produce negative lobes — clamp to 0 to avoid
            // negative energy in HDR float data, but leave the upper end open
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, max(0.0f, accumR * invW), max(0.0f, accumG * invW), max(0.0f, accumB * invW));
        }
    }
}

export void ispcFilterLanczos3Rgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY    = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 originY = (uniform int32)floor(srcY);
        const uniform float fy      = srcY - (float)originY;

        // Hoist the 6 Y-axis Lanczos3 weights out of the X loop — uniform across the row
        const float wy0 = lanczos3Weight(-2.0f - fy);
        const float wy1 = lanczos3Weight(-1.0f - fy);
        const float wy2 = lanczos3Weight(0.0f - fy);
        const float wy3 = lanczos3Weight(1.0f - fy);
        const float wy4 = lanczos3Weight(2.0f - fy);
        const float wy5 = lanczos3Weight(3.0f - fy);

        // Resolve and clamp the 6 Y tap indices once per row
        const uniform int32 tapY0 = clamp(originY - 2, 0, source.height - 1);
        const uniform int32 tapY1 = clamp(originY - 1, 0, source.height - 1);
        const uniform int32 tapY2 = clamp(originY, 0, source.height - 1);
        const uniform int32 tapY3 = clamp(originY + 1, 0, source.height - 1);
        const uniform int32 tapY4 = clamp(originY + 2, 0, source.height - 1);
        const uniform int32 tapY5 = clamp(originY + 3, 0, source.height - 1);

        uniform const float* uniform srcRow0 = src + ((uniform int64)tapY0 * source.width * 3);
        uniform const float* uniform srcRow1 = src + ((uniform int64)tapY1 * source.width * 3);
        uniform const float* uniform srcRow2 = src + ((uniform int64)tapY2 * source.width * 3);
        uniform const float* uniform srcRow3 = src + ((uniform int64)tapY3 * source.width * 3);
        uniform const float* uniform srcRow4 = src + ((uniform int64)tapY4 * source.width * 3);
        uniform const float* uniform srcRow5 = src + ((uniform int64)tapY5 * source.width * 3);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX    = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 originX = (int32)floor(srcX);
            const float fx      = srcX - (float)originX;

            // Resolve and clamp the 6 X tap indices
            const int32 tapX0 = clamp(originX - 2, 0, source.width - 1);
            const int32 tapX1 = clamp(originX - 1, 0, source.width - 1);
            const int32 tapX2 = clamp(originX, 0, source.width - 1);
            const int32 tapX3 = clamp(originX + 1, 0, source.width - 1);
            const int32 tapX4 = clamp(originX + 2, 0, source.width - 1);
            const int32 tapX5 = clamp(originX + 3, 0, source.width - 1);

            // X-axis Lanczos3 weights
            const float wx0 = lanczos3Weight(-2.0f - fx);
            const float wx1 = lanczos3Weight(-1.0f - fx);
            const float wx2 = lanczos3Weight(0.0f - fx);
            const float wx3 = lanczos3Weight(1.0f - fx);
            const float wx4 = lanczos3Weight(2.0f - fx);
            const float wx5 = lanczos3Weight(3.0f - fx);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            // Precompute gather bases for the 6 X taps
            const int32 bx0 = tapX0 * 3;
            const int32 bx1 = tapX1 * 3;
            const int32 bx2 = tapX2 * 3;
            const int32 bx3 = tapX3 * 3;
            const int32 bx4 = tapX4 * 3;
            const int32 bx5 = tapX5 * 3;

            // Row 0 — no (float) cast needed, source is already float
            accumR += loadRgbTap(srcRow0, bx0 + 0) * wx0 * wy0;
            accumR += loadRgbTap(srcRow0, bx1 + 0) * wx1 * wy0;
            accumR += loadRgbTap(srcRow0, bx2 + 0) * wx2 * wy0;
            accumR += loadRgbTap(srcRow0, bx3 + 0) * wx3 * wy0;
            accumR += loadRgbTap(srcRow0, bx4 + 0) * wx4 * wy0;
            accumR += loadRgbTap(srcRow0, bx5 + 0) * wx5 * wy0;

            accumG += loadRgbTap(srcRow0, bx0 + 1) * wx0 * wy0;
            accumG += loadRgbTap(srcRow0, bx1 + 1) * wx1 * wy0;
            accumG += loadRgbTap(srcRow0, bx2 + 1) * wx2 * wy0;
            accumG += loadRgbTap(srcRow0, bx3 + 1) * wx3 * wy0;
            accumG += loadRgbTap(srcRow0, bx4 + 1) * wx4 * wy0;
            accumG += loadRgbTap(srcRow0, bx5 + 1) * wx5 * wy0;

            accumB += loadRgbTap(srcRow0, bx0 + 2) * wx0 * wy0;
            accumB += loadRgbTap(srcRow0, bx1 + 2) * wx1 * wy0;
            accumB += loadRgbTap(srcRow0, bx2 + 2) * wx2 * wy0;
            accumB += loadRgbTap(srcRow0, bx3 + 2) * wx3 * wy0;
            accumB += loadRgbTap(srcRow0, bx4 + 2) * wx4 * wy0;
            accumB += loadRgbTap(srcRow0, bx5 + 2) * wx5 * wy0;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy0;

            // Row 1
            accumR += loadRgbTap(srcRow1, bx0 + 0) * wx0 * wy1;
            accumR += loadRgbTap(srcRow1, bx1 + 0) * wx1 * wy1;
            accumR += loadRgbTap(srcRow1, bx2 + 0) * wx2 * wy1;
            accumR += loadRgbTap(srcRow1, bx3 + 0) * wx3 * wy1;
            accumR += loadRgbTap(srcRow1, bx4 + 0) * wx4 * wy1;
            accumR += loadRgbTap(srcRow1, bx5 + 0) * wx5 * wy1;

            accumG += loadRgbTap(srcRow1, bx0 + 1) * wx0 * wy1;
            accumG += loadRgbTap(srcRow1, bx1 + 1) * wx1 * wy1;
            accumG += loadRgbTap(srcRow1, bx2 + 1) * wx2 * wy1;
            accumG += loadRgbTap(srcRow1, bx3 + 1) * wx3 * wy1;
            accumG += loadRgbTap(srcRow1, bx4 + 1) * wx4 * wy1;
            accumG += loadRgbTap(srcRow1, bx5 + 1) * wx5 * wy1;

            accumB += loadRgbTap(srcRow1, bx0 + 2) * wx0 * wy1;
            accumB += loadRgbTap(srcRow1, bx1 + 2) * wx1 * wy1;
            accumB += loadRgbTap(srcRow1, bx2 + 2) * wx2 * wy1;
            accumB += loadRgbTap(srcRow1, bx3 + 2) * wx3 * wy1;
            accumB += loadRgbTap(srcRow1, bx4 + 2) * wx4 * wy1;
            accumB += loadRgbTap(srcRow1, bx5 + 2) * wx5 * wy1;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy1;

            // Row 2
            accumR += loadRgbTap(srcRow2, bx0 + 0) * wx0 * wy2;
            accumR += loadRgbTap(srcRow2, bx1 + 0) * wx1 * wy2;
            accumR += loadRgbTap(srcRow2, bx2 + 0) * wx2 * wy2;
            accumR += loadRgbTap(srcRow2, bx3 + 0) * wx3 * wy2;
            accumR += loadRgbTap(srcRow2, bx4 + 0) * wx4 * wy2;
            accumR += loadRgbTap(srcRow2, bx5 + 0) * wx5 * wy2;

            accumG += loadRgbTap(srcRow2, bx0 + 1) * wx0 * wy2;
            accumG += loadRgbTap(srcRow2, bx1 + 1) * wx1 * wy2;
            accumG += loadRgbTap(srcRow2, bx2 + 1) * wx2 * wy2;
            accumG += loadRgbTap(srcRow2, bx3 + 1) * wx3 * wy2;
            accumG += loadRgbTap(srcRow2, bx4 + 1) * wx4 * wy2;
            accumG += loadRgbTap(srcRow2, bx5 + 1) * wx5 * wy2;

            accumB += loadRgbTap(srcRow2, bx0 + 2) * wx0 * wy2;
            accumB += loadRgbTap(srcRow2, bx1 + 2) * wx1 * wy2;
            accumB += loadRgbTap(srcRow2, bx2 + 2) * wx2 * wy2;
            accumB += loadRgbTap(srcRow2, bx3 + 2) * wx3 * wy2;
            accumB += loadRgbTap(srcRow2, bx4 + 2) * wx4 * wy2;
            accumB += loadRgbTap(srcRow2, bx5 + 2) * wx5 * wy2;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy2;

            // Row 3
            accumR += loadRgbTap(srcRow3, bx0 + 0) * wx0 * wy3;
            accumR += loadRgbTap(srcRow3, bx1 + 0) * wx1 * wy3;
            accumR += loadRgbTap(srcRow3, bx2 + 0) * wx2 * wy3;
            accumR += loadRgbTap(srcRow3, bx3 + 0) * wx3 * wy3;
            accumR += loadRgbTap(srcRow3, bx4 + 0) * wx4 * wy3;
            accumR += loadRgbTap(srcRow3, bx5 + 0) * wx5 * wy3;

            accumG += loadRgbTap(srcRow3, bx0 + 1) * wx0 * wy3;
            accumG += loadRgbTap(srcRow3, bx1 + 1) * wx1 * wy3;
            accumG += loadRgbTap(srcRow3, bx2 + 1) * wx2 * wy3;
            accumG += loadRgbTap(srcRow3, bx3 + 1) * wx3 * wy3;
            accumG += loadRgbTap(srcRow3, bx4 + 1) * wx4 * wy3;
            accumG += loadRgbTap(srcRow3, bx5 + 1) * wx5 * wy3;

            accumB += loadRgbTap(srcRow3, bx0 + 2) * wx0 * wy3;
            accumB += loadRgbTap(srcRow3, bx1 + 2) * wx1 * wy3;
            accumB += loadRgbTap(srcRow3, bx2 + 2) * wx2 * wy3;
            accumB += loadRgbTap(srcRow3, bx3 + 2) * wx3 * wy3;
            accumB += loadRgbTap(srcRow3, bx4 + 2) * wx4 * wy3;
            accumB += loadRgbTap(srcRow3, bx5 + 2) * wx5 * wy3;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy3;

            // Row 4
            accumR += loadRgbTap(srcRow4, bx0 + 0) * wx0 * wy4;
            accumR += loadRgbTap(srcRow4, bx1 + 0) * wx1 * wy4;
            accumR += loadRgbTap(srcRow4, bx2 + 0) * wx2 * wy4;
            accumR += loadRgbTap(srcRow4, bx3 + 0) * wx3 * wy4;
            accumR += loadRgbTap(srcRow4, bx4 + 0) * wx4 * wy4;
            accumR += loadRgbTap(srcRow4, bx5 + 0) * wx5 * wy4;

            accumG += loadRgbTap(srcRow4, bx0 + 1) * wx0 * wy4;
            accumG += loadRgbTap(srcRow4, bx1 + 1) * wx1 * wy4;
            accumG += loadRgbTap(srcRow4, bx2 + 1) * wx2 * wy4;
            accumG += loadRgbTap(srcRow4, bx3 + 1) * wx3 * wy4;
            accumG += loadRgbTap(srcRow4, bx4 + 1) * wx4 * wy4;
            accumG += loadRgbTap(srcRow4, bx5 + 1) * wx5 * wy4;

            accumB += loadRgbTap(srcRow4, bx0 + 2) * wx0 * wy4;
            accumB += loadRgbTap(srcRow4, bx1 + 2) * wx1 * wy4;
            accumB += loadRgbTap(srcRow4, bx2 + 2) * wx2 * wy4;
            accumB += loadRgbTap(srcRow4, bx3 + 2) * wx3 * wy4;
            accumB += loadRgbTap(srcRow4, bx4 + 2) * wx4 * wy4;
            accumB += loadRgbTap(srcRow4, bx5 + 2) * wx5 * wy4;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy4;

            // Row 5
            accumR += loadRgbTap(srcRow5, bx0 + 0) * wx0 * wy5;
            accumR += loadRgbTap(srcRow5, bx1 + 0) * wx1 * wy5;
            accumR += loadRgbTap(srcRow5, bx2 + 0) * wx2 * wy5;
            accumR += loadRgbTap(srcRow5, bx3 + 0) * wx3 * wy5;
            accumR += loadRgbTap(srcRow5, bx4 + 0) * wx4 * wy5;
            accumR += loadRgbTap(srcRow5, bx5 + 0) * wx5 * wy5;

            accumG += loadRgbTap(srcRow5, bx0 + 1) * wx0 * wy5;
            accumG += loadRgbTap(srcRow5, bx1 + 1) * wx1 * wy5;
            accumG += loadRgbTap(srcRow5, bx2 + 1) * wx2 * wy5;
            accumG += loadRgbTap(srcRow5, bx3 + 1) * wx3 * wy5;
            accumG += loadRgbTap(srcRow5, bx4 + 1) * wx4 * wy5;
            accumG += loadRgbTap(srcRow5, bx5 + 1) * wx5 * wy5;

            accumB += loadRgbTap(srcRow5, bx0 + 2) * wx0 * wy5;
            accumB += loadRgbTap(srcRow5, bx1 + 2) * wx1 * wy5;
            accumB += loadRgbTap(srcRow5, bx2 + 2) * wx2 * wy5;
            accumB += loadRgbTap(srcRow5, bx3 + 2) * wx3 * wy5;
            accumB += loadRgbTap(srcRow5, bx4 + 2) * wx4 * wy5;
            accumB += loadRgbTap(srcRow5, bx5 + 2) * wx5 * wy5;

            accumW += (wx0 + wx1 + wx2 + wx3 + wx4 + wx5) * wy5;

            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            // Clamp to 0 to suppress negative Lanczos lobes in HDR data
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, max(0.0f, accumR * invW), max(0.0f, accumG * invW), max(0.0f, accumB * invW));
        }
    }
}

export void ispcFilterKaiserRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY    = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform int32 originY = (uniform int32)floor(srcY);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX    = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const int32 originX = (int32)floor(srcX);

            float accumR = 0.0f;
            float accumG = 0.0f;
            float accumB = 0.0f;
            float accumW = 0.0f;

            for (uniform int32 ky = -KAISER_HALF_WIDTH; ky <= KAISER_HALF_WIDTH; ++ky)
            {
                const uniform float  ty     = (float)ky / (float)KAISER_HALF_WIDTH;
                const uniform float  wy     = extract(kaiserWindow(ty, KAISER_BETA), 0);
                const uniform int32  tapY   = clamp(originY + ky, 0, source.height - 1);
                uniform const float* uniform srcRow = src + ((uniform int64)tapY * source.width * 3);

                for (uniform int32 kx = -KAISER_HALF_WIDTH; kx <= KAISER_HALF_WIDTH; ++kx)
                {
                    const uniform float tx   = (float)kx / (float)KAISER_HALF_WIDTH;
                    const uniform float wx   = extract(kaiserWindow(tx, KAISER_BETA), 0);
                    const int32         tapX = clamp(originX + kx, 0, source.width - 1);
                    const float         w    = wx * wy;

                    // consolidate tapX * 3 into base — avoids recomputing per channel
                    const int32 base = tapX * 3;

                    // no (float) cast needed — source is already float
                    accumR += loadRgbTap(srcRow, base + 0) * w;
                    accumG += loadRgbTap(srcRow, base + 1) * w;
                    accumB += loadRgbTap(srcRow, base + 2) * w;
                    accumW += w;
                }
            }

            const float invW = (accumW > 0.0001f) ? (1.0f / accumW) : 0.0f;

            // max(0) suppresses negative Kaiser sidelobe energy in HDR data
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, max(0.0f, accumR * invW), max(0.0f, accumG * invW), max(0.0f, accumB * invW));
        }
    }
}

export void ispcFilterToksvigRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform int32 sampleY      = min((uniform int32)(((uniform float)currentY + 0.5f) * scaleY), source.height - 1);
        const uniform int32 sampleYSouth = (sampleY < source.height - 1) ? sampleY + 1 : source.height - 1;

        uniform const float* uniform srcRow0 = src + ((uniform int64)sampleY * source.width * 3);
        uniform const float* uniform srcRow1 = src + ((uniform int64)sampleYSouth * source.width * 3);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const int32 sampleX     = min((int32)(((float)currentX + 0.5f) * scaleX), source.width - 1);
            const int32 sampleXEast = (sampleX < source.width - 1) ? sampleX + 1 : source.width - 1;

            // Precompute gather bases for the two X taps
            const int32 bx0 = sampleX * 3;
            const int32 bx1 = sampleXEast * 3;

            // Fetch the 4 source texels of the 2x2 footprint
            // no unpack needed — float normals are already in [-1, 1]
            const float nx0 = loadRgbTap(srcRow0, bx0 + 0);
            const float ny0 = loadRgbTap(srcRow0, bx0 + 1);
            const float nz0 = loadRgbTap(srcRow0, bx0 + 2);

            const float nx1 = loadRgbTap(srcRow0, bx1 + 0);
            const float ny1 = loadRgbTap(srcRow0, bx1 + 1);
            const float nz1 = loadRgbTap(srcRow0, bx1 + 2);

            const float nx2 = loadRgbTap(srcRow1, bx0 + 0);
            const float ny2 = loadRgbTap(srcRow1, bx0 + 1);
            const float nz2 = loadRgbTap(srcRow1, bx0 + 2);

            const float nx3 = loadRgbTap(srcRow1, bx1 + 0);
            const float ny3 = loadRgbTap(srcRow1, bx1 + 1);
            const float nz3 = loadRgbTap(srcRow1, bx1 + 2);

            // Average the 4 normals
            const float avgX = (nx0 + nx1 + nx2 + nx3) * 0.25f;
            const float avgY = (ny0 + ny1 + ny2 + ny3) * 0.25f;
            const float avgZ = (nz0 + nz1 + nz2 + nz3) * 0.25f;

            // Length of the average normal — the Toksvig "r" term
            const float r    = sqrt(avgX * avgX + avgY * avgY + avgZ * avgZ);
            const float invR = (r > 0.0001f) ? (1.0f / r) : 0.0f;

            // Renormalise the averaged normal
            const float normX = avgX * invR;
            const float normY = avgY * invR;
            const float normZ = avgZ * invR;

            // Write renormalised normal directly in [-1, 1] — no repack needed
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, normX, normY, normZ);
        }
    }
}

export void ispcFilterBicubicRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform float srcY   = ((uniform float)currentY + 0.5f) * scaleY - 0.5f;
        const uniform float floorY = floor(srcY);

        // Catmull-Rom weights and collapsed bilinear tap offsets for Y — uniform across the row
        uniform float wy[4];
        uniform float tcy[4];
        getBicubicWeights(srcY - floorY, &wy[0], &tcy[0]);

        // Resolve the 2 bilinear tap coordinates along Y (clamped to border)
        const uniform int32 tapY0 = clamp((uniform int32)(floorY + tcy[0] + 0.5f), 0, source.height - 1);
        const uniform int32 tapY1 = clamp((uniform int32)(floorY + tcy[1] + 0.5f), 0, source.height - 1);

        uniform const float* uniform srcRow0 = src + ((uniform int64)tapY0 * source.width * 3);
        uniform const float* uniform srcRow1 = src + ((uniform int64)tapY1 * source.width * 3);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const float srcX   = ((float)currentX + 0.5f) * scaleX - 0.5f;
            const float floorX = floor(srcX);

            // Catmull-Rom weights and collapsed bilinear tap offsets for X
            float wx[4];
            float tcx[4];
            getBicubicWeights(srcX - floorX, &wx[0], &tcx[0]);

            // Resolve the 2 bilinear tap coordinates along X (clamped to border)
            const int32 tapX0 = clamp((int32)(floorX + tcx[0] + 0.5f), 0, source.width - 1);
            const int32 tapX1 = clamp((int32)(floorX + tcx[1] + 0.5f), 0, source.width - 1);

            // Precompute gather bases for the 2 X taps
            const int32 bx0 = tapX0 * 3;
            const int32 bx1 = tapX1 * 3;

            // Blend the 2x2 grid using the combined cubic weights
            // no (float) cast needed — source is already float
            // Mirrors HLSL: (s0*tcx.z + s1*tcx.w)*tcy.z + (s2*tcx.z + s3*tcx.w)*tcy.w
            const float row0R = loadRgbTap(srcRow0, bx0 + 0) * tcx[2] + loadRgbTap(srcRow0, bx1 + 0) * tcx[3];
            const float row1R = loadRgbTap(srcRow1, bx0 + 0) * tcx[2] + loadRgbTap(srcRow1, bx1 + 0) * tcx[3];

            const float row0G = loadRgbTap(srcRow0, bx0 + 1) * tcx[2] + loadRgbTap(srcRow0, bx1 + 1) * tcx[3];
            const float row1G = loadRgbTap(srcRow1, bx0 + 1) * tcx[2] + loadRgbTap(srcRow1, bx1 + 1) * tcx[3];

            const float row0B = loadRgbTap(srcRow0, bx0 + 2) * tcx[2] + loadRgbTap(srcRow0, bx1 + 2) * tcx[3];
            const float row1B = loadRgbTap(srcRow1, bx0 + 2) * tcx[2] + loadRgbTap(srcRow1, bx1 + 2) * tcx[3];

            // Catmull-Rom can overshoot — clamp to 0 to suppress negative energy in HDR data
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, max(0.0f, row0R * tcy[2] + row1R * tcy[3]), max(0.0f, row0G * tcy[2] + row1G * tcy[3]), max(0.0f, row0B * tcy[2] + row1B * tcy[3]));
        }
    }
}

export void ispcFilterSharpenRgb32Float(uniform const DataSource& source, uniform DataSource& destination)
{
    uniform const float* uniform src = (uniform const float* uniform)source.data;
    uniform float* uniform dst = (uniform float* uniform)destination.data;

    const uniform float scaleX = (float)source.width / (float)destination.width;
    const uniform float scaleY = (float)source.height / (float)destination.height;

    for (uniform int32 currentY = 0; currentY < destination.height; ++currentY)
    {
        const uniform int32 sampleY      = min((uniform int32)(((uniform float)currentY + 0.5f) * scaleY), source.height - 1);
        const uniform int32 sampleYNorth = (sampleY > 0) ? sampleY - 1 : 0;
        const uniform int32 sampleYSouth = (sampleY < source.height - 1) ? sampleY + 1 : source.height - 1;

        uniform const float* uniform srcRowCenter = src + ((uniform int64)sampleY * source.width * 3);
        uniform const float* uniform srcRowNorth  = src + ((uniform int64)sampleYNorth * source.width * 3);
        uniform const float* uniform srcRowSouth  = src + ((uniform int64)sampleYSouth * source.width * 3);

        uniform float* uniform dstRow = dst + ((uniform int64)currentY * destination.width * 3);

        foreach (currentX = 0 ... destination.width)
        {
            const int32 sampleX     = min((int32)(((float)currentX + 0.5f) * scaleX), source.width - 1);
            const int32 sampleXWest = (sampleX > 0) ? sampleX - 1 : 0;
            const int32 sampleXEast = (sampleX < source.width - 1) ? sampleX + 1 : source.width - 1;

            // Precompute gather bases for the 3 X tap positions
            const int32 bxC = sampleX * 3;
            const int32 bxW = sampleXWest * 3;
            const int32 bxE = sampleXEast * 3;

            // no (float) cast needed — source is already float
            const float sharpenedR = (loadRgbTap(srcRowCenter, bxC + 0) * 5.0f) - (loadRgbTap(srcRowNorth, bxC + 0) + loadRgbTap(srcRowSouth, bxC + 0) + loadRgbTap(srcRowCenter, bxE + 0) + loadRgbTap(srcRowCenter, bxW + 0));

            const float sharpenedG = (loadRgbTap(srcRowCenter, bxC + 1) * 5.0f) - (loadRgbTap(srcRowNorth, bxC + 1) + loadRgbTap(srcRowSouth, bxC + 1) + loadRgbTap(srcRowCenter, bxE + 1) + loadRgbTap(srcRowCenter, bxW + 1));

            const float sharpenedB = (loadRgbTap(srcRowCenter, bxC + 2) * 5.0f) - (loadRgbTap(srcRowNorth, bxC + 2) + loadRgbTap(srcRowSouth, bxC + 2) + loadRgbTap(srcRowCenter, bxE + 2) + loadRgbTap(srcRowCenter, bxW + 2));

            // max(0) suppresses the unsharp mask going negative in HDR data
            const int32 dstBase = currentX * 3;
            storeRgb(dstRow, dstBase, max(0.0f, sharpenedR), max(0.0f, sharpenedG), max(0.0f, sharpenedB));
        }
    }
}