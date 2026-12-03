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

static inline uint32 expand5To8(uint32 value)
{
    return (value << 3) | (value >> 2);
}

static inline uint32 expand6To8(uint32 value)
{
    return (value << 2) | (value >> 4);
}

static inline uint32 packRgba8(uint32 r, uint32 g, uint32 b, uint32 a)
{
    return r | (g << 8) | (b << 16) | (a << 24);
}

static inline uniform TsncColorRgba8 expandRgb565(uniform uint16_t color)
{
    uniform TsncColorRgba8 out;
    uniform uint8_t r5 = (uint8_t)((color >> 11) & 0x1f);
    uniform uint8_t g6 = (uint8_t)((color >> 5) & 0x3f);
    uniform uint8_t b5 = (uint8_t)(color & 0x1f);

    out.r = (uint8_t)((r5 << 3) | (r5 >> 2));
    out.g = (uint8_t)((g6 << 2) | (g6 >> 4));
    out.b = (uint8_t)((b5 << 3) | (b5 >> 2));
    out.a = 255;

    return out;
}

static inline uint32 selectPaletteColor(
    uint32 code,
    uint32 p0,
    uint32 p1,
    uint32 p2,
    uint32 p3)
{
#if ISPC_MINOR_VERSION < 28
	return (varying uint32)(select(code == 0, (varying int32)p0,
           select(code == 1, (varying int32)p1,
           select(code == 2, (varying int32)p2, (varying int32)p3))));
#else
    return select(code == 0, p0,
           select(code == 1, p1,
           select(code == 2, p2, p3)));
#endif
}

static inline uniform uint32 packRgba8Uniform(
    uniform uint32 r,
    uniform uint32 g,
    uniform uint32 b,
    uniform uint32 a)
{
    return r | (g << 8) | (b << 16) | (a << 24);
}

static inline uint32 divideBc1ColorByThree(uint32 value)
{
    // BC1 interpolation numerators are in [0, 765]. This is exact over that range.
    return (value * 683) >> 11;
}

static inline void storeBc1Row(
    uniform uint32 uniform outPixels[],
    uint32 base,
    uint32 value0,
    uint32 value1,
    uint32 value2,
    uint32 value3)
{
#if TARGET_WIDTH == 8
    if (lanemask() == 0xff)
    {
        uniform const uint32 uniformBase = extract(base, 0);
        soa_to_aos4(
            (int32)value0,
            (int32)value1,
            (int32)value2,
            (int32)value3,
            (uniform int32* uniform)&outPixels[uniformBase]);
        return;
    }
#endif

    // Each active tail lane writes one contiguous four-pixel block.
#pragma ignore warning(perf)
    outPixels[base + 0] = value0;
#pragma ignore warning(perf)
    outPixels[base + 1] = value1;
#pragma ignore warning(perf)
    outPixels[base + 2] = value2;
#pragma ignore warning(perf)
    outPixels[base + 3] = value3;
}

static void decodeBc1Block(
    const TsncBc1Block uniform block[],
    uniform uint32 uniform outPixels[])
{
    uniform const TsncColorRgba8 e0 = expandRgb565(block->color0);
    uniform const TsncColorRgba8 e1 = expandRgb565(block->color1);
    uniform const uint32 indices = block->indices;
    uniform const bool fourColorMode = (block->color0 > block->color1);
    uniform const uint32 p0 = packRgba8Uniform(e0.r, e0.g, e0.b, 255);
    uniform const uint32 p1 = packRgba8Uniform(e1.r, e1.g, e1.b, 255);
    uniform uint32 p2;
    uniform uint32 p3;

    if (fourColorMode)
    {
        p2 = packRgba8Uniform(
            (2 * (uniform uint32)e0.r + (uniform uint32)e1.r) / 3,
            (2 * (uniform uint32)e0.g + (uniform uint32)e1.g) / 3,
            (2 * (uniform uint32)e0.b + (uniform uint32)e1.b) / 3,
            255);
        p3 = packRgba8Uniform(
            ((uniform uint32)e0.r + 2 * (uniform uint32)e1.r) / 3,
            ((uniform uint32)e0.g + 2 * (uniform uint32)e1.g) / 3,
            ((uniform uint32)e0.b + 2 * (uniform uint32)e1.b) / 3,
            255);
    }
    else
    {
        p2 = packRgba8Uniform(
            ((uniform uint32)e0.r + (uniform uint32)e1.r) >> 1,
            ((uniform uint32)e0.g + (uniform uint32)e1.g) >> 1,
            ((uniform uint32)e0.b + (uniform uint32)e1.b) >> 1,
            255);
        p3 = packRgba8Uniform(0, 0, 0, 255);
    }

    foreach (i = 0 ... 16)
    {
        varying const uint32 code = (indices >> (i * 2)) & 3;
        outPixels[i] = selectPaletteColor(code, p0, p1, p2, p3);
    }
}

