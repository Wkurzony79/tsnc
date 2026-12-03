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

export uniform float ispcComputePsnr(
    uniform uint8 baseImageData[],
    uniform uint8 referenceImageData[],
    uniform uint32 width,
    uniform uint32 height,
    uniform uint32 channels)
{
    uniform uint64 sampleCount = (uniform uint64)width * (uniform uint64)height * (uniform uint64)channels;
    varying double laneError = 0.0;

    foreach (i = 0 ... sampleCount)
    {
        int32 diff = (int32)baseImageData[i] - (int32)referenceImageData[i];
        laneError += (double)(diff * diff);
    }

    uniform double totalError = reduce_add(laneError);
    uniform double mse = totalError / (double)sampleCount;

    if (mse <= 0.0)
    {
        return -1.0f;
    }

    uniform double ratio = (255.0 * 255.0) / mse;
    uniform double psnr = 10.0 * log(ratio) * 0.4342944819032518;

    return (float)psnr;
}
