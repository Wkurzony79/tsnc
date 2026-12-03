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

#include "tsnc_compress_constants.h"

#include <agility/include/d3d12.h>
#include <host/tsnc_compress/tsnc_compress.h>
#include <host/tsnc_shared/tsnc_bc1.h>

#define DEPTH_COUNT                       (3)
#define OUTPUT_COUNT                      (3)
#define ACTIVATION_COUNT                  (3)
#define BACKWARD_SHADER_PERMUTATION_COUNT (DEPTH_COUNT * OUTPUT_COUNT * ACTIVATION_COUNT)
#define SCRATCH_BUFFER_SIZE               (4096)

typedef struct TsncCompressLatent_Private
{
    uint32_t          dataElements;
    uint32_t          mipCount;
    float             uvShifts[2];
    ConstantDimension dimensions[TSNC_TEXTURE_MAX_MIP_LEVELS];
    ID3D12Resource*   data;
    ID3D12Resource*   uploadData;
    ID3D12Resource*   dimensionsBuffer;
    ID3D12Resource*   dimensionsUploadBuffer;
    ID3D12Resource*   offsetsBuffer;
    ID3D12Resource*   offsetsUploadBuffer;
    ID3D12Resource*   constantBuffer;
    ID3D12Resource*   constantUploadBuffer;
} TsncCompressLatent_Private;

typedef struct TsncCompressTextureCollection_Private
{
    TsncCompressTexture textures[COMPRESS_MAX_PACKED_TEXTURE_COUNT];
    uint32_t            textureCount;
} TsncCompressTextureCollection_Private;

typedef struct TsncCompressContext_Private
{
    TsncCompressParameters parameters;
    int32_t                packedInputCount;
    uint32_t               inputChannelCount;
    bool                   gpuKicked;
    bool                   commandListOpen;
    bool                   commandSubmissionPending;
    bool                   compressionResourcesCreated;
    bool                   compressionFailed;
    bool                   optimizerSnapshotEnabled;
    uint32_t               completedIterationCount;
    uint32_t               descriptorHeapPersistentCount;
    uint32_t               optimizerElementCount;
    uint32_t               mlpOptimizerOffsets[TSNC_TEXTURE_BUNDLE_MAX_LAYERS];
    uint32_t               latentOptimizerOffsets[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    float                  currentLearningRateForMlp;
    float                  currentLearningRateForLatent;
    TsncAllocationFunction allocate;
    TsncFreeFunction       free;
    uint64_t               inputHash;
    uint64_t               randomState;

    ID3D12Device*              device;
    ID3D12CommandQueue*        commandQueue;
    ID3D12GraphicsCommandList* commandList;
    ID3D12CommandAllocator*    commandAllocator;
    ID3D12Fence*               fence;
    HANDLE                     fenceEvent;
    uint64_t                   fenceValue;

    ID3D12PipelineState* backwardComputeState[BACKWARD_SHADER_PERMUTATION_COUNT];
    ID3D12PipelineState* adamComputeState;
    ID3D12PipelineState* initLatentComputeState;

    ID3D12RootSignature* backwardRootSignature[OUTPUT_COUNT];
    ID3D12RootSignature* adamRootSignature;
    ID3D12RootSignature* initLatentRootSignature;

    ID3D12DescriptorHeap* descriptorHeap;
    uint32_t              descriptorHeapHandleIncrementSize;
    uint32_t              descriptorHeapCurrentIndex;
    ID3D12DescriptorHeap* samplerDescriptorHeap;
    uint32_t              samplerDescriptorHeapHandleIncrementSize;

    D3D12_GPU_DESCRIPTOR_HANDLE backwardBaseSrv;
    D3D12_GPU_DESCRIPTOR_HANDLE backwardBaseUav;
    D3D12_GPU_VIRTUAL_ADDRESS   backwardCbvAddress;

    ID3D12Resource*            inputUploadResource[COMPRESS_MAX_PACKED_TEXTURE_COUNT];
    ID3D12Resource*            inputResource[COMPRESS_MAX_PACKED_TEXTURE_COUNT];
    TsncCompressLatent_Private latents[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];
    ID3D12Resource*            backwardConstantBuffer;
    ID3D12Resource*            backwardConstantUploadBuffer;
    ID3D12Resource*            hashBuffer;
    ID3D12Resource*            hashUploadBuffer;
    uint32_t                   hashBufferElementCount;
    ID3D12Resource*            mlpLayerBuffers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS];
    ID3D12Resource*            mlpLayerUploadBuffers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS];
    uint32_t                   mlpLayerElementCount[TSNC_TEXTURE_BUNDLE_MAX_LAYERS];
    ID3D12Resource*            constantRingBuffer;
    ID3D12Resource*            constantUploadRingBuffer;
    ID3D12Resource*            optimizerSnapshotReadbackBuffer;
    uint32_t                   constantRingIndex;

    float colorTransform[COMPRESS_MAX_PACKED_OUTPUT_CHANNELS * COMPRESS_MAX_PACKED_OUTPUT_CHANNELS];
    float inverseColorTransform[COMPRESS_MAX_PACKED_OUTPUT_CHANNELS * COMPRESS_MAX_PACKED_OUTPUT_CHANNELS];
    float colorMean[COMPRESS_MAX_PACKED_OUTPUT_CHANNELS];

    TsncCompressTextureCollection_Private outputTextures;

    uint8_t scratchBuffer[SCRATCH_BUFFER_SIZE];
} TsncCompressContext_Private;

TsncReturnCode tsncCompressPrivateGetOptionsForPreset(TsncCompressQualityPreset preset, TsncCompressParameters* outOptions);
TsncReturnCode tsncCompressPrivateGetCompressedBufferSize(const TsncCompressTextureDescription* description, size_t* outSize);
TsncReturnCode tsncCompressPrivateContextCreate(const TsncContextParameters* contextParameters, TsncCompressContext* outContext);
TsncReturnCode tsncCompressPrivateGetCompressedBundleDataSize(const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, size_t* outSize);
TsncReturnCode tsncCompressPrivatePrepare(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, bool enableTelemetry);
TsncReturnCode tsncCompressPrivateResetCommandRecording(TsncCompressContext_Private* context);
TsncReturnCode tsncCompressPrivateRecordIterations(TsncCompressContext_Private* context, uint32_t iterationCount, bool captureFinalIterationTelemetry);
TsncReturnCode tsncCompressPrivateSubmit(TsncCompressContext_Private* context, bool waitForCompletion);
TsncReturnCode tsncCompressPrivateWait(TsncCompressContext_Private* context);
TsncReturnCode tsncCompressPrivateCreateTextureBundle(TsncCompressContext_Private* context, TsncTextureBundle* outTextureBundle, void* dataBuffer, size_t dataBufferSize);
TsncReturnCode tsncCompressPrivateMapOptimizerSnapshot(TsncCompressContext_Private* context, const BufferGradient** outValues);
void           tsncCompressPrivateUnmapOptimizerSnapshot(TsncCompressContext_Private* context);
void           tsncCompressPrivateReleaseCompressionResources(TsncCompressContext_Private* context);
TsncReturnCode tsncCompressPrivateReleaseContext(TsncCompressContext* context);
