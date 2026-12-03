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
#include <tsnc_command_line.h>

#include <gtest/gtest.h>

typedef struct CommandLineTestContext
{
    bool        forceOverwrite;
    const char* outputPath;
} CommandLineTestContext;

static TsncReturnCode forceOverwriteCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(argumentCount);
    TSNC_UNUSED(arguments);
    ((CommandLineTestContext*)userContext)->forceOverwrite = true;
    return TSNC_OK;
}

static TsncReturnCode outputCallback(void* userContext, int32_t argumentCount, const TsncArgument* arguments)
{
    TSNC_UNUSED(argumentCount);
    ((CommandLineTestContext*)userContext)->outputPath = arguments[0].value.pathValue;
    return TSNC_OK;
}

static const TsncCommandLineArgumentSpecification s_pathArgument[] = {{TSNC_ARG_PATH, "path"}};

static const TsncCommandLineDefinition s_commands[] = {
    {"force", "f", NULL, 0, TSNC_COMMAND_LINE_ONCE, forceOverwriteCallback, "Force overwrite."},
    {"output", "O", s_pathArgument, 1, TSNC_COMMAND_LINE_ONCE, outputCallback, "Output path."},
};

TEST(TsncCommandLineTest, AcceptsTrailingZeroArgumentLongCommand)
{
    const char* argv[] = {"--output", "out.tsnc", "--force"};

    CommandLineTestContext context = {};
    EXPECT_EQ(tsncCommandLineParse(TSNC_ARRAY_ELEMENT_COUNT(argv), argv, s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands), &context), TSNC_OK);
    EXPECT_STREQ(context.outputPath, "out.tsnc");
    EXPECT_TRUE(context.forceOverwrite);
}

TEST(TsncCommandLineTest, AcceptsTrailingZeroArgumentShortCommand)
{
    const char* argv[] = {"--output", "out.tsnc", "-f"};

    CommandLineTestContext context = {};
    EXPECT_EQ(tsncCommandLineParse(TSNC_ARRAY_ELEMENT_COUNT(argv), argv, s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands), &context), TSNC_OK);
    EXPECT_STREQ(context.outputPath, "out.tsnc");
    EXPECT_TRUE(context.forceOverwrite);
}

TEST(TsncCommandLineTest, RejectsTrailingCommandWithMissingArgument)
{
    const char* argv[] = {"--force", "--output"};

    CommandLineTestContext context = {};
    EXPECT_EQ(tsncCommandLineParse(TSNC_ARRAY_ELEMENT_COUNT(argv), argv, s_commands, TSNC_ARRAY_ELEMENT_COUNT(s_commands), &context), TSNC_ERROR_MISSING_ARGUMENT);
}

TEST(TsncCommandLineTest, RejectsDuplicateShortCommandDefinitions)
{
    const TsncCommandLineDefinition commands[] = {
        {"first", "D", NULL, 0, TSNC_COMMAND_LINE_ONCE, forceOverwriteCallback, "First command."},
        {"second", "D", s_pathArgument, 1, TSNC_COMMAND_LINE_ONCE, outputCallback, "Second command."},
    };
    const char* argv[] = {"-D"};

    CommandLineTestContext context = {};
    EXPECT_EQ(tsncCommandLineParse(TSNC_ARRAY_ELEMENT_COUNT(argv), argv, commands, TSNC_ARRAY_ELEMENT_COUNT(commands), &context), TSNC_ERROR_DUPLICATE_COMMAND);
    EXPECT_FALSE(context.forceOverwrite);
}

TEST(TsncCommandLineTest, RejectsDuplicateLongCommandDefinitions)
{
    const TsncCommandLineDefinition commands[] = {
        {"duplicate", "F", NULL, 0, TSNC_COMMAND_LINE_ONCE, forceOverwriteCallback, "First command."},
        {"duplicate", "O", s_pathArgument, 1, TSNC_COMMAND_LINE_ONCE, outputCallback, "Second command."},
    };
    const char* argv[] = {"--duplicate"};

    CommandLineTestContext context = {};
    EXPECT_EQ(tsncCommandLineParse(TSNC_ARRAY_ELEMENT_COUNT(argv), argv, commands, TSNC_ARRAY_ELEMENT_COUNT(commands), &context), TSNC_ERROR_DUPLICATE_COMMAND);
    EXPECT_FALSE(context.forceOverwrite);
}

TEST(TsncCommandLineTest, AcceptsCommandsWithoutShortNames)
{
    const TsncCommandLineDefinition commands[] = {
        {"force", NULL, NULL, 0, TSNC_COMMAND_LINE_ONCE, forceOverwriteCallback, "Force overwrite."},
        {"output", NULL, s_pathArgument, 1, TSNC_COMMAND_LINE_ONCE, outputCallback, "Output path."},
    };
    const char* argv[] = {"--output", "out.tsnc", "--force"};

    CommandLineTestContext context = {};
    EXPECT_EQ(tsncCommandLineParse(TSNC_ARRAY_ELEMENT_COUNT(argv), argv, commands, TSNC_ARRAY_ELEMENT_COUNT(commands), &context), TSNC_OK);
    EXPECT_STREQ(context.outputPath, "out.tsnc");
    EXPECT_TRUE(context.forceOverwrite);
}

TEST(TsncCommandLineTest, AllowsNewOutputFileWithoutPrompt)
{
    bool overwriteAll = false;
    bool shouldWrite  = false;

    EXPECT_EQ(tsncCommandLineConfirmOutputFileOverwrite("tsnc_missing_output_file.tmp", &overwriteAll, &shouldWrite), TSNC_OK);
    EXPECT_FALSE(overwriteAll);
    EXPECT_TRUE(shouldWrite);
}

TEST(TsncCommandLineTest, OverwriteAllBypassesPrompt)
{
    bool overwriteAll = true;
    bool shouldWrite  = false;

    EXPECT_EQ(tsncCommandLineConfirmOutputFileOverwrite(__FILE__, &overwriteAll, &shouldWrite), TSNC_OK);
    EXPECT_TRUE(overwriteAll);
    EXPECT_TRUE(shouldWrite);
}

TEST(TsncCommandLineTest, FileOverwriteRejectsNullArguments)
{
    bool overwriteAll = false;
    bool shouldWrite  = false;

    EXPECT_EQ(tsncCommandLineConfirmOutputFileOverwrite(NULL, &overwriteAll, &shouldWrite), TSNC_ERROR_NULL_POINTER);
    EXPECT_EQ(tsncCommandLineConfirmOutputFileOverwrite("output.tmp", NULL, &shouldWrite), TSNC_ERROR_NULL_POINTER);
    EXPECT_EQ(tsncCommandLineConfirmOutputFileOverwrite("output.tmp", &overwriteAll, NULL), TSNC_ERROR_NULL_POINTER);
}