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

// This sample demonstrates how to use a TSNC texture bundle in D3D12:
//
// 1. Load a .tsnc file into CPU memory.
// 2. Create a TsncTextureBundle from that memory.
// 3. Query bundle metadata needed for shader compilation.
// 4. Upload latent surfaces as shader-readable textures.
// 5. Upload network weights and biases as shader-readable buffers.
// 6. Fill a constant buffer with layer dimensions and activation metadata.
// 7. Draw a fullscreen quad whose pixel shader reconstructs the texture.

#include "d3dx12.h"

#include <d3d12.h>           // Agility SDK header
#include <d3d12sdklayers.h>  // Agility SDK layers
#include <dxcapi.h>
#include <dxgi1_2.h>
#include <dxgi1_3.h>
#include <dxgi1_4.h>
#include <host/tsnc.h>  // TSNC SDK
#include <stdio.h>

#define WIDTH            (1024)
#define HEIGHT           (1024)
#define BACKBUFFER_COUNT (3)
#define QUERY_BEGIN      (0)
#define QUERY_END        (1)
#define QUERY_COUNT      (2)
#define STATS_WINDOW     (5)  // average over N frames

extern "C"
{
__declspec(dllexport) extern const UINT  D3D12SDKVersion = D3D12_SDK_VERSION;
__declspec(dllexport) extern const char* D3D12SDKPath    = ".\\D3D12\\";
}

typedef struct FeatureSupport
{
    bool support16bitShaderOps = false;
    bool supportLinearAlgebra  = false;
} FeatureSupport;

typedef struct Vertex
{
    float position[3];
    float uv[2];
} Vertex;

static HWND s_hwnd = {};

// Timing-related state.
static uint64_t s_frameCount    = 0;
static double   s_gpuTicksPerMs = 0.0;
static double   s_accumMs       = 0.0;

// General device & work submission objects, and misc state.
static ID3D12Device17*              s_device                              = nullptr;
static ID3D12CommandQueue*          s_commandQueue                        = nullptr;
static IDXGISwapChain3*             s_swapChain                           = nullptr;
static ID3D12CommandAllocator*      s_commandAllocators[BACKBUFFER_COUNT] = {};
static ID3D12GraphicsCommandList13* s_commandList                         = nullptr;

// Synchronization-related state.
static uint64_t     s_fenceValues[BACKBUFFER_COUNT] = {};
static HANDLE       s_fenceEvent                    = {};
static uint32_t     s_frameIndex                    = 0;
static uint64_t     s_fenceValue                    = 0;
static ID3D12Fence* s_fence                         = nullptr;

// General rendering resources & objects.
static ID3D12RootSignature*  s_rootSignature = nullptr;
static ID3D12QueryHeap*      s_queryHeap     = nullptr;
static ID3D12DescriptorHeap* s_rtvHeap       = nullptr;
static ID3D12DescriptorHeap* s_srvHeap       = nullptr;
static ID3D12PipelineState*  s_pipelineState = nullptr;
static ID3D12Resource*       s_vertexBuffer  = nullptr;
static ID3D12Resource*       s_queryBuffers[BACKBUFFER_COUNT];
static ID3D12Resource*       s_renderTargets[BACKBUFFER_COUNT];
static ID3D12Resource*       s_textureUploadHeap[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
static Vertex                s_vertices[] = {
    {{-1.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},   // Top-left
    {{-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f}},  // Bottom-left
    {{1.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},    // Top-right
    {{1.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},    // Top-right
    {{-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f}},  // Bottom-left
    {{1.0f, -1.0f, 0.0f}, {1.0f, 1.0f}},   // Bottom-right
};

// TSNC-related resource.
static ID3D12Resource* s_latentTextures[TSNC_TEXTURE_BUNDLE_MAX_LATENTS]      = {};
static ID3D12Resource* s_weightBuffers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS]        = {};
static ID3D12Resource* s_biasesBuffers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS]        = {};
static ID3D12Resource* s_weightStagingBuffers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS] = {};
static ID3D12Resource* s_biasesStagingBuffers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS] = {};

// Shader compiler.
static IDxcUtils*          s_dxcUtils          = nullptr;
static IDxcCompiler3*      s_dxcCompiler       = nullptr;
static IDxcIncludeHandler* s_dxcIncludeHandler = nullptr;
static FeatureSupport      s_featureSupport    = {};

typedef enum ApplicationErrorCode
{
    APPLICATION_OK,
    ERROR_CREATE_FACTORY,
    ERROR_GET_DEBUG_INTERFACE,
    ERROR_ENABLE_EXPERIMENTAL,
    ERROR_CHECK_FEATURES,
    ERROR_CREATE_DEVICE,
    ERROR_CREATE_COMMAND_QUEUE,
    ERROR_CREATE_SWAP_CHAIN,
    ERROR_MAKE_WINDOW_ASSOCIATION,
    ERROR_QUERY_SWAP_CHAIN_INTERFACE,
    ERROR_GET_SWAP_CHAIN_BUFFER,
    ERROR_CREATE_RTV_HEAP,
    ERROR_CREATE_SRV_HEAP,
    ERROR_CREATE_COMMAND_ALLOCATOR,
    ERROR_CREATE_DXC,
    ERROR_CREATE_ROOT_SIGNATURE,
    ERROR_CREATE_PIPELINE_STATE,
    ERROR_CREATE_COMMAND_LIST,
    ERROR_CREATE_VERTEX_BUFFER,
    ERROR_CREATE_CONSTANT_BUFFER,
    ERROR_CREATE_TEXTURE,
    ERROR_COMPILE_VERTEX_SHADER,
    ERROR_COMPILE_PIXEL_SHADER,
    ERROR_LOAD_TSNC_FILE,
    ERROR_CREATE_TSNC_BUNDLE,
    ERROR_GET_TSNC_LATENT,
    ERROR_CREATE_TSNC_LATENT_TEXTURE,
    ERROR_CREATE_TSNC_LATENT_UPLOAD_HEAP,
    ERROR_GET_TSNC_LAYER,
    ERROR_OUT_OF_MEMORY,
    ERROR_CLOSE_COMMAND_LIST,
    ERROR_CREATE_FENCE,
    ERROR_COMPILE_SHADER,
    ERROR_WAIT_FOR_GPU,
    ERROR_GET_TSNC_ACTIVATION,
    ERROR_CREATE_QUERY_HEAP,
    ERROR_CREATE_QUERY_READBACK,
    ERROR_COUNT
} ApplicationErrorCode;

static const char*          getErrorMessage(ApplicationErrorCode code);
static bool                 getExecutableDirectory(wchar_t* path, uint32_t pathSize);
static ApplicationErrorCode createWindow();
static ApplicationErrorCode createDevice();
static ApplicationErrorCode createHeaps();
static ApplicationErrorCode createRenderTargets();
static ApplicationErrorCode createVertexBuffers();
static ApplicationErrorCode createPipelineStateObject(const TsncTextureBundle* textureBundle);
static ApplicationErrorCode createTsncLatentResources(const TsncTextureBundle* textureBundle);
static ApplicationErrorCode createTsncNetworkResources(const TsncTextureBundle* textureBundle);
static ApplicationErrorCode waitForGpu();
static ApplicationErrorCode renderFrame();
static ApplicationErrorCode destroyResources();

