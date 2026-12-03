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

#if !defined(TSNC_DECODER_GPU_H)
#    define TSNC_DECODER_GPU_H

#    include <host/tsnc_shared/tsnc_error.h>
#    include <host/tsnc_shared/tsnc_texture_bundle.h>
#    include <tsnc_cli_logger.h>

// Opaque state for the Direct3D 12 compute decode backend.
typedef struct GpuDecodeContext GpuDecodeContext;

// Convert a name reported by --gpu-list into its index. Returns false for malformed names.
bool gpuDecodeParseGpuName(const char* gpuName, uint32_t* outGpuIndex);

// Write the set of GPUs that can run the decoder to the logger.
TsncReturnCode gpuDecodeListGpus(TsncCliLogger* logger);

// Create the device, upload the bundle and build the decode pipeline. The output buffers are
// sized from the largest mip level that will be decoded so they can be reused for every level.
TsncReturnCode gpuDecodeContextCreate(TsncTextureBundle* textureBundle,
                                      uint32_t           gpuIndex,
                                      uint32_t           outputImageCount,
                                      uint32_t           maxOutputWidth,
                                      uint32_t           maxOutputHeight,
                                      char*              outGpuDescription,
                                      size_t             gpuDescriptionCapacity,
                                      TsncCliLogger*     logger,
                                      GpuDecodeContext** outContext);

// Decode one output mip level into caller-owned RGBA8 images, one per output image.
TsncReturnCode gpuDecodeMipLevel(GpuDecodeContext* context, uint32_t outputWidth, uint32_t outputHeight, uint32_t outputMipLevel, uint32_t outputTotalMipLevel, uint32_t* const* outputImageData);

void gpuDecodeContextDestroy(GpuDecodeContext* context);

#endif  // #if !defined(TSNC_DECODER_GPU_H)
