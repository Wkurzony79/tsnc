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

#include "tsnc_cli_logger.h"

#include "tsnc_timer.h"

#include <host/tsnc_shared/tsnc_error.h>
#include <host/tsnc_shared/tsnc_util.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>

#define TSNC_CLI_LOGGER_TEXT_CAPACITY        (512)
#define TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY   (1024)
#define TSNC_CLI_LOGGER_SPINNER_INTERVAL_MS  (80)
#define TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH   (37)
#define TSNC_CLI_LOGGER_HEADER_MINIMUM_WIDTH (80)

#define CLI_HEADER_WORDMARK_GLYPH_WIDTH  (7)
#define CLI_HEADER_WORDMARK_GLYPH_HEIGHT (6)
#define CLI_HEADER_WORDMARK_GLYPH_STRIDE (8)
#define CLI_HEADER_WORDMARK_LETTER_COUNT (4)
#define CLI_HEADER_WORDMARK_WIDTH        (CLI_HEADER_WORDMARK_GLYPH_STRIDE * CLI_HEADER_WORDMARK_LETTER_COUNT)
#define CLI_HEADER_WORDMARK_HEIGHT       (CLI_HEADER_WORDMARK_GLYPH_HEIGHT)
#define CLI_HEADER_WORDMARK_GAP          (2)
#define CLI_HEADER_WORDMARK_TOP          (2)
#define CLI_HEADER_ARTWORK_WIDTH         (TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH + CLI_HEADER_WORDMARK_GAP + CLI_HEADER_WORDMARK_WIDTH)

typedef enum TsncCliChecklistItemState
{
    TSNC_CLI_CHECKLIST_ITEM_PENDING,
    TSNC_CLI_CHECKLIST_ITEM_ACTIVE,
    TSNC_CLI_CHECKLIST_ITEM_COMPLETE,
    TSNC_CLI_CHECKLIST_ITEM_FAILED
} TsncCliChecklistItemState;

typedef struct TsncCliChecklistItem
{
    char*                     label;
    char                      detail[TSNC_CLI_LOGGER_TEXT_CAPACITY];
    COORD                     position;
    TsncCliChecklistItemState state;
} TsncCliChecklistItem;

struct TsncCliLogger
{
    HANDLE stderrHandle;
    HANDLE stdoutHandle;
    HANDLE wakeEvent;
    HANDLE workerThread;

    CRITICAL_SECTION lock;

    WORD                originalAttributes;
    CONSOLE_CURSOR_INFO originalCursorInfo;
    bool                cursorInfoAvailable;
    bool                cursorHidden;
    bool                controlHandlerRegistered;
    bool                stderrIsConsole;
    bool                stdoutIsConsole;
    bool                silent;
    bool                stopping;
    bool                taskActive;

    TsncCliTaskMode taskMode;
    char            taskLabel[TSNC_CLI_LOGGER_TEXT_CAPACITY];
    char            taskDetail[TSNC_CLI_LOGGER_TEXT_CAPACITY];
    uint32_t        spinnerFrame;
    uint32_t        completedSteps;
    uint32_t        totalSteps;
    uint32_t        previousCompletedSteps;
    TsncTimer       progressTimer;
    double          nanosecondsPerStep;
    bool            hasProgressRate;
    uint64_t        displayedEtaNanoseconds;
    uint32_t        renderedCharacterCount;

    TsncCliChecklistItem* checklistItems;
    uint32_t              checklistItemCount;
    uint32_t              checklistItemAddCount;
    uint32_t              activeChecklistItemIndex;
    bool                  checklistItemActive;
};

static const wchar_t s_spinnerFrames[]           = {L'\x280b', L'\x2819', L'\x2839', L'\x2838', L'\x283c', L'\x2834', L'\x2826', L'\x2827', L'\x2807', L'\x280f'};
static const wchar_t s_middleBlueForeground[]    = L"\x1b[38;2;0;152;217m";
static const wchar_t s_warningOrangeForeground[] = L"\x1b[38;2;255;165;0m";
static const wchar_t s_resetAttributes[]         = L"\x1b[0m";

static void* volatile s_cursorRestoreHandle = NULL;
static volatile LONG s_cursorRestoreSize    = 25;

static BOOL WINAPI restoreCursorOnConsoleControl(DWORD controlType)
{
    TSNC_UNUSED(controlType);

    HANDLE handle = (HANDLE)InterlockedCompareExchangePointer(&s_cursorRestoreHandle, NULL, NULL);
    if (handle && handle != INVALID_HANDLE_VALUE)
    {
        CONSOLE_CURSOR_INFO cursorInfo;
        cursorInfo.dwSize   = (DWORD)InterlockedCompareExchange(&s_cursorRestoreSize, 0, 0);
        cursorInfo.bVisible = TRUE;
        SetConsoleCursorInfo(handle, &cursorInfo);
    }
    return FALSE;
}

static void formatText(char* buffer, size_t bufferSize, const char* format, va_list arguments)
{
    if (!buffer || bufferSize == 0)
        return;

    buffer[0] = '\0';
    if (!format)
        return;

    vsnprintf_s(buffer, bufferSize, _TRUNCATE, format, arguments);
}

static void copyText(char* destination, size_t destinationSize, const char* source)
{
    if (!destination || destinationSize == 0)
        return;

    if (!source)
    {
        destination[0] = '\0';
        return;
    }

    strncpy_s(destination, destinationSize, source, _TRUNCATE);
}

static uint32_t convertToWide(const char* source, wchar_t* destination, uint32_t destinationCapacity)
{
    if (!destination || destinationCapacity == 0)
        return 0;

    destination[0] = L'\0';
    if (!source || source[0] == '\0')
        return 0;

    const int32_t convertedLength = MultiByteToWideChar(CP_ACP, 0, source, -1, destination, (int32_t)destinationCapacity);
    if (convertedLength <= 0)
        return 0;

    destination[destinationCapacity - 1] = L'\0';
    return (uint32_t)wcslen(destination);
}

static WORD colorWithOriginalBackground(const TsncCliLogger* logger, WORD foreground)
{
    return (WORD)((logger->originalAttributes & 0xfff0) | foreground);
}

static void writeConsoleWide(TsncCliLogger* logger, HANDLE handle, const wchar_t* text, WORD attributes)
{
    if (!text || text[0] == L'\0')
        return;

    DWORD written = 0;
    SetConsoleTextAttribute(handle, attributes);
    WriteConsoleW(handle, text, (DWORD)wcslen(text), &written, NULL);
    SetConsoleTextAttribute(handle, logger->originalAttributes);
}

static bool writeConsoleWideRaw(HANDLE handle, const wchar_t* text)
{
    DWORD       written    = 0;
    const DWORD textLength = (DWORD)wcslen(text);
    return WriteConsoleW(handle, text, textLength, &written, NULL) && written == textLength;
}