// Main entry point for the basic Intel TSNC sample.
int32_t main()
{
    // Create everything we need to run the sample, none of these
    // resource types are likely to be influenced by the contents
    // of a TSNC texture bundle.
    ApplicationErrorCode applicationCode;
    applicationCode = createWindow();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);
    applicationCode = createDevice();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);
    applicationCode = createHeaps();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);
    applicationCode = createRenderTargets();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);
    applicationCode = createVertexBuffers();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);

    // Load the TSNC texture bundle asset from disk into a buffer.
    wchar_t texturePath[MAX_PATH];
    TSNC_RETURN_ON_ERROR_MSG(getExecutableDirectory(texturePath, MAX_PATH), ERROR_LOAD_TSNC_FILE, getErrorMessage(ERROR_LOAD_TSNC_FILE));
    TSNC_RETURN_ON_ERROR_MSG(wcscat_s(texturePath, L"test2.tsnc") == 0, ERROR_LOAD_TSNC_FILE, getErrorMessage(ERROR_LOAD_TSNC_FILE));

    FILE* file = nullptr;
    _wfopen_s(&file, texturePath, L"rb");
    TSNC_RETURN_ON_ERROR_MSG(file, ERROR_LOAD_TSNC_FILE, getErrorMessage(ERROR_LOAD_TSNC_FILE));
    fseek(file, 0, SEEK_END);
    int64_t bufferSizeInBytes = ftell(file);
    fseek(file, 0, SEEK_SET);
    TSNC_RETURN_ON_ERROR_MSG(bufferSizeInBytes > 0, ERROR_LOAD_TSNC_FILE, getErrorMessage(ERROR_LOAD_TSNC_FILE));
    void* buffer = malloc(bufferSizeInBytes);
    TSNC_RETURN_ON_ERROR_MSG(buffer, ERROR_OUT_OF_MEMORY, getErrorMessage(ERROR_OUT_OF_MEMORY));
    const size_t readElements = fread_s(buffer, bufferSizeInBytes, bufferSizeInBytes, 1, file);
    TSNC_RETURN_ON_ERROR_MSG(readElements == 1, ERROR_LOAD_TSNC_FILE, getErrorMessage(ERROR_LOAD_TSNC_FILE));
    fclose(file);

    // Create a TSNC texture bundle from the buffer we loaded from
    // the disk. It is important that we keep the buffer alive for
    // as long as we are interacting with the texture bundle that
    // was created on top of it. If you want to free the buffer
    // read from the file earlier, you can of course make a copy
    // of this buffer, and persist the copy for as long as the
    // texture bundle is required.
    TsncReturnCode    returnCode = TSNC_OK;
    TsncTextureBundle textureBundle;
    returnCode = tsncTextureBundleCreateFromBuffer(buffer, bufferSizeInBytes, &textureBundle);
    TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_CREATE_TSNC_BUNDLE, getErrorMessage(ERROR_CREATE_TSNC_BUNDLE));

    // Some features of a TSNC texture bundle might influence how
    // you build shaders. See the createPipelineStateObject function and
    // quadPS.hlsl for more details.
    applicationCode = createPipelineStateObject(&textureBundle);
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);

    // To use a TSNC texture bundle in a shader you need to create
    // two different types of resources. The first type is for the
    // latent surfaces (this is the encoded representation of the
    // texture). The second type is the network weights & biases
    // which are used to evaluate the encoded representation and
    // recover a lossy representation of the original texture.
    applicationCode = createTsncLatentResources(&textureBundle);
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);
    applicationCode = createTsncNetworkResources(&textureBundle);
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);

    // Submit the command buffers that were populated.
    HRESULT d3dResult = s_commandList->Close();
    TSNC_RETURN_ON_ERROR_MSG(d3dResult == S_OK, ERROR_CLOSE_COMMAND_LIST, getErrorMessage(ERROR_CLOSE_COMMAND_LIST));
    s_commandQueue->ExecuteCommandLists(1, (ID3D12CommandList* const*)&(s_commandList));

    // Wait for the GPU to perform the uploads of all the resources
    // we created as part of the samples initialization.
    applicationCode = waitForGpu();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);

    // We have now extracted and uploaded all the data we need from
    // the TSNC texture bundle to their associated GPU resources. At
    // this point we are now able to free the memory which contained
    // all the TSNC data backing the texture bundle.
    //
    // TsncTextureBundle is a lightweight view over buffer and does not own
    // additional resources, so there is no bundle destroy call here.
    free(buffer);

    // Enter the main loop of the sample.
    MSG message = {};
    while (message.message != WM_QUIT)
    {
        while (PeekMessage(&message, nullptr, 0U, 0U, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessage(&message);
        }

        // Render the frame.
        applicationCode = renderFrame();
        TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);
    }

    // Wait for the GPU and teardown the resources we used.
    applicationCode = waitForGpu();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);

    applicationCode = destroyResources();
    TSNC_RETURN_ON_ERROR(applicationCode == APPLICATION_OK, applicationCode);

    return APPLICATION_OK;
}

static bool getExecutableDirectory(wchar_t* path, uint32_t pathSize)
{
    if (GetModuleFileNameW(NULL, path, pathSize) == 0)
    {
        return false;
    }

    wchar_t* lastSlash = wcsrchr(path, L'\\');

    if (lastSlash != NULL)
    {
        *(lastSlash + 1) = L'\0';
    }

    return true;
}

// Sync CPU and GPU.
static ApplicationErrorCode waitForGpu()
{
    const uint64_t currentFenceValue = s_fenceValue;

    HRESULT result = s_commandQueue->Signal(s_fence, currentFenceValue);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_WAIT_FOR_GPU, getErrorMessage(ERROR_WAIT_FOR_GPU));

    s_fenceValue++;
    s_fenceValues[s_frameIndex] = currentFenceValue;

    s_frameIndex = s_swapChain->GetCurrentBackBufferIndex();

    if (s_fence->GetCompletedValue() < s_fenceValues[s_frameIndex])
    {
        result = s_fence->SetEventOnCompletion(s_fenceValues[s_frameIndex], s_fenceEvent);
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_WAIT_FOR_GPU, getErrorMessage(ERROR_WAIT_FOR_GPU));

        WaitForSingleObject(s_fenceEvent, INFINITE);
    }

    return APPLICATION_OK;
}

// Windows message processor.
static LRESULT WINAPI windowProc(HWND windowHandle, uint32_t message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_DESTROY:
        waitForGpu();
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(windowHandle, message, wParam, lParam);
}

// Create a window.
static ApplicationErrorCode createWindow()
{
    WNDCLASSEXW windowClass = {sizeof(windowClass), CS_CLASSDC, windowProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"hello_tsnc", nullptr};

    RegisterClassExW(&windowClass);

    s_hwnd = CreateWindowW(windowClass.lpszClassName,
                           L"Intel(R) Texture Set Neural Compression (TSNC)",
                           (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME),
                           100,
                           100,
                           WIDTH,
                           HEIGHT,
                           nullptr,
                           nullptr,
                           windowClass.hInstance,
                           nullptr);
    wchar_t title[128];
    swprintf_s(title, L"Intel(R) Texture Set Neural Compression");
    SetWindowTextW(s_hwnd, title);

    ShowWindow(s_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(s_hwnd);

    return APPLICATION_OK;
}

// Create the D3D12 device and swap chain.
static ApplicationErrorCode createDevice()
{
    HRESULT result = S_OK;

    // Create a factory.
    IDXGIFactory4* factory;
    result = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_FACTORY, getErrorMessage(ERROR_CREATE_FACTORY));

    IDXGIAdapter1* currentAdapter = nullptr;
    IDXGIAdapter1* bestAdapter    = nullptr;
    SIZE_T         maxVideoMemory = 0;

    for (uint32_t currentAdapterIndex = 0; factory->EnumAdapters1(currentAdapterIndex, &currentAdapter) != DXGI_ERROR_NOT_FOUND; ++currentAdapterIndex)
    {
        DXGI_ADAPTER_DESC1 adapterDescription;
        currentAdapter->GetDesc1(&adapterDescription);

        // Skip the basic software rendering adapter.
        if (adapterDescription.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
        {
            continue;
        }

        // Discrete cards typically have much more dedicated VRAM than integrated ones.
        if (adapterDescription.DedicatedVideoMemory > maxVideoMemory)
        {
            maxVideoMemory = adapterDescription.DedicatedVideoMemory;
            bestAdapter    = currentAdapter;
        }
    }

    TSNC_RETURN_ON_ERROR_MSG(bestAdapter, ERROR_CREATE_DEVICE, getErrorMessage(ERROR_CREATE_DEVICE));

#ifdef USE_DEBUG_DEVICE
    ID3D12Debug* debugController;
    result = D3D12GetDebugInterface(IID_PPV_ARGS(&debugController));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_DEBUG_INTERFACE, getErrorMessage(ERROR_GET_DEBUG_INTERFACE));
    debugController->EnableDebugLayer();
    debugController->Release();
#endif  // #ifdef USE_DEBUG_DEVICE

    UUID Features[1] = {D3D12ExperimentalShaderModels};
    result           = D3D12EnableExperimentalFeatures(TSNC_ARRAY_ELEMENT_COUNT(Features), Features, nullptr, nullptr);

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    result                         = D3D12CreateDevice(bestAdapter, featureLevel, IID_PPV_ARGS(&s_device));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_DEVICE, getErrorMessage(ERROR_CREATE_DEVICE));

    // Check for Linear Algebra support on the device.
    D3D12_FEATURE_DATA_D3D12_OPTIONS4 options4;
    result = s_device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS4, &options4, sizeof(options4));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CHECK_FEATURES, getErrorMessage(ERROR_CHECK_FEATURES));

    // Check for Linear Algebra support on the device.
    D3D12_FEATURE_DATA_LINEAR_ALGEBRA_SUPPORT optionsLinearAlgebra{};
    result = s_device->CheckFeatureSupport(D3D12_FEATURE_LINEAR_ALGEBRA_SUPPORT, &optionsLinearAlgebra, sizeof(optionsLinearAlgebra));

    s_featureSupport.support16bitShaderOps = options4.Native16BitShaderOpsSupported;
    s_featureSupport.supportLinearAlgebra  = (result == S_OK) && optionsLinearAlgebra.LinearAlgebraTier != D3D12_LINEAR_ALGEBRA_TIER_NOT_SUPPORTED;

    printf("Linear Algebra: %s\n", s_featureSupport.supportLinearAlgebra ? "Yes" : "No");

    // Create the command queue.
    D3D12_COMMAND_QUEUE_DESC commandQueueDescription;
    ZeroMemory(&commandQueueDescription, sizeof(commandQueueDescription));
    commandQueueDescription.Type     = D3D12_COMMAND_LIST_TYPE_DIRECT;
    commandQueueDescription.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE;
    commandQueueDescription.NodeMask = 1;

    result = s_device->CreateCommandQueue(&commandQueueDescription, IID_PPV_ARGS(&s_commandQueue));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_COMMAND_QUEUE, getErrorMessage(ERROR_CREATE_COMMAND_QUEUE));

    // Create a swap chain.
    DXGI_SWAP_CHAIN_DESC1 swapChainDescription;
    ZeroMemory(&swapChainDescription, sizeof(swapChainDescription));
    swapChainDescription.BufferCount      = BACKBUFFER_COUNT;
    swapChainDescription.Width            = WIDTH;
    swapChainDescription.Height           = HEIGHT;
    swapChainDescription.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDescription.BufferUsage      = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDescription.SwapEffect       = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDescription.SampleDesc.Count = 1;

    IDXGISwapChain1* swapChain;
    result = factory->CreateSwapChainForHwnd(s_commandQueue, s_hwnd, &swapChainDescription, nullptr, nullptr, &swapChain);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_SWAP_CHAIN, getErrorMessage(ERROR_CREATE_SWAP_CHAIN));

    result = factory->MakeWindowAssociation(s_hwnd, DXGI_MWA_NO_ALT_ENTER);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_MAKE_WINDOW_ASSOCIATION, getErrorMessage(ERROR_MAKE_WINDOW_ASSOCIATION));

    result = swapChain->QueryInterface(IID_PPV_ARGS(&s_swapChain));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_QUERY_SWAP_CHAIN_INTERFACE, getErrorMessage(ERROR_QUERY_SWAP_CHAIN_INTERFACE));

    // Create resources which need a copy per back buffer.
    for (uint32_t currentBackBufferIndex = 0; currentBackBufferIndex < BACKBUFFER_COUNT; ++currentBackBufferIndex)
    {
        result = s_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&s_commandAllocators[currentBackBufferIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_COMMAND_ALLOCATOR, getErrorMessage(ERROR_CREATE_COMMAND_ALLOCATOR));

        s_fenceValues[currentBackBufferIndex] = 0;

        result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_READBACK),
                                                   D3D12_HEAP_FLAG_NONE,
                                                   &CD3DX12_RESOURCE_DESC::Buffer(sizeof(uint64_t) * QUERY_COUNT),
                                                   D3D12_RESOURCE_STATE_COPY_DEST,
                                                   nullptr,
                                                   IID_PPV_ARGS(&s_queryBuffers[currentBackBufferIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_QUERY_READBACK, getErrorMessage(ERROR_CREATE_QUERY_READBACK));
    }

    // Get the GPU timestamp frequency for resolving wall clock.
    uint64_t gpuTimestampFreq;
    result = s_commandQueue->GetTimestampFrequency(&gpuTimestampFreq);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_QUERY_HEAP, getErrorMessage(ERROR_CREATE_QUERY_HEAP));
    s_gpuTicksPerMs = (double)gpuTimestampFreq / 1000.0;

    // Create a command list to submit work on.
    result = s_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, s_commandAllocators[0], s_pipelineState, IID_PPV_ARGS(&s_commandList));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_COMMAND_LIST, getErrorMessage(ERROR_CREATE_COMMAND_LIST));

    // Create fence for synchronization.
    result = s_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&s_fence));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_FENCE, getErrorMessage(ERROR_CREATE_FENCE));

    s_fenceValue = 1;

    s_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    TSNC_RETURN_ON_ERROR_MSG(s_fenceEvent != nullptr, ERROR_CREATE_FENCE, getErrorMessage(ERROR_CREATE_FENCE));

    factory->Release();
    swapChain->Release();

    return APPLICATION_OK;
}

