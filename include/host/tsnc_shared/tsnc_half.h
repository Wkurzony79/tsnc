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

/// A typedef for a 16bit floating point value.
///
/// @ingroup tsnc
typedef uint16_t TsncFloat16;

#ifdef __cplusplus
extern "C"
{
#endif

/// Convert from a 16-bit float into a 32-bit float.
///
/// @param [in]  x                      The 16-bit floating point value.
///
/// @returns
/// A 32-bit floating point value.
///
/// @ingroup tsnc
float tsncFloat16ToFloat32(TsncFloat16 x);

/// Convert from a 32-bit float into a 16-bit float.
///
/// @param [in]  x                      The 32-bit floating point value.
///
/// @returns
/// A 16-bit floating point value
///
/// @ingroup tsnc
TsncFloat16 tsncFloat32ToFloat16(float x);

#ifdef __cplusplus
}
#endif
