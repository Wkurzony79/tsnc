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

#include <host/tsnc_compress/tsnc_compress.h>

/// Controls optimizer telemetry collection for a resumable compression session.
///
/// @ingroup tsnc
typedef enum TsncCompressSessionTelemetryMode
{
    TSNC_COMPRESS_SESSION_TELEMETRY_DISABLED = 0,  //< Do not allocate or record optimizer telemetry snapshots.
    TSNC_COMPRESS_SESSION_TELEMETRY_ENABLED  = 1   //< Record optimizer telemetry at the end of each iteration chunk.
} TsncCompressSessionTelemetryMode;

/// The externally visible state of a resumable compression session.
///
/// @ingroup tsnc
typedef enum TsncCompressSessionState
{
    TSNC_COMPRESS_SESSION_STATE_IDLE     = 0,  //< The context does not contain an active compression session.
    TSNC_COMPRESS_SESSION_STATE_READY    = 1,  //< The session can execute more iterations or create a checkpoint.
    TSNC_COMPRESS_SESSION_STATE_COMPLETE = 2,  //< All requested iterations have completed and the session can be finalized.
    TSNC_COMPRESS_SESSION_STATE_FAILED   = 3   //< A GPU or internal error occurred; cancel the session before reusing the context.
} TsncCompressSessionState;

/// Progress and learning-rate information for a resumable compression session.
///
/// @ingroup tsnc
typedef struct TsncCompressSessionStatus
{
    TsncCompressSessionState state;                         //< The current externally visible session state.
    uint32_t                 completedIterationCount;       //< The number of training iterations completed by the GPU.
    uint32_t                 totalIterationCount;           //< The total number of iterations requested when the session began.
    float                    currentLearningRateForMlp;     //< The MLP learning rate after the latest completed iteration.
    float                    currentLearningRateForLatent;  //< The latent learning rate after the latest completed iteration.
} TsncCompressSessionStatus;

/// A contiguous range within a <c>TsncCompressTelemetryValue</c> array.
///
/// @ingroup tsnc
typedef struct TsncCompressTelemetryRange
{
    uint32_t firstValueIndex;  //< The zero-based index of the first value in the range.
    uint32_t valueCount;       //< The number of values in the range.
} TsncCompressTelemetryRange;

/// Describes telemetry storage for one MLP layer.
///
/// Weights use input-major ordering. The weight connecting input
/// <c>inputIndex</c> to output neuron <c>outputIndex</c> is located at
/// <c>weights.firstValueIndex + inputIndex * outputCount + outputIndex</c>.
/// A neuron's bias is located at <c>biases.firstValueIndex + outputIndex</c>.
///
/// @ingroup tsnc
typedef struct TsncCompressMlpTelemetryLayout
{
    uint32_t                   inputCount;   //< The number of inputs to the layer.
    uint32_t                   outputCount;  //< The number of output neurons in the layer.
    TsncCompressTelemetryRange weights;      //< The telemetry range containing all layer weights.
    TsncCompressTelemetryRange biases;       //< The telemetry range containing all layer biases.
} TsncCompressMlpTelemetryLayout;

/// Describes telemetry storage for one latent surface.
///
/// Each mip stores one interpolation value per texel followed by six endpoint
/// values per BC1 block. For a texel at <c>(x, y)</c>, its interpolation value
/// is at <c>values.firstValueIndex + mipValueOffsets[mip] + y * mipWidth + x</c>.
/// The containing block's endpoint values immediately follow the mip's texel
/// values in endpoint-0 RGB, endpoint-1 RGB order.
///
/// @ingroup tsnc
typedef struct TsncCompressLatentTelemetryLayout
{
    uint32_t                   width;                                         //< The width of mip level zero, in texels.
    uint32_t                   height;                                        //< The height of mip level zero, in texels.
    uint32_t                   mipCount;                                      //< The number of mip levels represented by this surface.
    uint32_t                   mipValueOffsets[TSNC_TEXTURE_MAX_MIP_LEVELS];  //< Per-mip offsets relative to <c>values.firstValueIndex</c>.
    TsncCompressTelemetryRange values;                                        //< The telemetry range containing all latent parameters.
} TsncCompressLatentTelemetryLayout;

