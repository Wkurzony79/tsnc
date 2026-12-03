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

#include <host/tsnc_shared/tsnc_half.h>
#include <host/tsnc_shared/tsnc_types.h>
#include <math.h>    // for powf
#include <string.h>  // for memcpy

float tsncFloat16ToFloat32(TsncFloat16 bits)
{
    uint16_t h    = bits;
    uint32_t sign = (h & 0x8000u) << 16;
    uint32_t exp  = (h & 0x7C00u) >> 10;
    uint32_t frac = (h & 0x03FFu);
    uint32_t f;

    if (exp == 0)
    {
        if (frac == 0)
        {
            f = sign;
        }
        else
        {
            float val = (float)frac / 1024.0f;
            if (sign)
                val = -val;
            return val * powf(2.0f, -14.0f);
        }
    }
    else if (exp == 0x1F)
    {
        // Inf or NaN.
        f = sign | 0x7F800000u | (frac << 13);
    }
    else
    {
        // normalized.
        uint32_t newExp  = exp + (127 - 15);
        uint32_t newFrac = frac << 13;
        f                = sign | (newExp << 23) | newFrac;
    }

    float out;
    memcpy(&out, &f, sizeof(float));
    return out;
}

TsncFloat16 tsncFloat32ToFloat16(float x)
{
    // Convert back to f16bits (round to nearest); simplified.
    float    f32 = (float)x;
    uint32_t bits;
    memcpy(&bits, &f32, 4);

    // naive pack: shift mantissa.
    uint16_t sign = (bits >> 16) & 0x8000;
    int32_t  exp  = ((bits >> 23) & 0xFF) - 127 + 15;
    uint16_t frac = (bits >> 13) & 0x3FF;

    if (exp <= 0)
    {
        exp  = 0;
        frac = 0;
    }
    else if (exp >= 31)
    {
        exp  = 31;
        frac = 0;
    }

    return sign | ((exp & 0x1F) << 10) | frac;
}