// Create heaps we need for descriptors and queries.
static ApplicationErrorCode createHeaps()
{
    HRESULT result = S_OK;

    // Create heap for render target descriptors.
    D3D12_DESCRIPTOR_HEAP_DESC rtvDescriptorHeapDescription;
    ZeroMemory(&rtvDescriptorHeapDescription, sizeof(rtvDescriptorHeapDescription));
    rtvDescriptorHeapDescription.NumDescriptors = BACKBUFFER_COUNT;
    rtvDescriptorHeapDescription.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvDescriptorHeapDescription.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    result = s_device->CreateDescriptorHeap(&rtvDescriptorHeapDescription, IID_PPV_ARGS(&s_rtvHeap));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_RTV_HEAP, getErrorMessage(ERROR_CREATE_RTV_HEAP));

    // Create heap for shader resource views.
    D3D12_DESCRIPTOR_HEAP_DESC srvDescriptorHeapDescription;
    ZeroMemory(&srvDescriptorHeapDescription, sizeof(srvDescriptorHeapDescription));
    srvDescriptorHeapDescription.NumDescriptors = 128;  // large enough for everything we need & a bit more
    srvDescriptorHeapDescription.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvDescriptorHeapDescription.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    result = s_device->CreateDescriptorHeap(&srvDescriptorHeapDescription, IID_PPV_ARGS(&s_srvHeap));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_SRV_HEAP, getErrorMessage(ERROR_CREATE_SRV_HEAP));

    D3D12_QUERY_HEAP_DESC queryHeapDescription = {};
    queryHeapDescription.Type                  = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
    queryHeapDescription.Count                 = QUERY_COUNT;
    queryHeapDescription.NodeMask              = 0;

    result = s_device->CreateQueryHeap(&queryHeapDescription, IID_PPV_ARGS(&s_queryHeap));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_QUERY_HEAP, getErrorMessage(ERROR_CREATE_QUERY_HEAP));

    return APPLICATION_OK;
}

// Create render target views from the swap chain.
static ApplicationErrorCode createRenderTargets()
{
    HRESULT result = S_OK;

    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(s_rtvHeap->GetCPUDescriptorHandleForHeapStart());

    const uint32_t rtvDescriptorSize = s_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    for (uint32_t currentBackBufferIndex = 0; currentBackBufferIndex < BACKBUFFER_COUNT; currentBackBufferIndex++)
    {
        result = s_swapChain->GetBuffer(currentBackBufferIndex, IID_PPV_ARGS(&s_renderTargets[currentBackBufferIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_SWAP_CHAIN_BUFFER, getErrorMessage(ERROR_GET_SWAP_CHAIN_BUFFER));

        s_device->CreateRenderTargetView(s_renderTargets[currentBackBufferIndex], nullptr, rtvHandle);
        rtvHandle.Offset(1, rtvDescriptorSize);
    }

    return APPLICATION_OK;
}

// Compile a shader.
static ApplicationErrorCode compileShader(IDxcUtils* dxcUtils, const wchar_t* filename, const wchar_t* entryPoint, const wchar_t* target, IDxcBlob** shaderBlob, const wchar_t* const* defines, uint32_t defineCount)
{
    HRESULT result = S_OK;

    // Assemble the path to load.
    wchar_t fullPath[MAX_PATH];
    if (!getExecutableDirectory(fullPath, MAX_PATH))
    {
        return ERROR_COMPILE_SHADER;
    }

    wchar_t tsncIncludePath[MAX_PATH];
    wchar_t dxcIncludePath[MAX_PATH];

    if (wcscpy_s(tsncIncludePath, fullPath) != 0 || wcscat_s(tsncIncludePath, L"tsnc_hlsl") != 0)
    {
        return ERROR_COMPILE_SHADER;
    }

    if (wcscpy_s(dxcIncludePath, fullPath) != 0 || wcscat_s(dxcIncludePath, L"dxc_hlsl") != 0)
    {
        return ERROR_COMPILE_SHADER;
    }

    const size_t pathLen = wcslen(fullPath);
    const size_t fileLen = wcslen(filename);
    if ((pathLen + fileLen + 1) > MAX_PATH)
    {
        return ERROR_COMPILE_SHADER;
    }
    wcscat(fullPath, filename);

    // Load the file.
    IDxcBlobEncoding* shaderSource = nullptr;
    result                         = dxcUtils->LoadFile(fullPath, nullptr, &shaderSource);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_COMPILE_SHADER, getErrorMessage(ERROR_COMPILE_SHADER));

    DxcBuffer sourceBuffer;
    ZeroMemory(&sourceBuffer, sizeof(sourceBuffer));
    sourceBuffer.Ptr      = shaderSource->GetBufferPointer();
    sourceBuffer.Size     = shaderSource->GetBufferSize();
    sourceBuffer.Encoding = DXC_CP_ACP;

    // Construct the compiler arguments.
    const wchar_t* compilerArguments[64];
    uint32_t       compilerArgumentCount = 0;

    compilerArguments[compilerArgumentCount++] = filename;
    compilerArguments[compilerArgumentCount++] = L"-E";
    compilerArguments[compilerArgumentCount++] = entryPoint;
    compilerArguments[compilerArgumentCount++] = L"-T";
    compilerArguments[compilerArgumentCount++] = target;
    compilerArguments[compilerArgumentCount++] = L"-HV";
    compilerArguments[compilerArgumentCount++] = L"2021";

#ifdef _DEBUG
    compilerArguments[compilerArgumentCount++] = L"-Zi";
    compilerArguments[compilerArgumentCount++] = L"-Qembed_debug";
#endif  // #ifdef _DEBUG

    compilerArguments[compilerArgumentCount++] = L"-I";
    compilerArguments[compilerArgumentCount++] = tsncIncludePath;
    compilerArguments[compilerArgumentCount++] = L"-I";
    compilerArguments[compilerArgumentCount++] = dxcIncludePath;

    // If we want to support 16bit shader operations then add this to the compiler options.
    if (s_featureSupport.support16bitShaderOps)
    {
        compilerArguments[compilerArgumentCount++] = L"-enable-16bit-types";
    }

    // Add all the defines that the shader requires to the compiler arguments.
    for (uint32_t currentDefineIndex = 0; currentDefineIndex < defineCount; ++currentDefineIndex)
    {
        compilerArguments[compilerArgumentCount++] = L"-D";
        compilerArguments[compilerArgumentCount++] = defines[currentDefineIndex];
    }

    // Perform shader compilation.
    IDxcResult* compileResult = NULL;
    s_dxcCompiler->Compile(&sourceBuffer, compilerArguments, compilerArgumentCount, s_dxcIncludeHandler, IID_PPV_ARGS(&compileResult));

    // Check if there were any compilation errors.
    TSNC_RETURN_ON_ERROR_MSG(compileResult, ERROR_COMPILE_SHADER, getErrorMessage(ERROR_COMPILE_SHADER));

    compileResult->GetStatus(&result);

    IDxcBlobUtf8* compileOutput = nullptr;
    compileResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&compileOutput), nullptr);

    if (compileOutput && compileOutput->GetStringLength() > 0)
    {
        printf("Shader compile diagnostics: %s\n", compileOutput->GetStringPointer());

        if (result != S_OK)
        {
            compileOutput->Release();
            shaderSource->Release();
            compileResult->Release();
            return ERROR_COMPILE_SHADER;
        }
    }

    // Get the shader blob that resulted from the compilation.
    result = compileResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(shaderBlob), nullptr);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_COMPILE_SHADER, getErrorMessage(ERROR_COMPILE_SHADER));

