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

#include <d3d12.h>

#include "gtest/gtest.h"
#include <gmock/gmock-function-mocker.h>
#include <gmock/gmock-nice-strict.h>

class TestTsncCompress : public ::testing::Test
{
public:
    void SetUp() override;

    static void SetUpTestSuite();
    static void TearDownTestSuite();

protected:
    static ID3D12Device* m_device;

    static constexpr uint32_t m_inputPathCount = 3;

    static constexpr char* m_inputPath[m_inputPathCount] = {
        TEST_DATA_DIR "default_mat_0_ref_diff.bmp",
        TEST_DATA_DIR "default_mat_0_ref_arm.bmp",
        TEST_DATA_DIR "default_mat_0_ref_norm.bmp",
    };

    static constexpr char* m_inputPathPrefilter[m_inputPathCount] = {
        TEST_DATA_DIR "default_mat_0_ref_diff_256x256.bmp",
        TEST_DATA_DIR "default_mat_0_ref_arm_256x256.bmp",
        TEST_DATA_DIR "default_mat_0_ref_norm_256x256.bmp",
    };

    struct TsncTestData
    {
        uint32_t m_imageWidth  = 0;
        uint32_t m_imageHeight = 0;
        uint32_t m_mipCount    = 1;
        uint8_t* m_imageData   = nullptr;
    };

    static TsncTestData m_testDataCompress[m_inputPathCount];
    static TsncTestData m_testDataPrefilter[m_inputPathCount];
};

ID3D12Device* TestTsncCompress::m_device = nullptr;

TestTsncCompress::TsncTestData TestTsncCompress::m_testDataCompress[m_inputPathCount]  = {};
TestTsncCompress::TsncTestData TestTsncCompress::m_testDataPrefilter[m_inputPathCount] = {};