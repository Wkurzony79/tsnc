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

#include <host/tsnc_shared/tsnc_error.h>
#include <tsnc_cli_logger.h>

#include <gtest/gtest.h>

TEST(TsncCliLogger, EstimatesRemainingTime)
{
    EXPECT_EQ(tsncCliLoggerEstimateRemainingNanoseconds(0, 100, 5000000000ull), 0ull);
    EXPECT_EQ(tsncCliLoggerEstimateRemainingNanoseconds(100, 100, 5000000000ull), 0ull);
    EXPECT_EQ(tsncCliLoggerEstimateRemainingNanoseconds(25, 100, 2000000000ull), 6000000000ull);
}

TEST(TsncCliLogger, FormatsDurations)
{
    char buffer[64] = {};

    tsncCliLoggerFormatDuration(1250000000ull, buffer, sizeof(buffer));
    EXPECT_STREQ(buffer, "1.250s");

    tsncCliLoggerFormatDuration(62500000000ull, buffer, sizeof(buffer));
    EXPECT_STREQ(buffer, "1:02.500");

    tsncCliLoggerFormatDuration(3723004000000ull, buffer, sizeof(buffer));
    EXPECT_STREQ(buffer, "1:02:03.004");
}

TEST(TsncCliLogger, SilentTaskLifecycle)
{
    TsncCliLogger* logger = tsncCliLoggerCreate(true);
    ASSERT_NE(logger, nullptr);

    tsncCliLoggerWriteHeader(logger, "tsnc_test");
    tsncCliLoggerBeginTask(logger, TSNC_CLI_TASK_MODE_SPINNER, "Loading bundle");
    tsncCliLoggerUpdateTask(logger, "%s", "Reading metadata");
    tsncCliLoggerCompleteTask(logger, "%s", "3 layers");

    tsncCliLoggerBeginTask(logger, TSNC_CLI_TASK_MODE_PROGRESS, "Training");
    tsncCliLoggerUpdateProgress(logger, 150, 100);
    tsncCliLoggerCompleteTask(logger, NULL);
    tsncCliLoggerWriteOutputFile(logger, "output.tsnc");

    tsncCliLoggerDestroy(logger);
}

TEST(TsncCliLogger, SilentChecklistLifecycle)
{
    TsncCliLogger* logger = tsncCliLoggerCreate(true);
    ASSERT_NE(logger, nullptr);

    ASSERT_EQ(tsncCliLoggerBeginChecklist(logger, "Output files", 2), TSNC_OK);
    ASSERT_EQ(tsncCliLoggerAddChecklistItem(logger, 0, "output_0.png"), TSNC_OK);
    ASSERT_EQ(tsncCliLoggerAddChecklistItem(logger, 1, "output_1.png"), TSNC_OK);
    tsncCliLoggerBeginChecklistItem(logger, 0);
    tsncCliLoggerCompleteChecklistItem(logger, 0, "%s", "128x128");
    tsncCliLoggerBeginChecklistItem(logger, 1);
    tsncCliLoggerCompleteChecklistItem(logger, 1, NULL);
    tsncCliLoggerEndChecklist(logger);

    tsncCliLoggerDestroy(logger);
}