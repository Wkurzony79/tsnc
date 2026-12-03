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

#include "tsnc_editor_renderer.h"

#include <agility/include/d3dx12.h>
#include <dxgi1_6.h>
#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <imgui_impl_win32.h>
#include <string.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

extern "C"
{
__declspec(dllexport) extern const UINT  D3D12SDKVersion = D3D12_SDK_VERSION;
__declspec(dllexport) extern const char* D3D12SDKPath    = ".\\D3D12\\";
}

#define EDITOR_FRAME_COUNT      (2)
#define EDITOR_BACKBUFFER_COUNT (2)
#define EDITOR_SRV_COUNT        (256)

typedef struct RendererFrameContext
{
    ID3D12CommandAllocator* commandAllocator;
    uint64_t                fenceValue;
} RendererFrameContext;

static HWND                        s_window;
static RendererFrameContext        s_frames[EDITOR_FRAME_COUNT];
static uint32_t                    s_frameIndex;
static ID3D12Device*               s_device;
static ID3D12DescriptorHeap*       s_rtvHeap;
static ID3D12DescriptorHeap*       s_srvHeap;
static ID3D12CommandQueue*         s_commandQueue;
static ID3D12GraphicsCommandList*  s_commandList;
static ID3D12Fence*                s_fence;
static HANDLE                      s_fenceEvent;
static uint64_t                    s_lastFenceValue;
static IDXGISwapChain3*            s_swapChain;
static HANDLE                      s_swapChainWaitableObject;
static bool                        s_swapChainOccluded;
static ID3D12Resource*             s_renderTargets[EDITOR_BACKBUFFER_COUNT];
static D3D12_CPU_DESCRIPTOR_HANDLE s_renderTargetDescriptors[EDITOR_BACKBUFFER_COUNT];
static uint32_t                    s_srvIncrement;
static bool                        s_srvUsed[EDITOR_SRV_COUNT];

static void waitForPendingOperations(void)
{
    if (!s_commandQueue || !s_fence)
        return;

    const uint64_t fenceValue = ++s_lastFenceValue;
    if (SUCCEEDED(s_commandQueue->Signal(s_fence, fenceValue)) && s_fence->GetCompletedValue() < fenceValue)
    {
        s_fence->SetEventOnCompletion(fenceValue, s_fenceEvent);
        WaitForSingleObject(s_fenceEvent, INFINITE);
    }
}

static bool allocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* outCpu, D3D12_GPU_DESCRIPTOR_HANDLE* outGpu)
{
    if (!outCpu || !outGpu || !s_srvHeap)
        return false;

    for (uint32_t index = 0; index < EDITOR_SRV_COUNT; ++index)
    {
        if (s_srvUsed[index])
            continue;

        s_srvUsed[index] = true;
        *outCpu          = s_srvHeap->GetCPUDescriptorHandleForHeapStart();
        *outGpu          = s_srvHeap->GetGPUDescriptorHandleForHeapStart();
        outCpu->ptr += (size_t)index * s_srvIncrement;
        outGpu->ptr += (size_t)index * s_srvIncrement;
        return true;
    }

    return false;
}

static void freeDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpuDescriptor)
{
    if (!cpuDescriptor.ptr || !s_srvHeap)
        return;

    const D3D12_CPU_DESCRIPTOR_HANDLE heapStart  = s_srvHeap->GetCPUDescriptorHandleForHeapStart();
    const size_t                      byteOffset = cpuDescriptor.ptr - heapStart.ptr;
    const uint32_t                    index      = (uint32_t)(byteOffset / s_srvIncrement);
    if (index < EDITOR_SRV_COUNT)
        s_srvUsed[index] = false;
}

static void imguiAllocateDescriptor(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* outCpu, D3D12_GPU_DESCRIPTOR_HANDLE* outGpu)
{
    const bool allocated = allocateDescriptor(outCpu, outGpu);
    IM_ASSERT(allocated);
}

static void imguiFreeDescriptor(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE)
{
    freeDescriptor(cpu);
}

static void releaseRenderTargets(void)
{
    waitForPendingOperations();
    for (uint32_t index = 0; index < EDITOR_BACKBUFFER_COUNT; ++index)
    {
        if (s_renderTargets[index])
        {
            s_renderTargets[index]->Release();
            s_renderTargets[index] = NULL;
        }
    }
}

