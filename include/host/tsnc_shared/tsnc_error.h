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

#include <host/tsnc_shared/tsnc_debug.h>
#include <host/tsnc_shared/tsnc_types.h>

// NOTE: Negative return codes indicate that the operation failed.

/// The operation completed successfully.
///
/// @ingroup tsnc
#define TSNC_OK (0x00000000)

/// The operation completed, but encountered the end of a stream.
///
/// @ingroup tsnc
#define TSNC_END_OF_STREAM (0x00000001)

/// The operation completed, but no match was found.
///
/// @ingroup tsnc
#define TSNC_NO_MATCH_FOUND (0x00000002)

/// The operation failed due to out of memory conditions.
///
/// @ingroup tsnc
#define TSNC_ERROR_OUT_OF_MEMORY (0x80000001)

/// The operation failed due to a NULL pointer.
///
/// @ingroup tsnc
#define TSNC_ERROR_NULL_POINTER (0x80000002)

/// The operation failed due to out of bounds parameters.
///
/// @ingroup tsnc
#define TSNC_ERROR_OUT_OF_BOUNDS (0x80000003)

/// The operation failed due to an invalid argument.
///
/// @ingroup tsnc
#define TSNC_ERROR_INVALID_ARGUMENT (0x80000004)

/// The operation failed due to an invalid aligment.
///
/// @ingroup tsnc
#define TSNC_ERROR_INVALID_ALIGNMENT (0x80000005)

/// The operation failed due to not enough memory being supplied.
///
/// @ingroup tsnc
#define TSNC_ERROR_NOT_ENOUGH_MEMORY (0x80000006)

/// The operation failed due to an unexpected state arising.
///
/// @ingroup tsnc
#define TSNC_ERROR_UNEXPECTED_STATE (0x80000007)

/// The operation failed due to initialization not being completed.
///
/// @ingroup tsnc
#define TSNC_ERROR_NOT_INITIALIZED (0x80000008)

/// The operation failed due to an invalid data format.
///
/// @ingroup tsnc
#define TSNC_ERROR_INVALID_FORMAT (0x80000009)

/// The operation failed due to an IO error.
///
/// @ingroup tsnc
#define TSNC_ERROR_IO (0x8000000a)

/// The operation failed because a type was not supported.
///
/// @ingroup tsnc
#define TSNC_ERROR_UNSUPPORTED_TYPE (0x8000000b)

/// The operation failed because an argument was missing.
///
/// @ingroup tsnc
#define TSNC_ERROR_MISSING_ARGUMENT (0x8000000c)

/// The operation failed because too many arguments were supplied.
///
/// @ingroup tsnc
#define TSNC_ERROR_TOO_MANY_ARGUMENTS (0x8000000d)

/// The operation failed due to an error in a callback.
///
/// @ingroup tsnc
#define TSNC_ERROR_CALLBACK_ERROR (0x8000000e)

/// The operation failed because a file was not found.
///
/// @ingroup tsnc
#define TSNC_ERROR_FILE_NOT_FOUND (0x8000000f)

/// The operation failed due to an unknown command.
///
/// @ingroup tsnc
#define TSNC_ERROR_UNKNOWN_COMMAND (0x80000010)

/// The operation failed due to a duplicate command.
///
/// @ingroup tsnc
#define TSNC_ERROR_DUPLICATE_COMMAND (0x80000011)

/// The operation failed due to an error with DXIL.
///
/// @ingroup tsnc
#define TSNC_ERROR_DXIL_ERROR (0x80000013)

/// The operation failed due to an error with DX12.
///
/// @ingroup tsnc
#define TSNC_ERROR_DX12_ERROR (0x80000014)

/// The operation failed because the context was already in use.
///
/// @ingroup tsnc
#define TSNC_ERROR_CONTEXT_IN_USE (0x80000015)

/// Helper macro for returning when an error is determined.
///
/// @ingroup tsnc
#define TSNC_RETURN_ON_ERROR(cond, returnCode)                                                                     \
    if (!(cond))                                                                                                   \
    {                                                                                                              \
        tsncDebugLog("Return check (%s) failed in %s, line %d\n", TSNC_STRINGIFY(cond), __FUNCTION__, (__LINE__)); \
        return (returnCode);                                                                                       \
    }

/// Helper macro variant of the above, with additional error message.
///
/// @ingroup tsnc
#define TSNC_RETURN_ON_ERROR_MSG(cond, returnCode, msg)                                                            \
    if (!(cond))                                                                                                   \
    {                                                                                                              \
        tsncDebugLog("Return check (%s) failed in %s, line %d\n", TSNC_STRINGIFY(cond), __FUNCTION__, (__LINE__)); \
        tsncDebugLog("    Error message: %s\n", msg);                                                              \
        return (returnCode);                                                                                       \
    }