#ifdef _DEBUG
    // Retrieve the PDB blob and the name DXC chose for it.
    // DXC reports the canonical name via the pPdbName output blob.
    // We write the PDB blob to disk using a simple filename in the current working directory.
    IDxcBlob*      pdbBlob = nullptr;
    IDxcBlobUtf16* pdbName = nullptr;

    if (SUCCEEDED(compileResult->GetOutput(DXC_OUT_PDB, IID_PPV_ARGS(&pdbBlob), &pdbName)))
    {
        if (pdbBlob && pdbBlob->GetBufferSize() > 0)
        {
            wchar_t pdbFileName[32];

            swprintf(pdbFileName, TSNC_ARRAY_ELEMENT_COUNT(pdbFileName), filename);

            wchar_t* pos = wcsstr(pdbFileName, L".hlsl");

            wmemcpy(pos, L".pdb", 5 + 1);

            // Write the PDB blob to disk at the path we specified with -Fd.
            FILE* pdbFile = nullptr;
            if (_wfopen_s(&pdbFile, pdbFileName, L"wb") == 0 && pdbFile)
            {
                fwrite(pdbBlob->GetBufferPointer(), 1, pdbBlob->GetBufferSize(), pdbFile);
                fclose(pdbFile);

                // Log the name DXC assigned internally so it matches
                // what PIX / RenderDoc will look for when loading.
                if (pdbName && pdbName->GetStringLength() > 0)
                {
                    wprintf(L"[DEBUG] Shader PDB written: %s -> %s\n", pdbName->GetStringPointer(), pdbFileName);
                }
            }
            else
            {
                wprintf(L"[WARNING] Failed to open PDB output path for writing: %s\n", pdbFileName);
            }
        }

        if (pdbName)
            pdbName->Release();
        if (pdbBlob)
            pdbBlob->Release();
    }
    else
    {
        // This can happen if -Qembed_debug was accidentally left in,
        // or if the shader had no debug info to emit.
        printf("[WARNING] DXC did not produce a PDB output blob for: %ls\n", filename);
    }
#endif  // #ifdef _DEBUG

    if (compileOutput)
        compileOutput->Release();

    shaderSource->Release();
    compileResult->Release();

    return APPLICATION_OK;
}

// Create a vertex buffer for a full screen quad.
static ApplicationErrorCode createVertexBuffers()
{
    HRESULT result = S_OK;

    result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
                                               D3D12_HEAP_FLAG_NONE,
                                               &CD3DX12_RESOURCE_DESC::Buffer(sizeof(s_vertices)),
                                               D3D12_RESOURCE_STATE_GENERIC_READ,
                                               nullptr,
                                               IID_PPV_ARGS(&s_vertexBuffer));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_VERTEX_BUFFER, getErrorMessage(ERROR_CREATE_VERTEX_BUFFER));

    // Map the vertex buffer and write the vertex data into it.
    uint8_t* quadVertices = nullptr;

    result = s_vertexBuffer->Map(0, NULL, (void**)&quadVertices);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_VERTEX_BUFFER, getErrorMessage(ERROR_CREATE_VERTEX_BUFFER));
    memcpy(quadVertices, s_vertices, sizeof(s_vertices));
    s_vertexBuffer->Unmap(0, nullptr);

    return APPLICATION_OK;
}

// Create the pipeline state object.
static ApplicationErrorCode createPipelineStateObject(const TsncTextureBundle* textureBundle)
{
    HRESULT              result     = S_OK;
    ApplicationErrorCode errorCode  = APPLICATION_OK;
    TsncReturnCode       returnCode = TSNC_OK;

    uint32_t latentCount;
    returnCode = tsncTextureBundleGetLatentCount(textureBundle, &latentCount);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT);
    uint32_t layerCount;
    returnCode = tsncTextureBundleGetNetworkLayerCount(textureBundle, &layerCount);
    TSNC_RETURN_ON_ERROR(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER);

    // Create the root signature for the shader.
    D3D12_FEATURE_DATA_ROOT_SIGNATURE featureData;
    ZeroMemory(&featureData, sizeof(featureData));
    featureData.HighestVersion = SUCCEEDED(s_device->CheckFeatureSupport(D3D12_FEATURE_ROOT_SIGNATURE, &featureData, sizeof(featureData))) ? D3D_ROOT_SIGNATURE_VERSION_1_1 : D3D_ROOT_SIGNATURE_VERSION_1_0;

    CD3DX12_DESCRIPTOR_RANGE1 ranges[1];
    ranges[0].Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, latentCount + (layerCount * 2), 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC);

    CD3DX12_ROOT_PARAMETER1 rootParameters[1];
    rootParameters[0].InitAsDescriptorTable(1, &ranges[0], D3D12_SHADER_VISIBILITY_PIXEL);

    // Create a sampler.
    D3D12_STATIC_SAMPLER_DESC samplerDescription;
    ZeroMemory(&samplerDescription, sizeof(samplerDescription));
    samplerDescription.Filter           = D3D12_FILTER_MIN_MAG_MIP_POINT;
    samplerDescription.AddressU         = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDescription.AddressV         = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDescription.AddressW         = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    samplerDescription.MipLODBias       = 0;
    samplerDescription.MaxAnisotropy    = 0;
    samplerDescription.ComparisonFunc   = D3D12_COMPARISON_FUNC_NEVER;
    samplerDescription.BorderColor      = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    samplerDescription.MinLOD           = 0.0f;
    samplerDescription.MaxLOD           = D3D12_FLOAT32_MAX;
    samplerDescription.ShaderRegister   = 0;
    samplerDescription.RegisterSpace    = 0;
    samplerDescription.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    // Serialize the root signature description, and then create the root signature.
    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC rootSignatureDescription;
    ID3DBlob*                             error     = nullptr;
    ID3DBlob*                             signature = nullptr;

    rootSignatureDescription.Init_1_1(TSNC_ARRAY_ELEMENT_COUNT(rootParameters), rootParameters, 1, &samplerDescription, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    result = D3DX12SerializeVersionedRootSignature(&rootSignatureDescription, featureData.HighestVersion, &signature, &error);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_ROOT_SIGNATURE, getErrorMessage(ERROR_CREATE_ROOT_SIGNATURE));
    result = s_device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&s_rootSignature));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_ROOT_SIGNATURE, getErrorMessage(ERROR_CREATE_ROOT_SIGNATURE));

    // Create an instance of DXC compiler so we can build the shader.
    TSNC_RETURN_ON_ERROR_MSG(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&s_dxcUtils)) == S_OK, ERROR_CREATE_DXC, getErrorMessage(ERROR_CREATE_DXC));
    TSNC_RETURN_ON_ERROR_MSG(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&s_dxcCompiler)) == S_OK, ERROR_CREATE_DXC, getErrorMessage(ERROR_CREATE_DXC));
    TSNC_RETURN_ON_ERROR_MSG(s_dxcUtils->CreateDefaultIncludeHandler(&s_dxcIncludeHandler) == S_OK, ERROR_CREATE_DXC, getErrorMessage(ERROR_CREATE_DXC));

    // Get the format that the TSNC network uses for its weights & bias values.
    TsncValueFormat format;
    returnCode = tsncTextureBundleGetNetworkFormat(textureBundle, &format);
    TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

