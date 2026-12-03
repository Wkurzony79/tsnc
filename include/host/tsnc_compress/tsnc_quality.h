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

#include <host/tsnc_shared/tsnc_types.h>

TSNC_FORWARD_DECLARE_STRUCT(TsncCompressTexture);

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Calculate the PSNR value for a texture relative to a reference input.
///
/// This function supports only <c>TSNC_VALUE_FORMAT_UINT8</c> textures.
///
/// @param [in]  texture                 A pointer to a <c>TsncCompressTexture</c> structure.
/// @param [in]  referenceTexture        A pointer to a <c>TsncCompressTexture</c> structure which will be used as the reference for PSNR computation.
/// @param [out] outPsnrValue            A pointer to a <c>float</c> which will be written with the computed PSNR value.
///
/// @retval
/// TSNC_OK                             The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             The operation failed because <c>texture</c>, <c>referenceTexture</c> or <c>outPsnrValue</c>was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         The operation failed because <c>texture</c> and <c>referenceTexture</c> do not have similar descriptions.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncQualityGetPsnr(const TsncCompressTexture* texture, const TsncCompressTexture* referenceTexture, float* outPsnrValue);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
