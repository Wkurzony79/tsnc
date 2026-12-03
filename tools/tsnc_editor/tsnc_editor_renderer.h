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

#include <Windows.h>
#include <agility/include/d3d12.h>
#include <stdint.h>

typedef struct EditorTexture
{
    ID3D12Resource*             resource;
    D3D12_CPU_DESCRIPTOR_HANDLE cpuDescriptor;
    D3D12_GPU_DESCRIPTOR_HANDLE gpuDescriptor;
    uint32_t                    width;
    uint32_t                    height;
} EditorTexture;

bool          editorRendererInitialize(HWND window);
void          editorRendererShutdown(void);
void          editorRendererBeginFrame(void);
bool          editorRendererEndFrame(const float clearColor[4]);
void          editorRendererResize(uint32_t width, uint32_t height);
bool          editorRendererIsOccluded(void);
LRESULT       editorRendererHandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
ID3D12Device* editorRendererGetDevice(void);
bool          editorRendererUploadRgba8(const void* pixels, uint32_t width, uint32_t height, EditorTexture* outTexture);
void          editorRendererReleaseTexture(EditorTexture* texture);