#define TSNC_SHADER_DEFINE_COUNT 10

    const wchar_t* shaderDefines[TSNC_SHADER_DEFINE_COUNT];

    wchar_t latentBundleDefine[32];
    wchar_t layerBundleDefine[32];
    wchar_t latentSlotDefine[32];
    wchar_t biasesSlotDefine[32];
    wchar_t weightSlotDefine[32];

    swprintf(latentBundleDefine, TSNC_ARRAY_ELEMENT_COUNT(latentBundleDefine), L"LATENT_COUNT=%u", latentCount);
    swprintf(layerBundleDefine, TSNC_ARRAY_ELEMENT_COUNT(layerBundleDefine), L"LAYER_COUNT=%u", layerCount);
    swprintf(latentSlotDefine, TSNC_ARRAY_ELEMENT_COUNT(latentSlotDefine), L"LATENT_BINDING_SLOT=t%u", 0);
    swprintf(biasesSlotDefine, TSNC_ARRAY_ELEMENT_COUNT(biasesSlotDefine), L"BIASES_BINDING_SLOT=t%u", latentCount);
    swprintf(weightSlotDefine, TSNC_ARRAY_ELEMENT_COUNT(weightSlotDefine), L"WEIGHT_BINDING_SLOT=t%u", latentCount + layerCount);

    // sample PS defines
    shaderDefines[0] = latentBundleDefine;
    shaderDefines[1] = layerBundleDefine;
    shaderDefines[2] = latentSlotDefine;
    shaderDefines[3] = biasesSlotDefine;
    shaderDefines[4] = weightSlotDefine;

    // TSNC API defines
    shaderDefines[5] = s_featureSupport.supportLinearAlgebra ? L"TSNC_LINALG_IMPLEMENTATION" : L"TSNC_FMA_IMPLEMENTATION";
    shaderDefines[6] = L"TSNC_FP16";
    shaderDefines[7] = L"TSNC_ACTIVATION_RELU";
    shaderDefines[8] = L"TSNC_MODEL_LAYER1_IN=32";  // these are driven from the parameters used to compress the texture set.
    shaderDefines[9] = L"TSNC_MODEL_LAYER2_IN=32";

    IDxcBlob*      vertexShaderBlob = nullptr;
    IDxcBlob*      pixelShaderBlob  = nullptr;
    const wchar_t* shaderModelVs    = s_featureSupport.supportLinearAlgebra ? L"vs_6_10" : L"vs_6_2";
    const wchar_t* shaderModelPs    = s_featureSupport.supportLinearAlgebra ? L"ps_6_10" : L"ps_6_2";

    // Compile the vertex.
    errorCode = compileShader(s_dxcUtils, L"quadVS.hlsl", L"VSMain", shaderModelVs, &vertexShaderBlob, &shaderDefines[0], TSNC_SHADER_DEFINE_COUNT);
    TSNC_RETURN_ON_ERROR_MSG(errorCode == APPLICATION_OK, ERROR_COMPILE_VERTEX_SHADER, getErrorMessage(ERROR_COMPILE_VERTEX_SHADER));

    // Compile the pixel shaders.
    errorCode = compileShader(s_dxcUtils, L"quadPS.hlsl", L"PSMain", shaderModelPs, &pixelShaderBlob, &shaderDefines[0], TSNC_SHADER_DEFINE_COUNT);
    TSNC_RETURN_ON_ERROR_MSG(errorCode == APPLICATION_OK, ERROR_COMPILE_PIXEL_SHADER, getErrorMessage(ERROR_COMPILE_PIXEL_SHADER));

    // Create a pipeline state object from our compiled shaders, as well as some default render states.
    uint8_t* vertexShaderByteCode       = (uint8_t*)vertexShaderBlob->GetBufferPointer();
    uint8_t* pixelShaderByteCode        = (uint8_t*)pixelShaderBlob->GetBufferPointer();
    uint32_t vertexShaderByteCodeLength = (uint32_t)vertexShaderBlob->GetBufferSize();
    uint32_t pixelShaderByteCodeLength  = (uint32_t)pixelShaderBlob->GetBufferSize();

    D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
                                                    {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDescription;
    ZeroMemory(&pipelineStateDescription, sizeof(pipelineStateDescription));
    pipelineStateDescription.InputLayout                     = {inputElementDescs, TSNC_ARRAY_ELEMENT_COUNT(inputElementDescs)};
    pipelineStateDescription.pRootSignature                  = s_rootSignature;
    pipelineStateDescription.VS                              = CD3DX12_SHADER_BYTECODE(vertexShaderByteCode, vertexShaderByteCodeLength);
    pipelineStateDescription.PS                              = CD3DX12_SHADER_BYTECODE(pixelShaderByteCode, pixelShaderByteCodeLength);
    pipelineStateDescription.RasterizerState                 = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    pipelineStateDescription.RasterizerState.CullMode        = D3D12_CULL_MODE_NONE;
    pipelineStateDescription.BlendState                      = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    pipelineStateDescription.DepthStencilState.DepthEnable   = FALSE;
    pipelineStateDescription.DepthStencilState.StencilEnable = FALSE;
    pipelineStateDescription.SampleMask                      = UINT_MAX;
    pipelineStateDescription.PrimitiveTopologyType           = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pipelineStateDescription.NumRenderTargets                = 1;
    pipelineStateDescription.RTVFormats[0]                   = DXGI_FORMAT_R8G8B8A8_UNORM;
    pipelineStateDescription.SampleDesc.Count                = 1;

    result = s_device->CreateGraphicsPipelineState(&pipelineStateDescription, IID_PPV_ARGS(&s_pipelineState));
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_PIPELINE_STATE, getErrorMessage(ERROR_CREATE_PIPELINE_STATE));

    signature->Release();
    vertexShaderBlob->Release();
    pixelShaderBlob->Release();

    if (error)
        error->Release();

    return APPLICATION_OK;
}

// Create the TSNC texture bundle latent surface D3D12 resources.
static ApplicationErrorCode createTsncLatentResources(const TsncTextureBundle* textureBundle)
{
    TsncReturnCode returnCode = TSNC_OK;

    uint32_t latentCount;
    returnCode = tsncTextureBundleGetLatentCount(textureBundle, &latentCount);
    TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_CREATE_TSNC_BUNDLE, getErrorMessage(ERROR_CREATE_TSNC_BUNDLE));

    HRESULT result = S_OK;

    // Create a texture & description for each latent space texture,
    for (uint32_t currentLatentIndex = 0; currentLatentIndex < latentCount; ++currentLatentIndex)
    {
        TsncLatentSurface* currentLatentSurface;
        uint32_t           currentLatentSurfaceWidth;
        uint32_t           currentLatentSurfaceHeight;
        uint32_t           currentLatentSurfaceMipLevelCount;

        // Extract the properties of the TSNC texture bundle's latent surface that we are interested in.
        returnCode = tsncTextureBundleGetLatentSurfaceAtIndex(textureBundle, currentLatentIndex, &currentLatentSurface);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT, getErrorMessage(ERROR_GET_TSNC_LATENT));
        returnCode = tsncLatentSurfaceGetWidth(currentLatentSurface, &currentLatentSurfaceWidth);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT, getErrorMessage(ERROR_GET_TSNC_LATENT));
        returnCode = tsncLatentSurfaceGetHeight(currentLatentSurface, &currentLatentSurfaceHeight);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT, getErrorMessage(ERROR_GET_TSNC_LATENT));
        returnCode = tsncLatentSurfaceGetMipCount(currentLatentSurface, &currentLatentSurfaceMipLevelCount);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT, getErrorMessage(ERROR_GET_TSNC_LATENT));

        // Build a texture description matching the latent surface.
        // All TSNC latent surfaces are stored as BC1 blocks. The shader samples
        // these latent textures and feeds the decoded values into the neural
        // reconstruction network.
        D3D12_RESOURCE_DESC textureDescription;
        ZeroMemory(&textureDescription, sizeof(textureDescription));
        textureDescription.MipLevels          = currentLatentSurfaceMipLevelCount;
        textureDescription.Format             = DXGI_FORMAT_BC1_UNORM;
        textureDescription.Width              = currentLatentSurfaceWidth;
        textureDescription.Height             = currentLatentSurfaceHeight;
        textureDescription.Flags              = D3D12_RESOURCE_FLAG_NONE;
        textureDescription.DepthOrArraySize   = 1;
        textureDescription.SampleDesc.Count   = 1;
        textureDescription.SampleDesc.Quality = 0;
        textureDescription.Dimension          = D3D12_RESOURCE_DIMENSION_TEXTURE2D;

        // Create a resource for the latent surface.
        result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
                                                   D3D12_HEAP_FLAG_NONE,
                                                   &textureDescription,
                                                   D3D12_RESOURCE_STATE_COPY_DEST,
                                                   nullptr,
                                                   IID_PPV_ARGS(&s_latentTextures[currentLatentIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_TSNC_LATENT_TEXTURE, getErrorMessage(ERROR_CREATE_TSNC_LATENT_TEXTURE));

        // Get the data for each subresource that comprises the latent surface.
        D3D12_SUBRESOURCE_DATA subresourceData[TSNC_TEXTURE_MAX_MIP_LEVELS];
        for (uint32_t currentMipLevelIndex = 0; currentMipLevelIndex < currentLatentSurfaceMipLevelCount; ++currentMipLevelIndex)
        {
            uint32_t currentMipWidth  = 0;
            uint32_t currentMipHeight = 0;
            void*    currentMipData   = nullptr;

            returnCode = tsncGetMipDimensionsForMipLevel(currentLatentSurface, currentMipLevelIndex, &currentMipWidth, &currentMipHeight);
            TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT, getErrorMessage(ERROR_GET_TSNC_LATENT));

            returnCode = tsncLatentSurfaceGetDataForMipLevel(currentLatentSurface, currentMipLevelIndex, &currentMipData);
            TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LATENT, getErrorMessage(ERROR_GET_TSNC_LATENT));

            // Get the copyable footprint matching the mip level for the latent surface texture.
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT mipFootprint;
            s_device->GetCopyableFootprints(&textureDescription, currentMipLevelIndex, 1, 0, &mipFootprint, nullptr, nullptr, nullptr);

            // Add the data pointer to the subresource data, as well as the copyable pitch.
            subresourceData[currentMipLevelIndex].pData      = currentMipData;
            subresourceData[currentMipLevelIndex].RowPitch   = mipFootprint.Footprint.RowPitch;
            subresourceData[currentMipLevelIndex].SlicePitch = mipFootprint.Footprint.RowPitch * (TSNC_ALIGN_UP(currentMipHeight, TSNC_BC1_BLOCK_HEIGHT) / TSNC_BC1_BLOCK_HEIGHT);
        }

        // Create an upload buffer large enough to hold all of the latent surface data we want to upload.
        const uint64_t uploadBufferSize = GetRequiredIntermediateSize(s_latentTextures[currentLatentIndex], 0, currentLatentSurfaceMipLevelCount);

        result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
                                                   D3D12_HEAP_FLAG_NONE,
                                                   &CD3DX12_RESOURCE_DESC::Buffer(uploadBufferSize),
                                                   D3D12_RESOURCE_STATE_GENERIC_READ,
                                                   nullptr,
                                                   IID_PPV_ARGS(&s_textureUploadHeap[currentLatentIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_TSNC_LATENT_UPLOAD_HEAP, getErrorMessage(ERROR_CREATE_TSNC_LATENT_UPLOAD_HEAP));

        // Copy the subresource data to the latent textures in GPU memory via the upload heap resources.
        UpdateSubresources(s_commandList, s_latentTextures[currentLatentIndex], s_textureUploadHeap[currentLatentIndex], 0, 0, currentLatentSurfaceMipLevelCount, subresourceData);

        // Transition those latent texture resources so we can access them from the pixel shader.
        s_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(s_latentTextures[currentLatentIndex], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));

        // Create a shader resource view for each latent texture.
        D3D12_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDescription;
        ZeroMemory(&shaderResourceViewDescription, sizeof(shaderResourceViewDescription));
        shaderResourceViewDescription.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        shaderResourceViewDescription.Format                  = textureDescription.Format;
        shaderResourceViewDescription.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D;
        shaderResourceViewDescription.Texture2D.MipLevels     = currentLatentSurfaceMipLevelCount;
        uint32_t srvDescriptorSize                            = s_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        CD3DX12_CPU_DESCRIPTOR_HANDLE srvHandle(s_srvHeap->GetCPUDescriptorHandleForHeapStart());
        srvHandle.Offset(currentLatentIndex, srvDescriptorSize);
        s_device->CreateShaderResourceView(s_latentTextures[currentLatentIndex], &shaderResourceViewDescription, srvHandle);
    }

    return APPLICATION_OK;
}

