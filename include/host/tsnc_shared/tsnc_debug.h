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
#include <host/tsnc_shared/tsnc_util.h>

#ifdef _DEBUG
#    define TSNC_DEBUG_BREAK() __debugbreak()
#else
#    define TSNC_DEBUG_BREAK()
#endif

/// A function to log a string to the TTY.
///
/// @param [in]  log           The format string.
///
/// @ingroup tsnc
void tsncDebugLog(const char* fmt, ...);

// Helper macros for logging entry and exits to functions
#define TSNC_LOG_ENTER() tsncDebugLog(">>> [ENTER] %s()\n", __FUNCTION__)
#define TSNC_LOG_EXIT()  tsncDebugLog("<<< [EXIT]  %s(...)\n", __FUNCTION__)