static void writeConsoleWideTrueColor(TsncCliLogger* logger, HANDLE handle, const wchar_t* text, const wchar_t* foreground, WORD fallbackAttributes)
{
    DWORD originalMode = 0;
    if (GetConsoleMode(handle, &originalMode) && SetConsoleMode(handle, originalMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
    {
        writeConsoleWideRaw(handle, foreground);
        writeConsoleWideRaw(handle, text);
        writeConsoleWideRaw(handle, s_resetAttributes);
        SetConsoleTextAttribute(handle, logger->originalAttributes);
        SetConsoleMode(handle, originalMode);
        return;
    }

    writeConsoleWide(logger, handle, text, fallbackAttributes);
}

typedef struct TsncCliLogoRun
{
    uint8_t column;
    uint8_t length;
} TsncCliLogoRun;

static const TsncCliLogoRun s_intelLogoRuns[][8] = {
    {{0, 0}},
    {{3, 2}, {0, 0}},
    {{16, 2}, {28, 2}, {0, 0}},
    {{3, 2}, {7, 6}, {14, 6}, {22, 4}, {28, 2}, {0, 0}},
    {{3, 2}, {7, 2}, {12, 2}, {16, 2}, {21, 2}, {25, 2}, {28, 2}, {0, 0}},
    {{3, 2}, {7, 2}, {12, 2}, {16, 2}, {21, 6}, {28, 2}, {0, 0}},
    {{3, 2}, {7, 2}, {12, 2}, {16, 2}, {21, 2}, {28, 2}, {0, 0}},
    {{3, 2}, {7, 2}, {12, 2}, {17, 3}, {22, 5}, {29, 5}, {0, 0}},
    {{0, 0}},
};

static const char s_wordmarkGlyphs[][CLI_HEADER_WORDMARK_GLYPH_HEIGHT][CLI_HEADER_WORDMARK_GLYPH_WIDTH + 1] = {
    {
        " ##    ",
        "###### ",
        " ##    ",
        " ##    ",
        " ##  ##",
        "  #### ",
    },
    {
        "       ",
        " ##### ",
        "##     ",
        " ####  ",
        "     ##",
        "#####  ",
    },
    {
        "       ",
        "## ##  ",
        "###  ##",
        "##   ##",
        "##   ##",
        "##   ##",
    },
    {
        "       ",
        " ##### ",
        "##     ",
        "##     ",
        "##     ",
        " ##### ",
    },
};

static_assert(CLI_HEADER_WORDMARK_LETTER_COUNT == TSNC_ARRAY_ELEMENT_COUNT(s_wordmarkGlyphs), "Wordmark glyph count must match its declared width");
static_assert(CLI_HEADER_WORDMARK_TOP + CLI_HEADER_WORDMARK_HEIGHT == TSNC_ARRAY_ELEMENT_COUNT(s_intelLogoRuns) - 1, "Wordmark must leave the bottom panel row clear");
static_assert(TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH + CLI_HEADER_WORDMARK_GAP + CLI_HEADER_WORDMARK_WIDTH <= TSNC_CLI_LOGGER_HEADER_MINIMUM_WIDTH, "Header artwork must fit the minimum console width");

static void formatHeaderPanelLine(uint32_t lineIndex, wchar_t line[TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH + 1])
{
    for (uint32_t characterIndex = 0; characterIndex < TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH; ++characterIndex)
        line[characterIndex] = L' ';
    line[TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH] = L'\0';

    for (uint32_t runIndex = 0; s_intelLogoRuns[lineIndex][runIndex].length > 0; ++runIndex)
    {
        const TsncCliLogoRun* run = &s_intelLogoRuns[lineIndex][runIndex];
        for (uint32_t blockIndex = 0; blockIndex < run->length; ++blockIndex)
            line[run->column + blockIndex] = L'\x2588';
    }

    if (lineIndex == 2)
        line[32] = L'\x00ae';
}

static bool isWordmarkGlyphCell(uint32_t column, uint32_t row)
{
    if (row >= CLI_HEADER_WORDMARK_GLYPH_HEIGHT)
        return false;

    const uint32_t letterIndex = column / CLI_HEADER_WORDMARK_GLYPH_STRIDE;
    const uint32_t glyphColumn = column % CLI_HEADER_WORDMARK_GLYPH_STRIDE;
    return letterIndex < TSNC_ARRAY_ELEMENT_COUNT(s_wordmarkGlyphs) && glyphColumn < CLI_HEADER_WORDMARK_GLYPH_WIDTH && s_wordmarkGlyphs[letterIndex][row][glyphColumn] != ' ';
}

static void formatWordmarkLine(uint32_t lineIndex, wchar_t line[CLI_HEADER_WORDMARK_WIDTH + 1])
{
    for (uint32_t column = 0; column < CLI_HEADER_WORDMARK_WIDTH; ++column)
    {
        line[column] = L' ';
        if (lineIndex >= CLI_HEADER_WORDMARK_TOP && lineIndex < CLI_HEADER_WORDMARK_TOP + CLI_HEADER_WORDMARK_GLYPH_HEIGHT && isWordmarkGlyphCell(column, lineIndex - CLI_HEADER_WORDMARK_TOP))
            line[column] = L'\x2588';
    }
    line[CLI_HEADER_WORDMARK_WIDTH] = L'\0';
}

static uint32_t interpolateColorChannel(uint32_t start, uint32_t end, uint32_t numerator, uint32_t denominator)
{
    return (start * (denominator - numerator) + end * numerator + denominator / 2) / denominator;
}

static void formatWordmarkColor(uint32_t column, uint32_t lineIndex, wchar_t* color, uint32_t colorCapacity)
{
    const uint32_t gradientRow = lineIndex - CLI_HEADER_WORDMARK_TOP;
    const uint32_t denominator = (CLI_HEADER_WORDMARK_WIDTH - 1) + (CLI_HEADER_WORDMARK_HEIGHT - 1);
    const uint32_t numerator   = column + gradientRow;
    const uint32_t red         = interpolateColorChannel(0, 0, numerator, denominator);
    const uint32_t green       = interpolateColorChannel(199, 104, numerator, denominator);
    const uint32_t blue        = interpolateColorChannel(253, 181, numerator, denominator);
    swprintf_s(color, colorCapacity, L"\x1b[38;2;%u;%u;%um", red, green, blue);
}

static void formatHeaderFooterPadding(const wchar_t* text, wchar_t spaces[CLI_HEADER_ARTWORK_WIDTH + 1])
{
    const uint32_t textLength = (uint32_t)wcslen(text);
    const uint32_t padding    = textLength < CLI_HEADER_ARTWORK_WIDTH ? (CLI_HEADER_ARTWORK_WIDTH - textLength) / 2 : 0;
    for (uint32_t column = 0; column < padding; ++column)
        spaces[column] = L' ';
}

static void writeCenteredHeaderFooterLine(TsncCliLogger* logger, const wchar_t* text, WORD attributes)
{
    wchar_t spaces[CLI_HEADER_ARTWORK_WIDTH + 1] = {};
    formatHeaderFooterPadding(text, spaces);

    writeConsoleWide(logger, logger->stderrHandle, spaces, attributes);
    writeConsoleWide(logger, logger->stderrHandle, text, attributes);
    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
}

static void writeHeaderFooter(TsncCliLogger* logger, const char* toolName)
{
    wchar_t wideToolName[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    convertToWide(toolName, wideToolName, TSNC_ARRAY_ELEMENT_COUNT(wideToolName));

    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    writeCenteredHeaderFooterLine(logger, L"Intel(R) Texture Set Neural Compression", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    writeCenteredHeaderFooterLine(logger, wideToolName, colorWithOriginalBackground(logger, FOREGROUND_GREEN | FOREGROUND_BLUE));
    writeCenteredHeaderFooterLine(logger, L"Copyright (C) 2026 Intel Corporation. All rights reserved.", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
}

static void writeTrueColorHeaderFooter(TsncCliLogger* logger, const char* toolName)
{
    wchar_t wideToolName[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    wchar_t spaces[CLI_HEADER_ARTWORK_WIDTH + 1]        = {};
    convertToWide(toolName, wideToolName, TSNC_ARRAY_ELEMENT_COUNT(wideToolName));
    formatHeaderFooterPadding(wideToolName, spaces);

    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    writeCenteredHeaderFooterLine(logger, L"Intel(R) Texture Set Neural Compression", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    writeConsoleWideRaw(logger->stderrHandle, spaces);
    writeConsoleWideRaw(logger->stderrHandle, s_middleBlueForeground);
    writeConsoleWideRaw(logger->stderrHandle, wideToolName);
    writeConsoleWideRaw(logger->stderrHandle, s_resetAttributes);
    writeConsoleWideRaw(logger->stderrHandle, L"\r\n");
    writeCenteredHeaderFooterLine(logger, L"Copyright (C) 2026 Intel Corporation. All rights reserved.", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
}

static void writePlainHeader(const char* toolName)
{
    fprintf(stderr, "\nIntel(R) Texture Set Neural Compression\n\n%s\nCopyright (C) 2026 Intel Corporation. All rights reserved.\n\n", toolName);
    fflush(stderr);
}

static bool writeTrueColorHeader(TsncCliLogger* logger, const char* toolName)
{
    DWORD originalMode = 0;
    if (!GetConsoleMode(logger->stderrHandle, &originalMode) || !SetConsoleMode(logger->stderrHandle, originalMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        return false;

    static const wchar_t* background = L"\x1b[48;2;6;30;63m";
    static const wchar_t* white      = L"\x1b[38;2;255;255;255m";
    static const wchar_t* cyan       = L"\x1b[38;2;0;199;253m";
    static const wchar_t* reset      = L"\x1b[0m";

    for (uint32_t lineIndex = 0; lineIndex < TSNC_ARRAY_ELEMENT_COUNT(s_intelLogoRuns); ++lineIndex)
    {
        wchar_t panelLine[TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH + 1];
        wchar_t wordmarkLine[CLI_HEADER_WORDMARK_WIDTH + 1];
        formatHeaderPanelLine(lineIndex, panelLine);
        formatWordmarkLine(lineIndex, wordmarkLine);

        const wchar_t* intelColor = lineIndex == 1 ? cyan : white;
        writeConsoleWideRaw(logger->stderrHandle, background);
        writeConsoleWideRaw(logger->stderrHandle, intelColor);
        writeConsoleWideRaw(logger->stderrHandle, panelLine);
        writeConsoleWideRaw(logger->stderrHandle, reset);
        writeConsoleWideRaw(logger->stderrHandle, L"  ");

        for (uint32_t column = 0; column < CLI_HEADER_WORDMARK_WIDTH; ++column)
        {
            wchar_t character[2] = {wordmarkLine[column], L'\0'};
            if (character[0] != L' ')
            {
                wchar_t color[32];
                formatWordmarkColor(column, lineIndex, color, TSNC_ARRAY_ELEMENT_COUNT(color));
                writeConsoleWideRaw(logger->stderrHandle, color);
            }
            writeConsoleWideRaw(logger->stderrHandle, character);
        }

        writeConsoleWideRaw(logger->stderrHandle, reset);
        writeConsoleWideRaw(logger->stderrHandle, L"\r\n");
    }

    writeTrueColorHeaderFooter(logger, toolName);

    SetConsoleTextAttribute(logger->stderrHandle, logger->originalAttributes);
    SetConsoleMode(logger->stderrHandle, originalMode);
    return true;
}

static void writeWin32Header(TsncCliLogger* logger)
{
    const WORD panelWhite   = BACKGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    const WORD panelCyan    = BACKGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    const WORD wordmarkBlue = colorWithOriginalBackground(logger, FOREGROUND_GREEN | FOREGROUND_BLUE);
    for (uint32_t lineIndex = 0; lineIndex < TSNC_ARRAY_ELEMENT_COUNT(s_intelLogoRuns); ++lineIndex)
    {
        wchar_t panelLine[TSNC_CLI_LOGGER_HEADER_PANEL_WIDTH + 1];
        wchar_t wordmarkLine[CLI_HEADER_WORDMARK_WIDTH + 1];
        formatHeaderPanelLine(lineIndex, panelLine);
        formatWordmarkLine(lineIndex, wordmarkLine);

        writeConsoleWide(logger, logger->stderrHandle, panelLine, lineIndex == 1 ? panelCyan : panelWhite);
        writeConsoleWide(logger, logger->stderrHandle, L"  ", logger->originalAttributes);
        writeConsoleWide(logger, logger->stderrHandle, wordmarkLine, wordmarkBlue);
        writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    }
}

static uint32_t getConsoleWidth(TsncCliLogger* logger)
{
    CONSOLE_SCREEN_BUFFER_INFO info = {};
    if (!GetConsoleScreenBufferInfo(logger->stderrHandle, &info))
        return 80;

    const int32_t width = info.srWindow.Right - info.srWindow.Left + 1;
    return width > 0 ? (uint32_t)width : 80;
}

static void updateCursorVisibilityLocked(TsncCliLogger* logger)
{
    if (!logger->cursorInfoAvailable)
        return;

    const bool shouldHideCursor = !logger->silent && (logger->taskActive || logger->checklistItemActive);
    if (shouldHideCursor == logger->cursorHidden)
        return;

    CONSOLE_CURSOR_INFO cursorInfo = logger->originalCursorInfo;
    cursorInfo.bVisible            = shouldHideCursor ? FALSE : TRUE;
    if (SetConsoleCursorInfo(logger->stderrHandle, &cursorInfo))
        logger->cursorHidden = shouldHideCursor;
}

static void appendWide(wchar_t* destination, uint32_t capacity, uint32_t* length, const wchar_t* source);

static void freeChecklistLocked(TsncCliLogger* logger)
{
    if (!logger->checklistItems)
        return;

    for (uint32_t itemIndex = 0; itemIndex < logger->checklistItemCount; ++itemIndex)
        free(logger->checklistItems[itemIndex].label);

    free(logger->checklistItems);
    logger->checklistItems           = NULL;
    logger->checklistItemCount       = 0;
    logger->checklistItemAddCount    = 0;
    logger->checklistItemActive      = false;
    logger->activeChecklistItemIndex = 0;
}

static void renderChecklistItemLocked(TsncCliLogger* logger, uint32_t itemIndex)
{
    if (!logger->stderrIsConsole || logger->silent || !logger->checklistItems || itemIndex >= logger->checklistItemAddCount)
        return;

    TsncCliChecklistItem* item = &logger->checklistItems[itemIndex];

    CONSOLE_SCREEN_BUFFER_INFO info = {};
    if (!GetConsoleScreenBufferInfo(logger->stderrHandle, &info))
        return;

    const COORD restorePosition = info.dwCursorPosition;
    const DWORD clearCount      = (DWORD)TSNC_MAX(info.dwSize.X - item->position.X, 1);
    DWORD       written         = 0;
    FillConsoleOutputCharacterW(logger->stderrHandle, L' ', clearCount, item->position, &written);
    FillConsoleOutputAttribute(logger->stderrHandle, logger->originalAttributes, clearCount, item->position, &written);
    SetConsoleCursorPosition(logger->stderrHandle, item->position);

    wchar_t marker[2] = {};
    WORD    markerColor;
    switch (item->state)
    {
    case TSNC_CLI_CHECKLIST_ITEM_ACTIVE:
        marker[0]   = s_spinnerFrames[logger->spinnerFrame % TSNC_ARRAY_ELEMENT_COUNT(s_spinnerFrames)];
        markerColor = FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        break;
    case TSNC_CLI_CHECKLIST_ITEM_COMPLETE:
        marker[0]   = L'\x2713';
        markerColor = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        break;
    case TSNC_CLI_CHECKLIST_ITEM_FAILED:
        marker[0]   = L'\x2717';
        markerColor = FOREGROUND_RED | FOREGROUND_INTENSITY;
        break;
    default:
        marker[0]   = L'\x25cb';
        markerColor = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
        break;
    }

    wchar_t  label[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
    wchar_t  detail[TSNC_CLI_LOGGER_TEXT_CAPACITY]     = {};
    wchar_t  text[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY]  = {};
    uint32_t textLength                                = 0;
    convertToWide(item->label, label, TSNC_ARRAY_ELEMENT_COUNT(label));
    convertToWide(item->detail, detail, TSNC_ARRAY_ELEMENT_COUNT(detail));
    appendWide(text, TSNC_ARRAY_ELEMENT_COUNT(text), &textLength, label);
    if (detail[0] != L'\0')
    {
        appendWide(text, TSNC_ARRAY_ELEMENT_COUNT(text), &textLength, L"  ");
        appendWide(text, TSNC_ARRAY_ELEMENT_COUNT(text), &textLength, detail);
    }

    const uint32_t maximumTextLength = info.dwSize.X > 3 ? (uint32_t)info.dwSize.X - 3 : 1;
    if (textLength > maximumTextLength)
        text[maximumTextLength] = L'\0';

    writeConsoleWide(logger, logger->stderrHandle, marker, colorWithOriginalBackground(logger, markerColor));
    writeConsoleWide(logger, logger->stderrHandle, L"  ", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, text, logger->originalAttributes);
    SetConsoleCursorPosition(logger->stderrHandle, restorePosition);
}

static void appendWide(wchar_t* destination, uint32_t capacity, uint32_t* length, const wchar_t* source)
{
    if (!destination || !length || !source || *length >= capacity - 1)
        return;

    while (*source && *length < capacity - 1)
    {
        destination[*length] = *source;
        (*length)++;
        source++;
    }
    destination[*length] = L'\0';
}

static void appendWideCharacter(wchar_t* destination, uint32_t capacity, uint32_t* length, wchar_t value)
{
    if (!destination || !length || *length >= capacity - 1)
        return;

    destination[*length] = value;
    (*length)++;
    destination[*length] = L'\0';
}

static void formatEta(uint64_t nanoseconds, wchar_t* buffer, uint32_t bufferCapacity)
{
    const uint64_t totalSeconds = (nanoseconds + 999999999ull) / 1000000000ull;
    const uint64_t hours        = totalSeconds / 3600ull;
    const uint64_t minutes      = (totalSeconds / 60ull) % 60ull;
    const uint64_t seconds      = totalSeconds % 60ull;

    if (hours > 0)
        swprintf_s(buffer, bufferCapacity, L"%llu:%02llu:%02llu", (unsigned long long)hours, (unsigned long long)minutes, (unsigned long long)seconds);
    else
        swprintf_s(buffer, bufferCapacity, L"%02llu:%02llu", (unsigned long long)minutes, (unsigned long long)seconds);
}

static uint64_t selectDisplayedEta(uint64_t displayedNanoseconds, uint64_t candidateNanoseconds)
{
    if (displayedNanoseconds == 0 || candidateNanoseconds <= displayedNanoseconds)
        return candidateNanoseconds;

    const uint64_t increase = candidateNanoseconds - displayedNanoseconds;
    return increase > displayedNanoseconds / 10 ? candidateNanoseconds : displayedNanoseconds;
}

static void buildActiveLine(TsncCliLogger* logger, wchar_t* line, uint32_t lineCapacity)
{
    wchar_t label[TSNC_CLI_LOGGER_TEXT_CAPACITY]  = {};
    wchar_t detail[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    convertToWide(logger->taskLabel, label, TSNC_ARRAY_ELEMENT_COUNT(label));
    convertToWide(logger->taskDetail, detail, TSNC_ARRAY_ELEMENT_COUNT(detail));

    uint32_t length = 0;
    appendWideCharacter(line, lineCapacity, &length, s_spinnerFrames[logger->spinnerFrame % TSNC_ARRAY_ELEMENT_COUNT(s_spinnerFrames)]);
    appendWide(line, lineCapacity, &length, L"  ");
    appendWide(line, lineCapacity, &length, label);

    if (logger->taskMode == TSNC_CLI_TASK_MODE_PROGRESS)
    {
        const uint32_t percentage  = logger->totalSteps > 0 ? (uint32_t)(((uint64_t)logger->completedSteps * 100ull) / logger->totalSteps) : 100;
        wchar_t        suffix[128] = {};
        if (logger->hasProgressRate && logger->completedSteps < logger->totalSteps)
        {
            wchar_t eta[32] = {};
            formatEta(logger->displayedEtaNanoseconds, eta, TSNC_ARRAY_ELEMENT_COUNT(eta));
            swprintf_s(suffix, L" %3u%%  %u/%u  ETA %s", percentage, logger->completedSteps, logger->totalSteps, eta);
        }
        else
        {
            swprintf_s(suffix, L" %3u%%  %u/%u  ETA --:--", percentage, logger->completedSteps, logger->totalSteps);
        }

        const uint32_t consoleWidth = getConsoleWidth(logger);
        const uint32_t suffixLength = (uint32_t)wcslen(suffix);
        uint32_t       barWidth     = 0;
        if (consoleWidth > length + suffixLength + 5)
            barWidth = consoleWidth - length - suffixLength - 5;
        barWidth = TSNC_MIN(barWidth, 40u);

        if (barWidth >= 12)
        {
            appendWide(line, lineCapacity, &length, L"  [");
            const uint32_t filledCount = logger->totalSteps > 0 ? (uint32_t)(((uint64_t)barWidth * logger->completedSteps) / logger->totalSteps) : barWidth;
            for (uint32_t barIndex = 0; barIndex < barWidth; ++barIndex)
                appendWideCharacter(line, lineCapacity, &length, barIndex < filledCount ? L'\x2588' : L'\x2591');
            appendWideCharacter(line, lineCapacity, &length, L']');
        }
        appendWide(line, lineCapacity, &length, suffix);
    }
    else if (detail[0] != L'\0')
    {
        appendWide(line, lineCapacity, &length, L"  ");
        appendWide(line, lineCapacity, &length, detail);
    }

    const uint32_t maximumLength = getConsoleWidth(logger) > 1 ? getConsoleWidth(logger) - 1 : 1;
    if (length > maximumLength)
        line[maximumLength] = L'\0';
}

static void clearActiveLineLocked(TsncCliLogger* logger)
{
    if (!logger->stderrIsConsole || logger->renderedCharacterCount == 0)
        return;

    wchar_t  spaces[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
    uint32_t count                                      = TSNC_MIN(logger->renderedCharacterCount, TSNC_ARRAY_ELEMENT_COUNT(spaces) - 1);
    for (uint32_t index = 0; index < count; ++index)
        spaces[index] = L' ';

    writeConsoleWide(logger, logger->stderrHandle, L"\r", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, spaces, logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, L"\r", logger->originalAttributes);
    logger->renderedCharacterCount = 0;
}

static void renderActiveLineLocked(TsncCliLogger* logger)
{
    if (!logger->stderrIsConsole || logger->silent || !logger->taskActive)
        return;

    wchar_t line[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
    buildActiveLine(logger, line, TSNC_ARRAY_ELEMENT_COUNT(line));

    writeConsoleWide(logger, logger->stderrHandle, L"\r", logger->originalAttributes);
    writeConsoleWideTrueColor(logger, logger->stderrHandle, line, s_middleBlueForeground, colorWithOriginalBackground(logger, FOREGROUND_GREEN | FOREGROUND_BLUE));

    const uint32_t lineLength = (uint32_t)wcslen(line);
    if (logger->renderedCharacterCount > lineLength)
    {
        wchar_t  spaces[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
        uint32_t count                                      = TSNC_MIN(logger->renderedCharacterCount - lineLength, TSNC_ARRAY_ELEMENT_COUNT(spaces) - 1);
        for (uint32_t index = 0; index < count; ++index)
            spaces[index] = L' ';
        writeConsoleWide(logger, logger->stderrHandle, spaces, logger->originalAttributes);
    }
    logger->renderedCharacterCount = lineLength;
}

static void writeTextToHandleLocked(TsncCliLogger* logger, HANDLE handle, bool handleIsConsole, FILE* stream, const char* text, WORD attributes, const wchar_t* trueColorForeground)
{
    if (!text || text[0] == '\0')
        return;

    const bool redrawTask = logger->taskActive && logger->stderrIsConsole && !logger->silent;
    if (redrawTask)
        clearActiveLineLocked(logger);

    if (handleIsConsole)
    {
        wchar_t wideText[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
        convertToWide(text, wideText, TSNC_ARRAY_ELEMENT_COUNT(wideText));
        if (trueColorForeground)
            writeConsoleWideTrueColor(logger, handle, wideText, trueColorForeground, attributes);
        else
            writeConsoleWide(logger, handle, wideText, attributes);
    }
    else
    {
        fputs(text, stream);
        fflush(stream);
    }

    if (redrawTask)
        renderActiveLineLocked(logger);
}

static void writeTaskResultLocked(TsncCliLogger* logger, bool success, const char* detail)
{
    const bool shouldWrite = success ? !logger->silent : true;
    if (!shouldWrite)
        return;

    if (!logger->stderrIsConsole)
    {
        fprintf(stderr, "%s %s", success ? "[ok]" : "[failed]", logger->taskLabel);
        if (detail && detail[0] != '\0')
            fprintf(stderr, "  %s", detail);
        fputc('\n', stderr);
        fflush(stderr);
        return;
    }

    const wchar_t marker[]                                  = {success ? L'\x2713' : L'\x2717', L'\0'};
    wchar_t       label[TSNC_CLI_LOGGER_TEXT_CAPACITY]      = {};
    wchar_t       detailWide[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    convertToWide(logger->taskLabel, label, TSNC_ARRAY_ELEMENT_COUNT(label));
    convertToWide(detail, detailWide, TSNC_ARRAY_ELEMENT_COUNT(detailWide));

    const WORD markerColor = success ? FOREGROUND_GREEN | FOREGROUND_INTENSITY : FOREGROUND_RED | FOREGROUND_INTENSITY;
    writeConsoleWide(logger, logger->stderrHandle, marker, colorWithOriginalBackground(logger, markerColor));
    writeConsoleWide(logger, logger->stderrHandle, L"  ", logger->originalAttributes);
    writeConsoleWide(logger, logger->stderrHandle, label, logger->originalAttributes);
    if (detailWide[0] != L'\0')
    {
        writeConsoleWide(logger, logger->stderrHandle, L"  ", logger->originalAttributes);
        writeConsoleWide(logger, logger->stderrHandle, detailWide, colorWithOriginalBackground(logger, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE));
    }
    writeConsoleWide(logger, logger->stderrHandle, L"\n", logger->originalAttributes);
}

static DWORD WINAPI loggerWorkerThread(void* context)
{
    TsncCliLogger* logger = (TsncCliLogger*)context;
    while (1)
    {
        WaitForSingleObject(logger->wakeEvent, TSNC_CLI_LOGGER_SPINNER_INTERVAL_MS);

        EnterCriticalSection(&logger->lock);
        if (logger->stopping)
        {
            LeaveCriticalSection(&logger->lock);
            break;
        }

        if (logger->taskActive && !logger->silent)
        {
            logger->spinnerFrame = (logger->spinnerFrame + 1) % TSNC_ARRAY_ELEMENT_COUNT(s_spinnerFrames);
            renderActiveLineLocked(logger);
        }
        else if (logger->checklistItemActive && !logger->silent)
        {
            logger->spinnerFrame = (logger->spinnerFrame + 1) % TSNC_ARRAY_ELEMENT_COUNT(s_spinnerFrames);
            renderChecklistItemLocked(logger, logger->activeChecklistItemIndex);
        }
        LeaveCriticalSection(&logger->lock);
    }
    return 0;
}

TsncCliLogger* tsncCliLoggerCreate(bool silent)
{
    TsncCliLogger* logger = (TsncCliLogger*)malloc(sizeof(TsncCliLogger));
    if (!logger)
        return NULL;
    memset(logger, 0, sizeof(TsncCliLogger));

    logger->stderrHandle = GetStdHandle(STD_ERROR_HANDLE);
    logger->stdoutHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    logger->silent       = silent;

    CONSOLE_SCREEN_BUFFER_INFO info = {};
    logger->stderrIsConsole         = logger->stderrHandle != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(logger->stderrHandle, &info);
    logger->originalAttributes      = logger->stderrIsConsole ? info.wAttributes : (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    logger->cursorInfoAvailable     = logger->stderrIsConsole && GetConsoleCursorInfo(logger->stderrHandle, &logger->originalCursorInfo);
    if (logger->cursorInfoAvailable)
    {
        logger->originalCursorInfo.bVisible = TRUE;
        SetConsoleCursorInfo(logger->stderrHandle, &logger->originalCursorInfo);
        InterlockedExchange(&s_cursorRestoreSize, (LONG)logger->originalCursorInfo.dwSize);
        InterlockedExchangePointer(&s_cursorRestoreHandle, logger->stderrHandle);
        logger->controlHandlerRegistered = SetConsoleCtrlHandler(restoreCursorOnConsoleControl, TRUE) != 0;
    }
    DWORD stdoutMode        = 0;
    logger->stdoutIsConsole = logger->stdoutHandle != INVALID_HANDLE_VALUE && GetConsoleMode(logger->stdoutHandle, &stdoutMode);

    InitializeCriticalSection(&logger->lock);
    if (logger->stderrIsConsole)
    {
        logger->wakeEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
        if (logger->wakeEvent)
            logger->workerThread = CreateThread(NULL, 0, loggerWorkerThread, logger, 0, NULL);

        if (!logger->wakeEvent || !logger->workerThread)
        {
            if (logger->workerThread)
                CloseHandle(logger->workerThread);
            if (logger->wakeEvent)
                CloseHandle(logger->wakeEvent);
            logger->workerThread    = NULL;
            logger->wakeEvent       = NULL;
            logger->stderrIsConsole = false;
        }
    }

    return logger;
}

void tsncCliLoggerDestroy(TsncCliLogger* logger)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    clearActiveLineLocked(logger);
    if (logger->checklistItemActive && logger->activeChecklistItemIndex < logger->checklistItemAddCount)
    {
        logger->checklistItems[logger->activeChecklistItemIndex].state = TSNC_CLI_CHECKLIST_ITEM_FAILED;
        renderChecklistItemLocked(logger, logger->activeChecklistItemIndex);
    }
    freeChecklistLocked(logger);
    logger->taskActive = false;
    logger->stopping   = true;
    updateCursorVisibilityLocked(logger);
    LeaveCriticalSection(&logger->lock);

    if (logger->wakeEvent)
        SetEvent(logger->wakeEvent);
    if (logger->workerThread)
        WaitForSingleObject(logger->workerThread, INFINITE);
    if (logger->workerThread)
        CloseHandle(logger->workerThread);
    if (logger->wakeEvent)
        CloseHandle(logger->wakeEvent);

    if (logger->stderrIsConsole)
        SetConsoleTextAttribute(logger->stderrHandle, logger->originalAttributes);
    if (logger->cursorInfoAvailable)
        SetConsoleCursorInfo(logger->stderrHandle, &logger->originalCursorInfo);
    if (logger->controlHandlerRegistered)
        SetConsoleCtrlHandler(restoreCursorOnConsoleControl, FALSE);
    InterlockedCompareExchangePointer(&s_cursorRestoreHandle, NULL, logger->stderrHandle);
    DeleteCriticalSection(&logger->lock);
    free(logger);
}

void tsncCliLoggerSetSilent(TsncCliLogger* logger, bool silent)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    if (silent)
        clearActiveLineLocked(logger);
    logger->silent = silent;
    updateCursorVisibilityLocked(logger);
    if (!logger->silent)
        renderActiveLineLocked(logger);
    LeaveCriticalSection(&logger->lock);
}

bool tsncCliLoggerIsInteractive(const TsncCliLogger* logger)
{
    return logger ? logger->stderrIsConsole : false;
}

void tsncCliLoggerBeginTask(TsncCliLogger* logger, TsncCliTaskMode mode, const char* label)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    clearActiveLineLocked(logger);
    logger->taskMode                = mode;
    logger->taskActive              = true;
    logger->spinnerFrame            = 0;
    logger->completedSteps          = 0;
    logger->totalSteps              = 0;
    logger->previousCompletedSteps  = 0;
    logger->nanosecondsPerStep      = 0.0;
    logger->hasProgressRate         = false;
    logger->displayedEtaNanoseconds = 0;
    tsncTimerStart(&logger->progressTimer);
    copyText(logger->taskLabel, sizeof(logger->taskLabel), label);
    logger->taskDetail[0] = '\0';
    updateCursorVisibilityLocked(logger);
    renderActiveLineLocked(logger);
    LeaveCriticalSection(&logger->lock);

    if (logger->wakeEvent)
        SetEvent(logger->wakeEvent);
}

void tsncCliLoggerUpdateTask(TsncCliLogger* logger, const char* detailFormat, ...)
{
    if (!logger)
        return;

    char    detail[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    va_list arguments;
    va_start(arguments, detailFormat);
    formatText(detail, sizeof(detail), detailFormat, arguments);
    va_end(arguments);

    EnterCriticalSection(&logger->lock);
    copyText(logger->taskDetail, sizeof(logger->taskDetail), detail);
    renderActiveLineLocked(logger);
    LeaveCriticalSection(&logger->lock);
}

void tsncCliLoggerUpdateProgress(TsncCliLogger* logger, uint32_t completedSteps, uint32_t totalSteps)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    if (completedSteps > logger->previousCompletedSteps)
    {
        const double elapsedNanoseconds = (double)tsncTimerStop(&logger->progressTimer);
        const double sampleRate         = elapsedNanoseconds / (double)(completedSteps - logger->previousCompletedSteps);
        logger->nanosecondsPerStep      = logger->hasProgressRate ? logger->nanosecondsPerStep * 0.75 + sampleRate * 0.25 : sampleRate;
        logger->hasProgressRate         = true;
        logger->previousCompletedSteps  = completedSteps;
        tsncTimerStart(&logger->progressTimer);
    }
    logger->completedSteps = TSNC_MIN(completedSteps, totalSteps);
    logger->totalSteps     = totalSteps;
    if (logger->hasProgressRate)
    {
        const uint64_t remainingSteps   = totalSteps - logger->completedSteps;
        const uint64_t candidateEta     = (uint64_t)(logger->nanosecondsPerStep * (double)remainingSteps);
        logger->displayedEtaNanoseconds = selectDisplayedEta(logger->displayedEtaNanoseconds, candidateEta);
    }
    renderActiveLineLocked(logger);
    LeaveCriticalSection(&logger->lock);
}

static void finishTask(TsncCliLogger* logger, bool success, const char* detail)
{
    if (!logger)
    {
        if (!success && detail && detail[0] != '\0')
            fprintf(stderr, "[failed] %s\n", detail);
        return;
    }

    EnterCriticalSection(&logger->lock);
    clearActiveLineLocked(logger);
    logger->taskActive = false;
    updateCursorVisibilityLocked(logger);
    writeTaskResultLocked(logger, success, detail);
    LeaveCriticalSection(&logger->lock);
}

void tsncCliLoggerCompleteTask(TsncCliLogger* logger, const char* detailFormat, ...)
{
    char    detail[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    va_list arguments;
    va_start(arguments, detailFormat);
    formatText(detail, sizeof(detail), detailFormat, arguments);
    va_end(arguments);
    finishTask(logger, true, detail);
}

void tsncCliLoggerFailTask(TsncCliLogger* logger, const char* detailFormat, ...)
{
    char    detail[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    va_list arguments;
    va_start(arguments, detailFormat);
    formatText(detail, sizeof(detail), detailFormat, arguments);
    va_end(arguments);
    finishTask(logger, false, detail);
}

static void writeFormatted(TsncCliLogger* logger, HANDLE handle, bool handleIsConsole, FILE* stream, WORD attributes, const wchar_t* trueColorForeground, bool suppressWhenSilent, const char* format, va_list arguments)
{
    char text[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    formatText(text, sizeof(text), format, arguments);

    if (!logger)
    {
        fputs(text, stream);
        fflush(stream);
        return;
    }
    if (suppressWhenSilent && logger->silent)
        return;

    EnterCriticalSection(&logger->lock);
    writeTextToHandleLocked(logger, handle, handleIsConsole, stream, text, attributes, trueColorForeground);
    LeaveCriticalSection(&logger->lock);
}

void tsncCliLoggerWriteStatus(TsncCliLogger* logger, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const WORD attributes = logger ? logger->originalAttributes : 0;
    writeFormatted(logger, logger ? logger->stderrHandle : NULL, logger ? logger->stderrIsConsole : false, stderr, attributes, NULL, true, format, arguments);
    va_end(arguments);
}

void tsncCliLoggerWriteWarning(TsncCliLogger* logger, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const WORD attributes = logger ? colorWithOriginalBackground(logger, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY) : 0;
    writeFormatted(logger, logger ? logger->stderrHandle : NULL, logger ? logger->stderrIsConsole : false, stderr, attributes, s_warningOrangeForeground, true, format, arguments);
    va_end(arguments);
}

void tsncCliLoggerWriteError(TsncCliLogger* logger, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const WORD attributes = logger ? colorWithOriginalBackground(logger, FOREGROUND_RED | FOREGROUND_INTENSITY) : 0;
    writeFormatted(logger, logger ? logger->stderrHandle : NULL, logger ? logger->stderrIsConsole : false, stderr, attributes, NULL, false, format, arguments);
    va_end(arguments);
}

void tsncCliLoggerWriteOutput(TsncCliLogger* logger, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const WORD attributes = logger ? logger->originalAttributes : 0;
    writeFormatted(logger, logger ? logger->stdoutHandle : NULL, logger ? logger->stdoutIsConsole : false, stdout, attributes, NULL, false, format, arguments);
    va_end(arguments);
}

void tsncCliLoggerWriteOutputFile(TsncCliLogger* logger, const char* path)
{
    if (!path)
        return;

    if (!logger)
    {
        fprintf(stdout, "    [ok] %s\n", path);
        fflush(stdout);
        return;
    }

    EnterCriticalSection(&logger->lock);

    const bool redrawTask = logger->taskActive && logger->stderrIsConsole && !logger->silent;
    if (redrawTask)
        clearActiveLineLocked(logger);

    if (logger->stdoutIsConsole)
    {
        wchar_t widePath[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
        convertToWide(path, widePath, TSNC_ARRAY_ELEMENT_COUNT(widePath));

        writeConsoleWide(logger, logger->stdoutHandle, L"    ", logger->originalAttributes);
        writeConsoleWide(logger, logger->stdoutHandle, L"\x2713", colorWithOriginalBackground(logger, FOREGROUND_GREEN | FOREGROUND_INTENSITY));
        writeConsoleWide(logger, logger->stdoutHandle, L"  ", logger->originalAttributes);
        writeConsoleWide(logger, logger->stdoutHandle, widePath, colorWithOriginalBackground(logger, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE));
        writeConsoleWide(logger, logger->stdoutHandle, L"\r\n", logger->originalAttributes);
    }
    else
    {
        fprintf(stdout, "    [ok] %s\n", path);
        fflush(stdout);
    }

    if (redrawTask)
        renderActiveLineLocked(logger);

    LeaveCriticalSection(&logger->lock);
}

void tsncCliLoggerWriteHeader(TsncCliLogger* logger, const char* toolName)
{
    if (!toolName)
        return;

    if (!logger)
    {
        writePlainHeader(toolName);
        return;
    }

    if (logger->silent)
        return;

    EnterCriticalSection(&logger->lock);
    if (logger->stderrIsConsole && getConsoleWidth(logger) >= TSNC_CLI_LOGGER_HEADER_MINIMUM_WIDTH)
    {
        writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
        if (!writeTrueColorHeader(logger, toolName))
        {
            writeWin32Header(logger);
            writeHeaderFooter(logger, toolName);
        }
    }
    else
    {
        writePlainHeader(toolName);
    }
    LeaveCriticalSection(&logger->lock);
}

TsncReturnCode tsncCliLoggerBeginChecklist(TsncCliLogger* logger, const char* heading, uint32_t itemCount)
{
    if (!logger)
        return TSNC_OK;
    TSNC_RETURN_ON_ERROR(itemCount > 0, TSNC_ERROR_INVALID_ARGUMENT);

    EnterCriticalSection(&logger->lock);
    freeChecklistLocked(logger);
    logger->checklistItems = (TsncCliChecklistItem*)malloc((size_t)itemCount * sizeof(TsncCliChecklistItem));
    if (!logger->checklistItems)
    {
        LeaveCriticalSection(&logger->lock);
        return TSNC_ERROR_OUT_OF_MEMORY;
    }

    memset(logger->checklistItems, 0, (size_t)itemCount * sizeof(TsncCliChecklistItem));
    logger->checklistItemCount = itemCount;

    if (logger->stderrIsConsole && !logger->silent && heading)
    {
        wchar_t headingText[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
        convertToWide(heading, headingText, TSNC_ARRAY_ELEMENT_COUNT(headingText));
        writeConsoleWide(logger, logger->stderrHandle, headingText, logger->originalAttributes);
        writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    }
    LeaveCriticalSection(&logger->lock);
    return TSNC_OK;
}

TsncReturnCode tsncCliLoggerAddChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, const char* label)
{
    if (!logger)
        return TSNC_OK;
    TSNC_RETURN_ON_ERROR(label, TSNC_ERROR_NULL_POINTER);

    EnterCriticalSection(&logger->lock);
    if (!logger->checklistItems || itemIndex != logger->checklistItemAddCount || itemIndex >= logger->checklistItemCount)
    {
        LeaveCriticalSection(&logger->lock);
        return TSNC_ERROR_INVALID_ARGUMENT;
    }

    TsncCliChecklistItem* item = &logger->checklistItems[itemIndex];
    const size_t          size = strlen(label) + 1;
    item->label                = (char*)malloc(size);
    if (!item->label)
    {
        LeaveCriticalSection(&logger->lock);
        return TSNC_ERROR_OUT_OF_MEMORY;
    }
    memcpy(item->label, label, size);
    item->state = TSNC_CLI_CHECKLIST_ITEM_PENDING;

    if (logger->stderrIsConsole && !logger->silent)
    {
        CONSOLE_SCREEN_BUFFER_INFO info = {};
        GetConsoleScreenBufferInfo(logger->stderrHandle, &info);
        item->position = info.dwCursorPosition;
        logger->checklistItemAddCount++;
        renderChecklistItemLocked(logger, itemIndex);
        writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    }
    else
    {
        logger->checklistItemAddCount++;
    }

    LeaveCriticalSection(&logger->lock);
    return TSNC_OK;
}

void tsncCliLoggerBeginChecklistItem(TsncCliLogger* logger, uint32_t itemIndex)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    if (logger->checklistItems && itemIndex < logger->checklistItemAddCount)
    {
        logger->checklistItems[itemIndex].state = TSNC_CLI_CHECKLIST_ITEM_ACTIVE;
        logger->activeChecklistItemIndex        = itemIndex;
        logger->checklistItemActive             = true;
        logger->spinnerFrame                    = 0;
        updateCursorVisibilityLocked(logger);
        renderChecklistItemLocked(logger, itemIndex);
    }
    LeaveCriticalSection(&logger->lock);

    if (logger->wakeEvent)
        SetEvent(logger->wakeEvent);
}

static void finishChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, bool success, const char* detail)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    if (logger->checklistItems && itemIndex < logger->checklistItemAddCount)
    {
        TsncCliChecklistItem* item = &logger->checklistItems[itemIndex];
        copyText(item->detail, sizeof(item->detail), detail);
        item->state = success ? TSNC_CLI_CHECKLIST_ITEM_COMPLETE : TSNC_CLI_CHECKLIST_ITEM_FAILED;

        if (logger->stderrIsConsole && !logger->silent)
        {
            renderChecklistItemLocked(logger, itemIndex);
        }
        else if (logger->stderrIsConsole && !success)
        {
            wchar_t label[TSNC_CLI_LOGGER_WIDE_TEXT_CAPACITY] = {};
            wchar_t detail[TSNC_CLI_LOGGER_TEXT_CAPACITY]     = {};
            convertToWide(item->label, label, TSNC_ARRAY_ELEMENT_COUNT(label));
            convertToWide(item->detail, detail, TSNC_ARRAY_ELEMENT_COUNT(detail));
            writeConsoleWide(logger, logger->stderrHandle, L"\x2717", colorWithOriginalBackground(logger, FOREGROUND_RED | FOREGROUND_INTENSITY));
            writeConsoleWide(logger, logger->stderrHandle, L"  ", logger->originalAttributes);
            writeConsoleWide(logger, logger->stderrHandle, label, logger->originalAttributes);
            if (detail[0] != L'\0')
            {
                writeConsoleWide(logger, logger->stderrHandle, L"  ", logger->originalAttributes);
                writeConsoleWide(logger, logger->stderrHandle, detail, logger->originalAttributes);
            }
            writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
        }
        else if (!logger->silent || !success)
        {
            fprintf(stderr, "%s %s", success ? "[ok]" : "[failed]", item->label);
            if (item->detail[0] != '\0')
                fprintf(stderr, "  %s", item->detail);
            fputc('\n', stderr);
            fflush(stderr);
        }

        if (logger->checklistItemActive && logger->activeChecklistItemIndex == itemIndex)
        {
            logger->checklistItemActive = false;
            updateCursorVisibilityLocked(logger);
        }
    }
    LeaveCriticalSection(&logger->lock);
}

void tsncCliLoggerCompleteChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, const char* detailFormat, ...)
{
    char    detail[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    va_list arguments;
    va_start(arguments, detailFormat);
    formatText(detail, sizeof(detail), detailFormat, arguments);
    va_end(arguments);
    finishChecklistItem(logger, itemIndex, true, detail);
}

void tsncCliLoggerFailChecklistItem(TsncCliLogger* logger, uint32_t itemIndex, const char* detailFormat, ...)
{
    char    detail[TSNC_CLI_LOGGER_TEXT_CAPACITY] = {};
    va_list arguments;
    va_start(arguments, detailFormat);
    formatText(detail, sizeof(detail), detailFormat, arguments);
    va_end(arguments);
    finishChecklistItem(logger, itemIndex, false, detail);
}

void tsncCliLoggerEndChecklist(TsncCliLogger* logger)
{
    if (!logger)
        return;

    EnterCriticalSection(&logger->lock);
    if (logger->stderrIsConsole && !logger->silent && logger->checklistItems)
        writeConsoleWide(logger, logger->stderrHandle, L"\r\n", logger->originalAttributes);
    freeChecklistLocked(logger);
    updateCursorVisibilityLocked(logger);
    LeaveCriticalSection(&logger->lock);
}

uint64_t tsncCliLoggerEstimateRemainingNanoseconds(uint32_t completedSteps, uint32_t totalSteps, uint64_t elapsedNanoseconds)
{
    if (completedSteps == 0 || completedSteps >= totalSteps)
        return 0;

    const uint64_t remainingSteps = totalSteps - completedSteps;
    return (uint64_t)(((long double)elapsedNanoseconds * remainingSteps) / completedSteps);
}

void tsncCliLoggerFormatDuration(uint64_t durationNanoseconds, char* buffer, uint32_t bufferSize)
{
    if (!buffer || bufferSize == 0)
        return;

    const uint64_t totalMilliseconds = durationNanoseconds / 1000000ull;
    const uint64_t hours             = totalMilliseconds / 3600000ull;
    const uint64_t minutes           = (totalMilliseconds / 60000ull) % 60ull;
    const uint64_t seconds           = (totalMilliseconds / 1000ull) % 60ull;
    const uint64_t milliseconds      = totalMilliseconds % 1000ull;

    if (hours > 0)
        snprintf(buffer, bufferSize, "%llu:%02llu:%02llu.%03llu", (unsigned long long)hours, (unsigned long long)minutes, (unsigned long long)seconds, (unsigned long long)milliseconds);
    else if (minutes > 0)
        snprintf(buffer, bufferSize, "%llu:%02llu.%03llu", (unsigned long long)minutes, (unsigned long long)seconds, (unsigned long long)milliseconds);
    else
        snprintf(buffer, bufferSize, "%llu.%03llus", (unsigned long long)seconds, (unsigned long long)milliseconds);
    buffer[bufferSize - 1] = '\0';
}