// Create TSNC GPU resources for the network.
static ApplicationErrorCode createTsncNetworkResources(const TsncTextureBundle* textureBundle)
{
    TsncReturnCode returnCode = TSNC_OK;

    uint32_t latentCount;
    returnCode = tsncTextureBundleGetLatentCount(textureBundle, &latentCount);
    TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_CREATE_TSNC_BUNDLE, getErrorMessage(ERROR_CREATE_TSNC_BUNDLE));
    uint32_t layerCount;
    returnCode = tsncTextureBundleGetNetworkLayerCount(textureBundle, &layerCount);
    TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_CREATE_TSNC_BUNDLE, getErrorMessage(ERROR_CREATE_TSNC_BUNDLE));

    HRESULT result = S_OK;

    // Create resources for each TSNC network layer.
    for (uint32_t currentLayerIndex = 0; currentLayerIndex < layerCount; ++currentLayerIndex)
    {
        TsncNetworkLayer* currentNetworkLayer;
        TsncValueFormat   currentNetworkLayerFormat;
        uint32_t          currentNetworkLayerOutputCount;
        uint32_t          currentNetworkLayerInputCount;
        uint32_t          currentNetworkLayerWeightCount;
        uint32_t          currentNetworkLayerBiasCount;
        void*             currentNetworkLayerWeightData;
        void*             currentNetworkLayerBiasData;

        // Get the properties of the TSNC network layer that we are creating a resource for.
        returnCode = tsncTextureBundleGetNetworkLayerAtIndex(textureBundle, currentLayerIndex, &currentNetworkLayer);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetOutputCount(currentNetworkLayer, &currentNetworkLayerOutputCount);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetInputCount(currentNetworkLayer, &currentNetworkLayerInputCount);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetFormat(currentNetworkLayer, &currentNetworkLayerFormat);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetWeightCount(currentNetworkLayer, &currentNetworkLayerWeightCount);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetBiasCount(currentNetworkLayer, &currentNetworkLayerBiasCount);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetWeights(currentNetworkLayer, &currentNetworkLayerWeightData);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        returnCode = tsncNetworkLayerGetBiases(currentNetworkLayer, &currentNetworkLayerBiasData);
        TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

        uint32_t weightBufferSize = 0;

        if (s_featureSupport.supportLinearAlgebra)
        {
            const uint32_t elementSize = tsncGetValueSizeInBytes(currentNetworkLayerFormat);
            weightBufferSize           = tsncGetLayerBufferSize(currentNetworkLayerWeightCount, currentNetworkLayerFormat);

            // Create a resource for the weights so we can upload them.
            result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
                                                       D3D12_HEAP_FLAG_NONE,
                                                       &CD3DX12_RESOURCE_DESC::Buffer(weightBufferSize),
                                                       D3D12_RESOURCE_STATE_GENERIC_READ,
                                                       nullptr,
                                                       IID_PPV_ARGS(&s_weightStagingBuffers[currentLayerIndex]));
            TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

            // Map the upload resource and copy the weight data from the TSNC texture bundle into the upload heap.
            void* weightsData = nullptr;
            result            = s_weightStagingBuffers[currentLayerIndex]->Map(0, NULL, &weightsData);
            TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
            memcpy(weightsData, currentNetworkLayerWeightData, weightBufferSize);
            s_weightStagingBuffers[currentLayerIndex]->Unmap(0, nullptr);

            // We need to apply the optimized memory layout for coop vector path. Do this here instead of a copy.
            D3D12_LINEAR_ALGEBRA_MATRIX_CONVERSION_INFO conversionDescription;

            // Describe the source of the conversion.
            conversionDescription.SrcInfo.SrcSize     = weightBufferSize;
            conversionDescription.SrcInfo.SrcDataType = D3D12_LINEAR_ALGEBRA_DATATYPE_FLOAT16;
            conversionDescription.SrcInfo.SrcLayout   = D3D12_LINEAR_ALGEBRA_MATRIX_LAYOUT_COLUMN_MAJOR;
            conversionDescription.SrcInfo.SrcStride   = currentNetworkLayerOutputCount * elementSize;

            // Describe the destionation of the conversion.
            conversionDescription.DestInfo.DestSize     = 0;  // this is calculated by the call to GetLinearAlgebraMatrixConversionDestinationInfo below.
            conversionDescription.DestInfo.DestLayout   = D3D12_LINEAR_ALGEBRA_MATRIX_LAYOUT_MUL_OPTIMAL;
            conversionDescription.DestInfo.DestStride   = 0;  // since this is optimal layout its HW-dependant.
            conversionDescription.DestInfo.NumColumns   = currentNetworkLayerInputCount;
            conversionDescription.DestInfo.NumRows      = currentNetworkLayerOutputCount;
            conversionDescription.DestInfo.DestDataType = D3D12_LINEAR_ALGEBRA_DATATYPE_FLOAT16;

            // Calculate the destination size
            s_device->GetLinearAlgebraMatrixConversionDestinationInfo(&conversionDescription.DestInfo);

            weightBufferSize = conversionDescription.DestInfo.DestSize;

            // Create resource in GPU memory for the model layer weights.
            result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
                                                       D3D12_HEAP_FLAG_NONE,
                                                       &CD3DX12_RESOURCE_DESC::Buffer(conversionDescription.DestInfo.DestSize),
                                                       D3D12_RESOURCE_STATE_COMMON,
                                                       nullptr,
                                                       IID_PPV_ARGS(&s_weightBuffers[currentLayerIndex]));
            TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

            // Describe the addresses of both the source & destination buffers.
            conversionDescription.DataDesc.SrcVA  = s_weightStagingBuffers[currentLayerIndex]->GetGPUVirtualAddress();
            conversionDescription.DataDesc.DestVA = s_weightBuffers[currentLayerIndex]->GetGPUVirtualAddress();

            // Perform the conversion on the GPU.
            s_commandList->ConvertLinearAlgebraMatrix(&conversionDescription, 1);
            s_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(s_weightBuffers[currentLayerIndex], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));
        }
        else
        {
            const uint32_t elementSize = tsncGetValueSizeInBytes(currentNetworkLayerFormat);

            // Calculate the size of the resource we need to create for the network weights, after they have been converted.
            returnCode = tsncNetworkLayerGetConvertTargetSize(currentNetworkLayer, &weightBufferSize);
            TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

            // Create a resource for the weights so we can upload them.
            result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
                                                       D3D12_HEAP_FLAG_NONE,
                                                       &CD3DX12_RESOURCE_DESC::Buffer(weightBufferSize),
                                                       D3D12_RESOURCE_STATE_GENERIC_READ,
                                                       nullptr,
                                                       IID_PPV_ARGS(&s_weightStagingBuffers[currentLayerIndex]));
            TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CREATE_TEXTURE, getErrorMessage(ERROR_CREATE_TEXTURE));

            // Map the upload resource and copy the weight data from the TSNC texture bundle into the upload heap.
            void* weightsData = nullptr;
            result            = s_weightStagingBuffers[currentLayerIndex]->Map(0, NULL, &weightsData);
            TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

            // Convert the data into a format that is suitable for the fallback inference path.
            returnCode = tsncNetworkLayerConvert(weightsData, currentNetworkLayer);
            TSNC_RETURN_ON_ERROR_MSG(returnCode == TSNC_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

            s_weightStagingBuffers[currentLayerIndex]->Unmap(0, nullptr);

            // Create resource in GPU memory for the model layer weights.
            result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
                                                       D3D12_HEAP_FLAG_NONE,
                                                       &CD3DX12_RESOURCE_DESC::Buffer(weightBufferSize),
                                                       D3D12_RESOURCE_STATE_COMMON,
                                                       nullptr,
                                                       IID_PPV_ARGS(&s_weightBuffers[currentLayerIndex]));
            TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

            // Copy the weight buffer from the upload heap into GPU memory and transition the resource for pixel shader read.
            s_commandList->CopyBufferRegion(s_weightBuffers[currentLayerIndex], 0, s_weightStagingBuffers[currentLayerIndex], 0, weightBufferSize);
            s_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(s_weightBuffers[currentLayerIndex], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));
        }

        const uint32_t elementSize          = tsncGetValueSizeInBytes(currentNetworkLayerFormat);
        const uint32_t fmaVectorWidth       = 4;
        const uint32_t fmaVectorStride      = fmaVectorWidth * elementSize;
        const uint64_t sourceBiasBufferSize = (uint64_t)currentNetworkLayerBiasCount * elementSize;
        const uint64_t biasBufferSize       = (uint64_t)TSNC_ALIGN_UP(currentNetworkLayerBiasCount, fmaVectorWidth) * elementSize;

        // Create resource in GPU memory for the model layer biases.
        result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
                                                   D3D12_HEAP_FLAG_NONE,
                                                   &CD3DX12_RESOURCE_DESC::Buffer(TSNC_ALIGN_UP(biasBufferSize, sizeof(uint32_t))),
                                                   D3D12_RESOURCE_STATE_COMMON,
                                                   nullptr,
                                                   IID_PPV_ARGS(&s_biasesBuffers[currentLayerIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

        // Create a resource for the biases so we can upload them.
        result = s_device->CreateCommittedResource(&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
                                                   D3D12_HEAP_FLAG_NONE,
                                                   &CD3DX12_RESOURCE_DESC::Buffer(TSNC_ALIGN_UP(biasBufferSize, sizeof(uint32_t))),
                                                   D3D12_RESOURCE_STATE_GENERIC_READ,
                                                   nullptr,
                                                   IID_PPV_ARGS(&s_biasesStagingBuffers[currentLayerIndex]));
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));

        // Map the upload resource and copy the bias data from the TSNC texture bundle into the upload heap.
        void* biasData = nullptr;
        result         = s_biasesStagingBuffers[currentLayerIndex]->Map(0, NULL, &biasData);
        TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_TSNC_LAYER, getErrorMessage(ERROR_GET_TSNC_LAYER));
        memcpy(biasData, currentNetworkLayerBiasData, sourceBiasBufferSize);
        memset(TSNC_VOID_PTR_INC(biasData, sourceBiasBufferSize), 0, biasBufferSize - sourceBiasBufferSize);
        s_biasesStagingBuffers[currentLayerIndex]->Unmap(0, nullptr);

        // Copy the bias buffer from the upload heap into GPU memory and transition the resource for pixel shader read.
        s_commandList->CopyBufferRegion(s_biasesBuffers[currentLayerIndex], 0, s_biasesStagingBuffers[currentLayerIndex], 0, biasBufferSize);
        s_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(s_biasesBuffers[currentLayerIndex], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE));

        // Create shader resource view for the weights & biases.
        const uint32_t srvDescriptorSize = s_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        if (s_featureSupport.supportLinearAlgebra)
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDescription;
            ZeroMemory(&shaderResourceViewDescription, sizeof(shaderResourceViewDescription));
            shaderResourceViewDescription.Shader4ComponentMapping    = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            shaderResourceViewDescription.Format                     = DXGI_FORMAT_R32_TYPELESS;
            shaderResourceViewDescription.ViewDimension              = D3D12_SRV_DIMENSION_BUFFER;
            shaderResourceViewDescription.Buffer.FirstElement        = 0;
            shaderResourceViewDescription.Buffer.Flags               = D3D12_BUFFER_SRV_FLAG_RAW;
            shaderResourceViewDescription.Buffer.StructureByteStride = 0;
            shaderResourceViewDescription.Buffer.NumElements         = TSNC_ALIGN_UP(biasBufferSize, sizeof(uint32_t)) / sizeof(uint32_t);

            CD3DX12_CPU_DESCRIPTOR_HANDLE biasesHandle(s_srvHeap->GetCPUDescriptorHandleForHeapStart());
            biasesHandle.Offset(latentCount + currentLayerIndex, srvDescriptorSize);
            s_device->CreateShaderResourceView(s_biasesBuffers[currentLayerIndex], &shaderResourceViewDescription, biasesHandle);

            shaderResourceViewDescription.Buffer.NumElements = TSNC_ALIGN_UP(weightBufferSize, sizeof(uint32_t)) / sizeof(uint32_t);

            CD3DX12_CPU_DESCRIPTOR_HANDLE weightHandle(s_srvHeap->GetCPUDescriptorHandleForHeapStart());
            weightHandle.Offset(latentCount + layerCount + currentLayerIndex, srvDescriptorSize);
            s_device->CreateShaderResourceView(s_weightBuffers[currentLayerIndex], &shaderResourceViewDescription, weightHandle);
        }
        else
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDescription;
            ZeroMemory(&shaderResourceViewDescription, sizeof(shaderResourceViewDescription));
            shaderResourceViewDescription.Shader4ComponentMapping    = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            shaderResourceViewDescription.Format                     = DXGI_FORMAT_UNKNOWN;
            shaderResourceViewDescription.ViewDimension              = D3D12_SRV_DIMENSION_BUFFER;
            shaderResourceViewDescription.Buffer.FirstElement        = 0;
            shaderResourceViewDescription.Buffer.Flags               = D3D12_BUFFER_SRV_FLAG_NONE;
            shaderResourceViewDescription.Buffer.StructureByteStride = fmaVectorStride;
            shaderResourceViewDescription.Buffer.NumElements         = (uint32_t)(biasBufferSize / fmaVectorStride);

            CD3DX12_CPU_DESCRIPTOR_HANDLE biasesHandle(s_srvHeap->GetCPUDescriptorHandleForHeapStart());
            biasesHandle.Offset(latentCount + currentLayerIndex, srvDescriptorSize);
            s_device->CreateShaderResourceView(s_biasesBuffers[currentLayerIndex], &shaderResourceViewDescription, biasesHandle);

            shaderResourceViewDescription.Buffer.NumElements = weightBufferSize / fmaVectorStride;

            CD3DX12_CPU_DESCRIPTOR_HANDLE weightHandle(s_srvHeap->GetCPUDescriptorHandleForHeapStart());
            weightHandle.Offset(latentCount + layerCount + currentLayerIndex, srvDescriptorSize);
            s_device->CreateShaderResourceView(s_weightBuffers[currentLayerIndex], &shaderResourceViewDescription, weightHandle);
        }
    }

    return APPLICATION_OK;
}