/// Describes the stable ordering of values in a telemetry checkpoint.
///
/// @ingroup tsnc
typedef struct TsncCompressTelemetryLayout
{
    uint32_t                          valueCount;                                 //< The total number of telemetry values in one checkpoint.
    uint32_t                          mlpLayerCount;                              //< The number of populated entries in <c>mlpLayers</c>.
    TsncCompressMlpTelemetryLayout    mlpLayers[TSNC_TEXTURE_BUNDLE_MAX_LAYERS];  //< Layouts for MLP layers in network order.
    uint32_t                          latentCount;                                //< The number of populated entries in <c>latents</c>.
    TsncCompressLatentTelemetryLayout latents[TSNC_TEXTURE_BUNDLE_MAX_LATENTS];   //< Layouts for latent surfaces in bundle order.
} TsncCompressTelemetryLayout;

/// Optimizer values captured for one trainable scalar.
///
/// @ingroup tsnc
typedef struct TsncCompressTelemetryValue
{
    float value;         //< The parameter value after the captured Adam update.
    float gradient;      //< The gradient consumed by the captured Adam update.
    float firstMoment;   //< The updated Adam first-moment accumulator.
    float secondMoment;  //< The updated Adam second-moment accumulator.
    float delta;         //< The signed delta applied to <c>value</c> by the captured update.
} TsncCompressTelemetryValue;

/// Metadata associated with one optimizer telemetry checkpoint.
///
/// @ingroup tsnc
typedef struct TsncCompressTelemetryCheckpoint
{
    uint32_t completedIterationCount;       //< The number of completed iterations represented by the checkpoint.
    uint32_t valueCount;                    //< The number of values written to the caller's telemetry array.
    float    currentLearningRateForMlp;     //< The MLP learning rate used by the captured update.
    float    currentLearningRateForLatent;  //< The latent learning rate used by the captured update.
} TsncCompressTelemetryCheckpoint;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Begin a resumable compression session.
///
/// This function validates and copies the compression configuration, creates
/// the resources required for training, submits their initialization work, and
/// waits for that work to complete. On success the context is in
/// <c>TSNC_COMPRESS_SESSION_STATE_READY</c>, unless the requested iteration
/// count is zero, in which case it is in
/// <c>TSNC_COMPRESS_SESSION_STATE_COMPLETE</c>.
///
/// The image data referenced by <c>inputTextures</c> only needs to remain valid
/// for the duration of this call. A context can contain at most one active
/// compression session. The collection must contain 2 through 12 input textures
/// and 6 through 12 channels in total.
///
/// @param [in,out] context              A compression context created using <c>tsncCompressContextCreate</c>.
/// @param [in]     parameters           The compression parameters to copy into the session.
/// @param [in]     inputTextures        The input texture collection to upload and compress.
/// @param [in]     telemetryMode        Controls whether optimizer telemetry snapshots are collected.
///
/// @retval
/// TSNC_OK                             The session was initialized successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             One or more required pointers were <c>NULL</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         A parameter, input texture description, or telemetry mode was invalid.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context already contains active or pending compression work.
/// @retval
/// TSNC_ERROR_OUT_OF_MEMORY            A required CPU or GPU allocation failed.
/// @retval
/// TSNC_ERROR_DX12_ERROR               A DirectX 12 operation failed.
///
/// @see tsncCompressSessionRunIterations
/// @see tsncCompressSessionCancel
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionBegin(TsncCompressContext* context, const TsncCompressParameters* parameters, const TsncCompressTextureCollection* inputTextures, TsncCompressSessionTelemetryMode telemetryMode);

