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

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct TsncCliLogger TsncCliLogger;

typedef enum TsncCliTaskMode
{
    TSNC_CLI_TASK_MODE_SPINNER  = 0,
    TSNC_CLI_TASK_MODE_PROGRESS = 1
} TsncCliTaskMode;

TsncCliLogger* tsncCliLoggerCreate(bool silent);
void           tsncCliLoggerDestroy(TsncCliLogger* logger);

void tsncCliLoggerSetSilent(TsncCliLogger* logger, bool silent);
bool tsncCliLoggerIsInteractive(const TsncCliLogger* logger);

void tsncCliLoggerBeginTask(TsncCliLogger* logger, TsncCliTaskMode mode, const char* label);
void tsncCliLoggerUpdateTask(TsncCliLogger* logger, const char* detailFormat, ...);
void tsncCliLoggerUpdateProgress(TsncCliLogger* logger, uint32_t completedSteps, uint32_t totalSteps);
void tsncCliLoggerCompleteTask(TsncCliLogger* logger, const char* detailFormat, ...);
void tsncCliLoggerFailTask(TsncCliLogger* logger, const char* detailFormat, ...);

void tsncCliLoggerWriteStatus(TsncCliLogger* logger, const char* format, ...);
void tsncCliLoggerWriteWarning(TsncCliLogger* logger, const char* format, ...);
void tsncCliLoggerWriteError(TsncCliLogger* logger, const char* format, ...);
void tsncCliLoggerWriteOutput(TsncCliLogger* logger, const char* format, ...);
void tsncCliLoggerWriteOutputFile(TsncCliLogger* logger, const char* path);
void tsncCliLoggerWriteHeader(TsncCliLogger* logger, const char* toolName);

TsncReturnCode tsncCliLoggerBeginChecklist(TsncCliLogger* logger, const char* heading, uint32_t itemCount);
TsncReturnCode tsncCliLoggerAddChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, const char* label);
void           tsncCliLoggerBeginChecklistItem(TsncCliLogger* logger, uint32_t itemIndex);
void           tsncCliLoggerCompleteChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, const char* detailFormat, ...);
void           tsncCliLoggerFailChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, const char* detailFormat, ...);
void           tsncCliLoggerEndChecklist(TsncCliLogger* logger);

uint64_t tsncCliLoggerEstimateRemainingNanoseconds(uint32_t completedSteps, uint32_t totalSteps, uint64_t elapsedNanoseconds);
void     tsncCliLoggerFormatDuration(uint64_t durationNanoseconds, char* buffer, uint32_t bufferSize);

#ifdef __cplusplus
}
#endif