static ApplicationErrorCode renderFrame()
{
    HRESULT result = S_OK;

    // Create a vertex buffer view.
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
    vertexBufferView.BufferLocation = s_vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes  = sizeof(Vertex);
    vertexBufferView.SizeInBytes    = sizeof(s_vertices);

    // Set up the viewport and scissor regions.
    CD3DX12_VIEWPORT viewport         = CD3DX12_VIEWPORT(0.0f, 0.0f, (float)WIDTH, (float)HEIGHT);
    CD3DX12_RECT     scissorRectangle = CD3DX12_RECT(0, 0, (uint64_t)WIDTH, (uint64_t)HEIGHT);

    // Reset the command allocator and command list.
    result = s_commandAllocators[s_frameIndex]->Reset();
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CLOSE_COMMAND_LIST, getErrorMessage(ERROR_CLOSE_COMMAND_LIST));
    result = s_commandList->Reset(s_commandAllocators[s_frameIndex], s_pipelineState);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CLOSE_COMMAND_LIST, getErrorMessage(ERROR_CLOSE_COMMAND_LIST));

    // Record the commands for this frame.
    const uint32_t                rtvDescriptorSize = s_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(s_rtvHeap->GetCPUDescriptorHandleForHeapStart(), s_frameIndex, rtvDescriptorSize);

    s_commandList->SetGraphicsRootSignature(s_rootSignature);
    s_commandList->SetDescriptorHeaps(1, &s_srvHeap);
    s_commandList->SetGraphicsRootDescriptorTable(0, s_srvHeap->GetGPUDescriptorHandleForHeapStart());
    s_commandList->RSSetViewports(1, &viewport);
    s_commandList->RSSetScissorRects(1, &scissorRectangle);
    s_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(s_renderTargets[s_frameIndex], D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET));
    s_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
    s_commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    s_commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
    s_commandList->EndQuery(s_queryHeap, D3D12_QUERY_TYPE_TIMESTAMP, QUERY_BEGIN);
    s_commandList->DrawInstanced(6, 1, 0, 0);
    s_commandList->EndQuery(s_queryHeap, D3D12_QUERY_TYPE_TIMESTAMP, QUERY_END);
    s_commandList->ResolveQueryData(s_queryHeap, D3D12_QUERY_TYPE_TIMESTAMP, QUERY_BEGIN, QUERY_COUNT, s_queryBuffers[s_frameIndex], 0);
    s_commandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(s_renderTargets[s_frameIndex], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT));

    // Close and execute the command list we recorded for the frame.
    result = s_commandList->Close();
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_CLOSE_COMMAND_LIST, getErrorMessage(ERROR_CLOSE_COMMAND_LIST));
    s_commandQueue->ExecuteCommandLists(1, (ID3D12CommandList* const*)&(s_commandList));
    result = s_swapChain->Present(0, 0);
    TSNC_RETURN_ON_ERROR_MSG(result == S_OK, ERROR_GET_SWAP_CHAIN_BUFFER, getErrorMessage(ERROR_GET_SWAP_CHAIN_BUFFER));

    // Wait for the GPU to run the frame.
    waitForGpu();

    // Read the timestamps back for the GPU work
    uint64_t* timestampValues = nullptr;

    if (s_queryBuffers[s_frameIndex]->Map(0, NULL, (void**)&timestampValues) == S_OK)
    {
        const uint64_t beginTick = timestampValues[QUERY_BEGIN];
        const uint64_t endTick   = timestampValues[QUERY_END];

        s_queryBuffers[s_frameIndex]->Unmap(0, NULL);

        if (endTick > beginTick)
        {
            const double frameMs = (double)(endTick - beginTick) / s_gpuTicksPerMs;

            s_accumMs += frameMs;
            s_frameCount++;

            if (s_frameCount >= STATS_WINDOW)
            {
                const double avgMs  = s_accumMs / (double)s_frameCount;
                const double avgFps = (avgMs > 0.0) ? (1000.0 / avgMs) : 0.0;

                wchar_t title[128];

                swprintf_s(title, L"Intel(R) Texture Set Neural Compression - %.3f ms / %.1f FPS (%s)", avgMs, avgFps, s_featureSupport.supportLinearAlgebra ? L"LinAlg" : L"FMA");
                SetWindowTextW(s_hwnd, title);

                s_accumMs    = 0.0;
                s_frameCount = 0;
            }
        }
    }

    return APPLICATION_OK;
}