/// Execute a bounded number of iterations in a resumable compression session.
///
/// The function records and submits up to <c>iterationCount</c> iterations,
/// clamped to the number remaining in the session, and waits for the submitted
/// GPU work to complete. Returning from this function establishes a safe
/// checkpoint boundary. Calling it again resumes from the next iteration.
///
/// Pause is represented by not calling this function. Since submitted DirectX
/// 12 work cannot be recalled, cancellation can take effect only after this
/// function returns.
///
/// @param [in,out] context              The context containing the active session.
/// @param [in]     iterationCount       The maximum number of iterations to execute. Must be greater than zero.
/// @param [out]    outStatus            Receives the session status after the chunk completes.
///
/// @retval
/// TSNC_OK                             The iteration chunk completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             <c>context</c> or <c>outStatus</c> was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         <c>iterationCount</c> was zero or the session has already completed.
/// @retval
/// TSNC_ERROR_NOT_INITIALIZED          The context does not contain an active session.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
/// @retval
/// TSNC_ERROR_DX12_ERROR               A DirectX 12 operation failed.
///
/// @see tsncCompressSessionGetStatus
/// @see tsncCompressSessionCreateCheckpoint
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionRunIterations(TsncCompressContext* context, uint32_t iterationCount, TsncCompressSessionStatus* outStatus);

/// Query the current state and progress of a resumable compression session.
///
/// This function does not wait for GPU work and does not provide cross-thread
/// synchronization. The context must be externally synchronized if it is used
/// by more than one thread.
///
/// @param [in]  context                 The compression context to query.
/// @param [out] outStatus               Receives the current session status.
///
/// @retval
/// TSNC_OK                             The status was returned successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             <c>context</c> or <c>outStatus</c> was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionGetStatus(const TsncCompressContext* context, TsncCompressSessionStatus* outStatus);

/// Query the stable MLP and latent layout of optimizer telemetry checkpoints.
///
/// The layout is available after <c>tsncCompressSessionBegin</c> succeeds and
/// remains unchanged for the lifetime of that session. It can be used to
/// allocate a <c>TsncCompressTelemetryValue</c> array and to map UI selections
/// to values returned by <c>tsncCompressSessionReadTelemetry</c>.
///
/// @param [in]  context                 The context containing the active session.
/// @param [out] outLayout               Receives the telemetry layout.
///
/// @retval
/// TSNC_OK                             The layout was returned successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             <c>context</c> or <c>outLayout</c> was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_NOT_INITIALIZED          The context does not contain an active session.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
///
/// @see tsncCompressSessionReadTelemetry
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionGetTelemetryLayout(const TsncCompressContext* context, TsncCompressTelemetryLayout* outLayout);

/// Read optimizer telemetry captured by the latest completed iteration chunk.
///
/// <c>tsncCompressSessionRunIterations</c> captures the final iteration in each
/// submitted chunk. This function copies that complete snapshot to
/// <c>outValues</c>. Repeated calls without another iteration return the same
/// checkpoint. The caller owns the output array and any history retained from
/// prior checkpoints.
///
/// @param [in,out] context              The context containing the active session.
/// @param [out]    outValues            An array that receives the packed telemetry values.
/// @param [in]     valueCapacity        The number of entries available in <c>outValues</c>.
/// @param [out]    outCheckpoint        Receives metadata identifying the captured optimizer step.
///
/// @retval
/// TSNC_OK                             The telemetry checkpoint was copied successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             One or more required pointers were <c>NULL</c>.
/// @retval
/// TSNC_ERROR_NOT_ENOUGH_MEMORY        <c>valueCapacity</c> is smaller than the layout's <c>valueCount</c>.
/// @retval
/// TSNC_ERROR_NOT_INITIALIZED          The context does not contain an active session or no iteration has completed.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
/// @retval
/// TSNC_ERROR_DX12_ERROR               A DirectX 12 readback operation failed.
///
/// @see tsncCompressSessionGetTelemetryLayout
/// @see tsncCompressSessionRunIterations
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionReadTelemetry(TsncCompressContext* context, TsncCompressTelemetryValue* outValues, uint32_t valueCapacity, TsncCompressTelemetryCheckpoint* outCheckpoint);

