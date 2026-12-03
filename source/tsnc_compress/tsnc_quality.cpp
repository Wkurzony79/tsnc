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

#include <host/tsnc_compress/tsnc_compress.h>
#include <host/tsnc_compress/tsnc_quality.h>
#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_error.h>

extern "C"
{
float ispcComputePsnr(const uint8_t* baseImageData, const uint8_t* referenceImageData, uint32_t width, uint32_t height, uint32_t channels);
}

TSNC_INTERFACE tsncQualityGetPsnr(const TsncCompressTexture* texture, const TsncCompressTexture* referenceTexture, float* outPsnrValue)
{
    TSNC_RETURN_ON_ERROR(texture, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(referenceTexture, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(outPsnrValue, TSNC_ERROR_NULL_POINTER);
    TSNC_RETURN_ON_ERROR(texture->description.dimensions == referenceTexture->description.dimensions, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.width == referenceTexture->description.width, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.height == referenceTexture->description.height, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.format == referenceTexture->description.format, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.mipLevels == referenceTexture->description.mipLevels, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.channelCount == referenceTexture->description.channelCount, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.channelCount > 0 && texture->description.channelCount <= TSNC_COMPRESSION_MAX_CHANNELS_PER_INPUT_IMAGE, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.valueFormat == referenceTexture->description.valueFormat, TSNC_ERROR_INVALID_ARGUMENT);
    TSNC_RETURN_ON_ERROR(texture->description.valueFormat == TSNC_VALUE_FORMAT_UINT8, TSNC_ERROR_INVALID_ARGUMENT);

    const float psnrValue = ispcComputePsnr((uint8_t*)texture->data, (uint8_t*)referenceTexture->data, texture->description.width, texture->description.height, texture->description.channelCount);

    *outPsnrValue = psnrValue;

    return TSNC_OK;
}