// Destroy the resources we created for the sample.
static ApplicationErrorCode destroyResources()
{
    // Destroy TSNC latent surface resources.
    for (uint32_t currentLatentIndex = 0; currentLatentIndex < TSNC_TEXTURE_BUNDLE_MAX_LATENTS; currentLatentIndex++)
    {
        if (s_latentTextures[currentLatentIndex])
            s_latentTextures[currentLatentIndex]->Release();

        if (s_textureUploadHeap[currentLatentIndex])
            s_textureUploadHeap[currentLatentIndex]->Release();
    }

    // Destroy TSNC network layer resources.
    for (uint32_t currentLayerIndex = 0; currentLayerIndex < TSNC_TEXTURE_BUNDLE_MAX_LAYERS; currentLayerIndex++)
    {
        if (s_weightBuffers[currentLayerIndex])
            s_weightBuffers[currentLayerIndex]->Release();

        if (s_biasesBuffers[currentLayerIndex])
            s_biasesBuffers[currentLayerIndex]->Release();

        if (s_weightStagingBuffers[currentLayerIndex])
            s_weightStagingBuffers[currentLayerIndex]->Release();

        if (s_biasesStagingBuffers[currentLayerIndex])
            s_biasesStagingBuffers[currentLayerIndex]->Release();
    }

    // Destroy the rest of the sample's resources.
    for (uint32_t currentBackBufferIndex = 0; currentBackBufferIndex < BACKBUFFER_COUNT; currentBackBufferIndex++)
    {
        s_queryBuffers[currentBackBufferIndex]->Release();
        s_renderTargets[currentBackBufferIndex]->Release();
        s_commandAllocators[currentBackBufferIndex]->Release();
    }

    s_dxcIncludeHandler->Release();
    s_dxcCompiler->Release();
    s_dxcUtils->Release();
    s_vertexBuffer->Release();
    s_pipelineState->Release();
    s_fence->Release();
    s_commandList->Release();
    s_rootSignature->Release();
    s_rtvHeap->Release();
    s_srvHeap->Release();
    s_swapChain->Release();
    s_commandQueue->Release();
    s_device->Release();

    CloseHandle(s_fenceEvent);
    return APPLICATION_OK;
}

static const char* const s_errorStrings[ERROR_COUNT] = {
    "OK",                                                // APPLICATION_OK
    "[ERROR] Unable to create DXGIFactory",              // ERROR_CREATE_FACTORY
    "[ERROR] Unable to get D3D12 debug interface",       // ERROR_GET_DEBUG_INTERFACE
    "[ERROR] Unable to enable experimental",             // ERROR_ENABLE_EXPERIMENTAL
    "[ERROR] Unable to check D3D12 features",            // ERROR_CHECK_FEATURES
    "[ERROR] Unable to create D3D12 device",             // ERROR_CREATE_DEVICE
    "[ERROR] Unable to create command queue",            // ERROR_CREATE_COMMAND_QUEUE
    "[ERROR] Unable to create swap chain",               // ERROR_CREATE_SWAP_CHAIN
    "[ERROR] Unable to make window association",         // ERROR_MAKE_WINDOW_ASSOCIATION
    "[ERROR] Unable to query swap chain interface",      // ERROR_QUERY_SWAP_CHAIN_INTERFACE
    "[ERROR] Unable to get swap chain buffer",           // ERROR_GET_SWAP_CHAIN_BUFFER,
    "[ERROR] Unable to create RTV descriptor heap",      // ERROR_CREATE_RTV_HEAP
    "[ERROR] Unable to create SRV descriptor heap",      // ERROR_CREATE_SRV_HEAP
    "[ERROR] Unable to create command allocator",        // ERROR_CREATE_COMMAND_ALLOCATOR
    "[ERROR] Unable to create DXC instance",             // ERROR_CREATE_DXC
    "[ERROR] Unable to create root signature",           // ERROR_CREATE_ROOT_SIGNATURE
    "[ERROR] Unable to create graphics pipeline state",  // ERROR_CREATE_PIPELINE_STATE
    "[ERROR] Unable to create command list",             // ERROR_CREATE_COMMAND_LIST
    "[ERROR] Unable to create vertex buffer",            // ERROR_CREATE_VERTEX_BUFFER
    "[ERROR] Unable to create constant buffer",          // ERROR_CREATE_CONSTANT_BUFFER
    "[ERROR] Unable to create latent texture",           // ERROR_CREATE_TEXTURE
    "[ERROR] Unable to compile vertex shader",           // ERROR_COMPILE_VERTEX_SHADER
    "[ERROR] Unable to compile pixel shader",            // ERROR_COMPILE_PIXEL_SHADER
    "[ERROR] Unable to load TSNC file",                  // ERROR_LOAD_TSNC_FILE
    "[ERROR] Unable to create TSNC bundle.",             // ERROR_CREATE_TSNC_BUNDLE
    "[ERROR] Unable to get TSNC latent property",        // ERROR_GET_TSNC_LATENT
    "[ERROR] Unable to create TSNC latent texture",      // ERROR_CREATE_TSNC_LATENT_TEXTURE
    "[ERROR] Unable to create TSNC latent upload heap",  // ERROR_CREATE_TSNC_LATENT_UPLOAD_HEAP
    "[ERROR] Unable to get TSNC network layer",          // ERROR_GET_TSNC_LAYER
    "[ERROR] Unable to malloc memory",                   // ERROR_OUT_OF_MEMORY
    "[ERROR] Unable to close command list",              // ERROR_CLOSE_COMMAND_LIST
    "[ERROR] Unable to create fence",                    // ERROR_CREATE_FENCE
    "[ERROR] Unable to compile shader",                  // ERROR_COMPILE_SHADER
    "[ERROR] Wait for GPU failed",                       // ERROR_WAIT_FOR_GPU
    "[ERROR] Unable to get TSNC activation function",    // ERROR_GET_TSNC_ACTIVATION
    "[ERROR] Unable to create query heap",               // ERROR_CREATE_QUERY_HEAP
    "[ERROR] Unable to create query readback",           // ERROR_CREATE_QUERY_READBACK
};

static const char* getErrorMessage(ApplicationErrorCode code)
{
    TSNC_STATIC_ASSERT(TSNC_ARRAY_ELEMENT_COUNT(s_errorStrings) == ERROR_COUNT);

    if (code >= 0 && code < ERROR_COUNT)
        return s_errorStrings[code];

    return "Unknown error";
}
