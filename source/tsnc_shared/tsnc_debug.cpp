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

#include <host/tsnc_shared/tsnc_debug.h>
#include <host/tsnc_shared/tsnc_util.h>
#include <stdarg.h>  // for va_arg
#include <stdio.h>   // for vsprintf_s
#ifdef _DEBUG
#    define WIN32_LEAN_AND_MEAN
#    include <windows.h>  // for OutputDebugStringA
#endif                    // #ifdef _DEBUG
#ifdef _DEBUG

static char s_printBuffer[1024 * 1024];

void tsncDebugLog(const char* fmt, ...)
{
    // char buffer[1024];

    va_list args;
    va_start(args, fmt);
    vsprintf_s(s_printBuffer, 1024 * 1024, fmt, args);
    va_end(args);
    OutputDebugStringA(s_printBuffer);
}
#else
// stub out on release
void tsncDebugLog(const char* fmt, ...)
{
    TSNC_UNUSED(fmt);
}
#endif  // #ifdef _DEBUG
