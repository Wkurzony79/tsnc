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

#include "tsnc_editor_document.h"
#include "tsnc_editor_renderer.h"
#include "tsnc_editor_ui.h"

#include <imgui_impl_win32.h>
#include <shellapi.h>

static HWND      s_window;
static EditorUi* s_ui;

static LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (editorRendererHandleMessage(window, message, wParam, lParam))
        return TRUE;

    switch (message)
    {
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED)
            editorRendererResize((uint32_t)LOWORD(lParam), (uint32_t)HIWORD(lParam));
        return 0;
    case WM_DPICHANGED:
    {
        const RECT* suggestedRectangle = (const RECT*)lParam;
        SetWindowPos(window,
                     NULL,
                     suggestedRectangle->left,
                     suggestedRectangle->top,
                     suggestedRectangle->right - suggestedRectangle->left,
                     suggestedRectangle->bottom - suggestedRectangle->top,
                     SWP_NOACTIVATE | SWP_NOZORDER);
        return 0;
    }
    case WM_DROPFILES:
    {
        HDROP      drop      = (HDROP)wParam;
        const UINT pathCount = DragQueryFileA(drop, UINT_MAX, NULL, 0);
        char       path[EDITOR_PATH_CAPACITY];
        for (UINT pathIndex = 0; pathIndex < pathCount; ++pathIndex)
        {
            if (DragQueryFileA(drop, pathIndex, path, EDITOR_PATH_CAPACITY) > 0)
                editorUiSubmitDroppedPath(s_ui, path);
        }
        DragFinish(drop);
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    ImGui_ImplWin32_EnableDpiAwareness();
    const float dpiScale = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));

    WNDCLASSEXW windowClass   = {};
    windowClass.cbSize        = sizeof(WNDCLASSEXW);
    windowClass.style         = CS_CLASSDC;
    windowClass.lpfnWndProc   = windowProcedure;
    windowClass.hInstance     = instance;
    windowClass.hCursor       = LoadCursor(NULL, IDC_ARROW);
    windowClass.lpszClassName = L"EditorWindow";
    if (!RegisterClassExW(&windowClass))
        return 1;

    MONITORINFO monitorInfo = {};
    monitorInfo.cbSize      = sizeof(MONITORINFO);
    GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &monitorInfo);
    const int32_t workWidth     = monitorInfo.rcWork.right - monitorInfo.rcWork.left;
    const int32_t workHeight    = monitorInfo.rcWork.bottom - monitorInfo.rcWork.top;
    const int32_t desiredWidth  = (int32_t)(1440.0f * dpiScale);
    const int32_t desiredHeight = (int32_t)(900.0f * dpiScale);
    const int32_t windowWidth   = TSNC_MIN(desiredWidth, workWidth);
    const int32_t windowHeight  = TSNC_MIN(desiredHeight, workHeight);
    const int32_t windowX       = monitorInfo.rcWork.left + (workWidth - windowWidth) / 2;
    const int32_t windowY       = monitorInfo.rcWork.top + (workHeight - windowHeight) / 2;

    s_window = CreateWindowW(windowClass.lpszClassName, L"TSNC Editor", WS_OVERLAPPEDWINDOW, windowX, windowY, windowWidth, windowHeight, NULL, NULL, instance, NULL);
    if (!s_window || !editorRendererInitialize(s_window))
    {
        if (s_window)
            DestroyWindow(s_window);
        UnregisterClassW(windowClass.lpszClassName, instance);
        return 1;
    }

    EditorDocument document;
    editorDocumentInitialize(&document, editorRendererGetDevice());
    s_ui = editorUiCreate(&document, s_window);
    if (!s_ui)
    {
        editorDocumentShutdown(&document);
        editorRendererShutdown();
        DestroyWindow(s_window);
        UnregisterClassW(windowClass.lpszClassName, instance);
        return 1;
    }

    DragAcceptFiles(s_window, TRUE);
    ShowWindow(s_window, showCommand);
    UpdateWindow(s_window);

    bool done = false;
    while (!done)
    {
        MSG message;
        while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            if (message.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;
        if (editorRendererIsOccluded())
        {
            Sleep(10);
            continue;
        }

        editorRendererBeginFrame();
        editorUiDraw(s_ui);
        const float clearColor[4] = {0.025f, 0.031f, 0.035f, 1.0f};
        if (!editorRendererEndFrame(clearColor))
            done = true;
    }

    editorDocumentShutdown(&document);
    editorUiDestroy(s_ui);
    s_ui = NULL;
    editorRendererShutdown();
    DestroyWindow(s_window);
    UnregisterClassW(windowClass.lpszClassName, instance);
    return 0;
}