static bool createRenderTargets(void)
{
    for (uint32_t index = 0; index < EDITOR_BACKBUFFER_COUNT; ++index)
    {
        if (FAILED(s_swapChain->GetBuffer(index, IID_PPV_ARGS(&s_renderTargets[index]))))
            return false;
        s_device->CreateRenderTargetView(s_renderTargets[index], NULL, s_renderTargetDescriptors[index]);
    }
    return true;
}

static RendererFrameContext* waitForNextFrame(void)
{
    RendererFrameContext* frame = &s_frames[s_frameIndex % EDITOR_FRAME_COUNT];
    if (s_fence->GetCompletedValue() < frame->fenceValue)
    {
        s_fence->SetEventOnCompletion(frame->fenceValue, s_fenceEvent);
        HANDLE waitObjects[2] = {s_swapChainWaitableObject, s_fenceEvent};
        WaitForMultipleObjects(2, waitObjects, TRUE, INFINITE);
    }
    else
    {
        WaitForSingleObject(s_swapChainWaitableObject, INFINITE);
    }
    return frame;
}

bool editorRendererInitialize(HWND window)
{
    s_window = window;

#if defined(_DEBUG)
    ID3D12Debug* debug = NULL;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
    {
        debug->EnableDebugLayer();
        debug->Release();
    }
#endif

    if (FAILED(D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&s_device))))
        return false;

    D3D12_DESCRIPTOR_HEAP_DESC rtvDescription = {};
    rtvDescription.Type                       = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvDescription.NumDescriptors             = EDITOR_BACKBUFFER_COUNT;
    if (FAILED(s_device->CreateDescriptorHeap(&rtvDescription, IID_PPV_ARGS(&s_rtvHeap))))
        return false;

    const uint32_t              rtvIncrement = s_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle    = s_rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (uint32_t index = 0; index < EDITOR_BACKBUFFER_COUNT; ++index)
    {
        s_renderTargetDescriptors[index] = rtvHandle;
        rtvHandle.ptr += rtvIncrement;
    }

    D3D12_DESCRIPTOR_HEAP_DESC srvDescription = {};
    srvDescription.Type                       = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvDescription.NumDescriptors             = EDITOR_SRV_COUNT;
    srvDescription.Flags                      = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(s_device->CreateDescriptorHeap(&srvDescription, IID_PPV_ARGS(&s_srvHeap))))
        return false;
    s_srvIncrement = s_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    D3D12_COMMAND_QUEUE_DESC queueDescription = {};
    queueDescription.Type                     = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(s_device->CreateCommandQueue(&queueDescription, IID_PPV_ARGS(&s_commandQueue))))
        return false;

    for (uint32_t index = 0; index < EDITOR_FRAME_COUNT; ++index)
    {
        if (FAILED(s_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&s_frames[index].commandAllocator))))
            return false;
    }

    if (FAILED(s_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, s_frames[0].commandAllocator, NULL, IID_PPV_ARGS(&s_commandList))))
        return false;
    if (FAILED(s_commandList->Close()))
        return false;

    if (FAILED(s_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&s_fence))))
        return false;
    s_fenceEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!s_fenceEvent)
        return false;

    IDXGIFactory5* factory = NULL;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
        return false;

    DXGI_SWAP_CHAIN_DESC1 swapChainDescription = {};
    swapChainDescription.BufferCount           = EDITOR_BACKBUFFER_COUNT;
    swapChainDescription.Format                = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDescription.Flags                 = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    swapChainDescription.BufferUsage           = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDescription.SampleDesc.Count      = 1;
    swapChainDescription.SwapEffect            = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDescription.Scaling               = DXGI_SCALING_STRETCH;

    IDXGISwapChain1* swapChain = NULL;
    HRESULT          result    = factory->CreateSwapChainForHwnd(s_commandQueue, window, &swapChainDescription, NULL, NULL, &swapChain);
    if (SUCCEEDED(result))
        result = swapChain->QueryInterface(IID_PPV_ARGS(&s_swapChain));
    if (swapChain)
        swapChain->Release();
    factory->Release();
    if (FAILED(result))
        return false;

    s_swapChain->SetMaximumFrameLatency(EDITOR_BACKBUFFER_COUNT);
    s_swapChainWaitableObject = s_swapChain->GetFrameLatencyWaitableObject();
    if (!createRenderTargets())
        return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigDpiScaleFonts = true;

    ImGui::StyleColorsDark();
    ImGuiStyle& style               = ImGui::GetStyle();
    style.WindowRounding            = 3.0f;
    style.ChildRounding             = 3.0f;
    style.FrameRounding             = 3.0f;
    style.TabRounding               = 3.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.063f, 0.071f, 1.0f);
    style.Colors[ImGuiCol_Header]   = ImVec4(0.10f, 0.34f, 0.34f, 1.0f);
    style.Colors[ImGuiCol_Button]   = ImVec4(0.08f, 0.38f, 0.37f, 1.0f);

    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX12_InitInfo initInfo = {};
    initInfo.Device                  = s_device;
    initInfo.CommandQueue            = s_commandQueue;
    initInfo.NumFramesInFlight       = EDITOR_FRAME_COUNT;
    initInfo.RTVFormat               = DXGI_FORMAT_R8G8B8A8_UNORM;
    initInfo.DSVFormat               = DXGI_FORMAT_UNKNOWN;
    initInfo.SrvDescriptorHeap       = s_srvHeap;
    initInfo.SrvDescriptorAllocFn    = imguiAllocateDescriptor;
    initInfo.SrvDescriptorFreeFn     = imguiFreeDescriptor;
    return ImGui_ImplDX12_Init(&initInfo);
}

