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

#include "gtest/gtest.h"
#include <gmock/gmock-function-mocker.h>
#include <gmock/gmock-nice-strict.h>

struct TsncTextureBundle;
struct TsncDecompressionContext;

class TestTsncDecompress : public ::testing::Test
{
public:
    void SetUp() override;

    static void SetUpTestSuite();
    static void TearDownTestSuite();

protected:
    static TsncTextureBundle        m_textureBundle;
    static TsncDecompressionContext m_decompressionContext;
    inline static void*             m_fileBuffer = nullptr;
    inline static int64_t           m_fileBufferSize = 0;
};
