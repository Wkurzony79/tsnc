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

#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_debug.h>
#include <host/tsnc_shared/tsnc_error.h>

// override for assert printing.
static TsncAssertCallback s_assertOverride = NULL;

bool tsncAssertMessage(const char* filename, int32_t lineNumber, const char* cond, const char* msg)
{
    TSNC_RETURN_ON_ERROR(filename, true);

    if (s_assertOverride)
    {
        s_assertOverride(msg);
    }
    else
    {
        if (msg)
            tsncDebugLog("[DEBUG][%s: %d]: ASSERTION FIRED: %s - %s\n", filename, lineNumber, cond, msg);
        else
            tsncDebugLog("[DEBUG][%s: %d]: ASSERTION FIRED: %s.\n", filename, lineNumber, cond);
    }

    return true;
}

void tsncAssertOverrideAssert(TsncAssertCallback callback)
{
    s_assertOverride = callback;
}