export void ispcDecodeBc1Block(
    const TsncBc1Block uniform block[],
    uniform uint32 uniform outPixels[])
{
    decodeBc1Block(block, outPixels);
}

export void ispcDecodeBc1Image(
    const TsncBc1Block uniform blocks[],
    uniform uint32 uniform outPixels[],
    uniform uint32 width,
    uniform uint32 height,
    uniform uint32 blocksWide,
    uniform uint32 blocksHigh,
    uniform uint32 stride)
{
    uniform uint32 fullBlocksWide = width >> 2;
    uniform uint32 fullBlocksHigh = height >> 2;

    for (uniform uint32 blockY = 0; blockY < fullBlocksHigh; ++blockY)
    {
        foreach (blockX = 0 ... fullBlocksWide)
        {
            uint32 blockIndex = blockY * blocksWide + blockX;

            uint32 dstX = blockX << 2;
            uniform uint32 dstY = blockY << 2;

            // The host TsncBc1Block exposes these same eight bytes through its uint64 value member.
            uint64 blockValue = ((uniform const uint64*)blocks)[blockIndex];
            uint32 color0 = (uint32)(blockValue & 0xffff);
            uint32 color1 = (uint32)((blockValue >> 16) & 0xffff);
            uint32 indices = (uint32)(blockValue >> 32);

            uint32 r0 = expand5To8((color0 >> 11) & 31);
            uint32 g0 = expand6To8((color0 >> 5) & 63);
            uint32 b0 = expand5To8(color0 & 31);

            uint32 r1 = expand5To8((color1 >> 11) & 31);
            uint32 g1 = expand6To8((color1 >> 5) & 63);
            uint32 b1 = expand5To8(color1 & 31);

            uint32 p0 = packRgba8(r0, g0, b0, 255);
            uint32 p1 = packRgba8(r1, g1, b1, 255);

            uint32 p2;
            uint32 p3;

            if (color0 > color1)
            {
                p2 = packRgba8(
                    divideBc1ColorByThree(2 * r0 + r1),
                    divideBc1ColorByThree(2 * g0 + g1),
                    divideBc1ColorByThree(2 * b0 + b1),
                    255);

                p3 = packRgba8(
                    divideBc1ColorByThree(2 * r1 + r0),
                    divideBc1ColorByThree(2 * g1 + g0),
                    divideBc1ColorByThree(2 * b1 + b0),
                    255);
            }
            else
            {
                p2 = packRgba8(
                    (r0 + r1) >> 1,
                    (g0 + g1) >> 1,
                    (b0 + b1) >> 1,
                    255);

                p3 =    0;
            }

            for (uniform uint32 py = 0; py < 4; ++py)
            {
                uniform uint32 rowShift = py * 8;
                uint32 rowBase = (dstY + py) * stride + dstX;

                uint32 code0 = (indices >> (rowShift + 0)) & 3;
                uint32 code1 = (indices >> (rowShift + 2)) & 3;
                uint32 code2 = (indices >> (rowShift + 4)) & 3;
                uint32 code3 = (indices >> (rowShift + 6)) & 3;

                storeBc1Row(
                    outPixels,
                    rowBase,
                    selectPaletteColor(code0, p0, p1, p2, p3),
                    selectPaletteColor(code1, p0, p1, p2, p3),
                    selectPaletteColor(code2, p0, p1, p2, p3),
                    selectPaletteColor(code3, p0, p1, p2, p3));
            }
        }
    }
}
