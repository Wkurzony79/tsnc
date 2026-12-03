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

/// A define indicating the maximum path length we can support.
///
/// @ingroup tsnc
#define TSNC_MAX_PATH (4096)

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

typedef enum TsncArgumentType
{
    TSNC_ARG_STRING,
    TSNC_ARG_PATH,
    TSNC_ARG_INT,
    TSNC_ARG_FLOAT,
    TSNC_ARG_BOOL
} TsncArgumentType;

typedef struct TsncArgument
{
    TsncArgumentType type;

    union
    {
        const char* stringValue;
        const char* pathValue;
        int32_t     intValue;
        bool        boolValue;
        float       floatValue;
    } value;
} TsncArgument;

typedef enum TsncCommandMultiplicity
{
    TSNC_COMMAND_LINE_ONCE,
    TSNC_COMMAND_LINE_REPEATABLE
} TsncCommandMultiplicity;

typedef TsncReturnCode (*TsncCommandCallback)(void* userContext, int32_t argumentCount, const TsncArgument* arguments);

typedef struct
{
    TsncArgumentType type;
    const char*      name;
} TsncCommandLineArgumentSpecification;

typedef struct
{
    const char*                                 longName;
    const char*                                 shortName;
    const TsncCommandLineArgumentSpecification* argumentSpecs;
    int32_t                                     argumentCount;
    TsncCommandMultiplicity                     multiplicity;
    TsncCommandCallback                         callback;
    const char*                                 help;
} TsncCommandLineDefinition;

typedef struct TsncOutputCollisionCheck
{
    uint32_t collisionCount;
    bool     forceOverwrite;
} TsncOutputCollisionCheck;

TsncReturnCode tsncCommandLineParse(int32_t argc, const char** argv, const TsncCommandLineDefinition* commands, int32_t commandCount, void* userContext);

void tsncCommandLinePrintUsage(const char* programName, const TsncCommandLineDefinition* commands, int32_t commandCount);

const char* tsncCommandLineParseResultToString(TsncReturnCode result);

void           tsncCommandLineCheckOutputCollision(TsncOutputCollisionCheck* check, const char* outputPath);
TsncReturnCode tsncCommandLineConfirmOverwrite(const TsncOutputCollisionCheck* check);
TsncReturnCode tsncCommandLineConfirmOutputFileOverwrite(const char* outputPath, bool* overwriteAll, bool* outShouldWrite);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