/// Create an intermediate texture bundle from the current session state.
///
/// The function reads the current MLP and latent data back from the GPU and
/// assembles a valid texture bundle without ending the session. Training can
/// resume with <c>tsncCompressSessionRunIterations</c> after this call.
/// At least one iteration must have completed.
///
/// The caller owns <c>dataBuffer</c>. Its required size can be obtained using
/// <c>tsncCompressGetCompressedBundleDataSize</c>. Pointers stored in
/// <c>outTextureBundle</c> refer to this buffer, which must remain valid for as
/// long as the checkpoint bundle is used.
///
/// @param [in,out] context              The context containing the active session.
/// @param [out]    dataBuffer           Caller-owned storage for the checkpoint bundle data.
/// @param [in]     dataBufferSize       The size of <c>dataBuffer</c>, in bytes.
/// @param [out]    outTextureBundle     Receives the intermediate texture bundle.
///
/// @retval
/// TSNC_OK                             The checkpoint bundle was created successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             One or more required pointers were <c>NULL</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         <c>dataBufferSize</c> was zero or no iteration has completed.
/// @retval
/// TSNC_ERROR_NOT_INITIALIZED          The context does not contain an active session.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
/// @retval
/// TSNC_ERROR_OUT_OF_MEMORY            <c>dataBuffer</c> was too small or a readback allocation failed.
/// @retval
/// TSNC_ERROR_DX12_ERROR               A DirectX 12 operation failed.
///
/// @see tsncCompressGetCompressedBundleDataSize
/// @see tsncCompressSessionFinish
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionCreateCheckpoint(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle);

/// Create the final texture bundle and end a completed compression session.
///
/// All iterations requested by <c>tsncCompressSessionBegin</c> must have
/// completed before this function is called. On success, all session resources
/// are released and the context returns to
/// <c>TSNC_COMPRESS_SESSION_STATE_IDLE</c>.
///
/// The caller owns <c>dataBuffer</c>. Its required size can be obtained using
/// <c>tsncCompressGetCompressedBundleDataSize</c>. Pointers stored in
/// <c>outTextureBundle</c> refer to this buffer, which must remain valid for as
/// long as the texture bundle is used.
///
/// @param [in,out] context              The context containing the completed session.
/// @param [out]    dataBuffer           Caller-owned storage for the final texture bundle data.
/// @param [in]     dataBufferSize       The size of <c>dataBuffer</c>, in bytes.
/// @param [out]    outTextureBundle     Receives the final texture bundle.
///
/// @retval
/// TSNC_OK                             The bundle was created and the session ended successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER             One or more required pointers were <c>NULL</c>.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT         <c>dataBufferSize</c> was zero or iterations remain.
/// @retval
/// TSNC_ERROR_NOT_INITIALIZED          The context does not contain an active session.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
/// @retval
/// TSNC_ERROR_OUT_OF_MEMORY            <c>dataBuffer</c> was too small or a readback allocation failed.
/// @retval
/// TSNC_ERROR_DX12_ERROR               A DirectX 12 operation failed.
///
/// @see tsncCompressSessionCreateCheckpoint
/// @see tsncCompressSessionCancel
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionFinish(TsncCompressContext* context, void* dataBuffer, size_t dataBufferSize, TsncTextureBundle* outTextureBundle);

/// Cancel a resumable compression session.
///
/// This function releases resources owned by the active session and returns the
/// context to <c>TSNC_COMPRESS_SESSION_STATE_IDLE</c>. It does not create a
/// texture bundle. Work submitted through the default asynchronous API must be
/// completed using <c>tsncCompressWaitAsync</c> instead.
///
/// @param [in,out] context              The context containing the session to cancel.
///
/// @retval
/// TSNC_OK                             The session was cancelled successfully, or the context was already idle.
/// @retval
/// TSNC_ERROR_NULL_POINTER             <c>context</c> was <c>NULL</c>.
/// @retval
/// TSNC_ERROR_CONTEXT_IN_USE           The context contains work started through the default asynchronous API.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncCompressSessionCancel(TsncCompressContext* context);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