void editorRendererShutdown(void)
{
    waitForPendingOperations();
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    releaseRenderTargets();
    if (s_swapChain)
    {
        s_swapChain->Release();
        s_swapChain = NULL;
    }
    if (s_swapChainWaitableObject)
    {
        CloseHandle(s_swapChainWaitableObject);
        s_swapChainWaitableObject = NULL;
    }
    for (uint32_t index = 0; index < EDITOR_FRAME_COUNT; ++index)
    {
        if (s_frames[index].commandAllocator)
        {
            s_frames[index].commandAllocator->Release();
            s_frames[index].commandAllocator = NULL;
        }
    }
    if (s_commandList)
        s_commandList->Release();
    if (s_commandQueue)
        s_commandQueue->Release();
    if (s_rtvHeap)
        s_rtvHeap->Release();
    if (s_srvHeap)
        s_srvHeap->Release();
    if (s_fence)
        s_fence->Release();
    if (s_fenceEvent)
        CloseHandle(s_fenceEvent);
    if (s_device)
        s_device->Release();

    s_commandList  = NULL;
    s_commandQueue = NULL;
    s_rtvHeap      = NULL;
    s_srvHeap      = NULL;
    s_fence        = NULL;
    s_fenceEvent   = NULL;
    s_device       = NULL;
}

void editorRendererBeginFrame(void)
{
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

bool editorRendererEndFrame(const float clearColor[4])
{
    ImGui::Render();

    RendererFrameContext* frame           = waitForNextFrame();
    const uint32_t        backBufferIndex = s_swapChain->GetCurrentBackBufferIndex();
    frame->commandAllocator->Reset();
    s_commandList->Reset(frame->commandAllocator, NULL);

    D3D12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(s_renderTargets[backBufferIndex], D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    s_commandList->ResourceBarrier(1, &barrier);
    s_commandList->ClearRenderTargetView(s_renderTargetDescriptors[backBufferIndex], clearColor, 0, NULL);
    s_commandList->OMSetRenderTargets(1, &s_renderTargetDescriptors[backBufferIndex], FALSE, NULL);
    s_commandList->SetDescriptorHeaps(1, &s_srvHeap);
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), s_commandList);

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(s_renderTargets[backBufferIndex], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    s_commandList->ResourceBarrier(1, &barrier);
    s_commandList->Close();
    s_commandQueue->ExecuteCommandLists(1, (ID3D12CommandList* const*)&s_commandList);

    const uint64_t fenceValue = s_lastFenceValue + 1;
    if (FAILED(s_commandQueue->Signal(s_fence, fenceValue)))
        return false;
    s_lastFenceValue  = fenceValue;
    frame->fenceValue = fenceValue;

    const HRESULT presentResult = s_swapChain->Present(1, 0);
    s_swapChainOccluded         = presentResult == DXGI_STATUS_OCCLUDED;
    s_frameIndex++;
    return true;
}

void editorRendererResize(uint32_t width, uint32_t height)
{
    if (!s_device || !s_swapChain || width == 0 || height == 0)
        return;

    releaseRenderTargets();
    DXGI_SWAP_CHAIN_DESC1 description = {};
    s_swapChain->GetDesc1(&description);
    if (SUCCEEDED(s_swapChain->ResizeBuffers(0, width, height, description.Format, description.Flags)))
        createRenderTargets();
}

bool editorRendererIsOccluded(void)
{
    if (s_swapChainOccluded && s_swapChain->Present(0, DXGI_PRESENT_TEST) != DXGI_STATUS_OCCLUDED)
        s_swapChainOccluded = false;
    return s_swapChainOccluded || IsIconic(s_window);
}

LRESULT editorRendererHandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam);
}

