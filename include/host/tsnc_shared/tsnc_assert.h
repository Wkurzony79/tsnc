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

/// Callback for override printing of assert handler.
///
/// @param [in]  msg                A pointer to string containing the assertion message.
///
/// @ingroup tsnc
typedef void (*TsncAssertCallback)(const char* msg);

/// Built-in assert message handler.
///
/// @param [in]  filename           The filename where the assertion was placed.
/// @param [in]  lineNumber         The line number where the assertion was placed.
/// @param [in]  cond               A pointer to a string containing the condition that was evaluated.
/// @param [in]  msg                A pointer to a string containing the message.
///
/// @returns
/// The boolean value indicating if the assertion was triggered.
///
/// @ingroup tsnc
bool tsncAssertMessage(const char* filename, int32_t lineNumber, const char* cond, const char* msg);

/// Override the printing features of the built-in assert handler.
///
/// @ingroup tsnc
void tsncAssertOverrideAssert(TsncAssertCallback callback);

/// A static assertion.
///
/// @param [in]  x              The parameter to evaluate at compile time.
///
/// @ingroup tsnc
#define TSNC_STATIC_ASSERT(x) static_assert(x);

// Assertion macros.
#if defined(_DEBUG) && _DEBUG != 0
#    define TSNC_NOT_IMPLEMENTED() TSNC_ASSERT_MSG(false, "Not implemented.")

#    define TSNC_ASSERT(x)                                                              \
        do                                                                              \
        {                                                                               \
            if (!(x) && tsncAssertMessage(__FILE__, __LINE__, TSNC_STRINGIFY(x), NULL)) \
            {                                                                           \
                TSNC_DEBUG_BREAK();                                                     \
            }                                                                           \
        }                                                                               \
        while (0)
#    define TSNC_ASSERT_MSG(x, msg)                                                    \
        do                                                                             \
        {                                                                              \
            if (!(x) && tsncAssertMessage(__FILE__, __LINE__, TSNC_STRINGIFY(x), msg)) \
            {                                                                          \
                TSNC_DEBUG_BREAK();                                                    \
            }                                                                          \
        }                                                                              \
        while (0)
#else
// Stub the macros for RELEASE builds.
#    define TSNC_NOT_IMPLEMENTED()
#    define TSNC_ASSERT(x)
#    define TSNC_ASSERT_MSG(x, msg)
#endif  // #if _DEBUG