ID3D12Device* editorRendererGetDevice(void)
{
    return s_device;
}

bool editorRendererUploadRgba8(const void* pixels, uint32_t width, uint32_t height, EditorTexture* outTexture)
{
    if (!pixels || !width || !height || !outTexture)
        return false;

    editorRendererReleaseTexture(outTexture);
    if (!allocateDescriptor(&outTexture->cpuDescriptor, &outTexture->gpuDescriptor))
        return false;

    D3D12_RESOURCE_DESC textureDescription = {};
    textureDescription.Dimension           = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    textureDescription.Width               = width;
    textureDescription.Height              = height;
    textureDescription.DepthOrArraySize    = 1;
    textureDescription.MipLevels           = 1;
    textureDescription.Format              = DXGI_FORMAT_R8G8B8A8_UNORM;
    textureDescription.SampleDesc.Count    = 1;
    textureDescription.Layout              = D3D12_TEXTURE_LAYOUT_UNKNOWN;

    const CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);
    if (FAILED(s_device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &textureDescription, D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&outTexture->resource))))
    {
        freeDescriptor(outTexture->cpuDescriptor);
        memset(outTexture, 0, sizeof(EditorTexture));
        return false;
    }

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint  = {};
    uint64_t                           uploadSize = 0;
    s_device->GetCopyableFootprints(&textureDescription, 0, 1, 0, &footprint, NULL, NULL, &uploadSize);

    ID3D12Resource*               upload = NULL;
    const CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
    const CD3DX12_RESOURCE_DESC   uploadDescription = CD3DX12_RESOURCE_DESC::Buffer(uploadSize);
    if (FAILED(s_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &uploadDescription, D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&upload))))
    {
        editorRendererReleaseTexture(outTexture);
        return false;
    }

    uint8_t* mapped = NULL;
    upload->Map(0, NULL, (void**)&mapped);
    for (uint32_t row = 0; row < height; ++row)
        memcpy(mapped + footprint.Offset + (size_t)row * footprint.Footprint.RowPitch, (const uint8_t*)pixels + (size_t)row * width * 4, (size_t)width * 4);
    upload->Unmap(0, NULL);

    waitForPendingOperations();
    s_frames[0].commandAllocator->Reset();
    s_commandList->Reset(s_frames[0].commandAllocator, NULL);

    D3D12_TEXTURE_COPY_LOCATION source      = {};
    source.pResource                        = upload;
    source.Type                             = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    source.PlacedFootprint                  = footprint;
    D3D12_TEXTURE_COPY_LOCATION destination = {};
    destination.pResource                   = outTexture->resource;
    destination.Type                        = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    s_commandList->CopyTextureRegion(&destination, 0, 0, 0, &source, NULL);

    D3D12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(outTexture->resource, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    s_commandList->ResourceBarrier(1, &barrier);
    s_commandList->Close();
    s_commandQueue->ExecuteCommandLists(1, (ID3D12CommandList* const*)&s_commandList);
    waitForPendingOperations();
    upload->Release();

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDescription = {};
    srvDescription.Shader4ComponentMapping         = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDescription.Format                          = DXGI_FORMAT_R8G8B8A8_UNORM;
    srvDescription.ViewDimension                   = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDescription.Texture2D.MipLevels             = 1;
    s_device->CreateShaderResourceView(outTexture->resource, &srvDescription, outTexture->cpuDescriptor);
    outTexture->width  = width;
    outTexture->height = height;
    return true;
}

void editorRendererReleaseTexture(EditorTexture* texture)
{
    if (!texture)
        return;
    if (texture->resource)
    {
        waitForPendingOperations();
        texture->resource->Release();
    }
    freeDescriptor(texture->cpuDescriptor);
    memset(texture, 0, sizeof(EditorTexture));
}
