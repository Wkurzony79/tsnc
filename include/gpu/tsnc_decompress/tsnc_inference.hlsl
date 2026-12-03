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

#if !defined(TSNC_INFERENCE_HLSL)
#define TSNC_INFERENCE_HLSL

#if !((TSNC_MAX_LAYER_SIZE == 16) || (TSNC_MAX_LAYER_SIZE == 32) || (TSNC_MAX_LAYER_SIZE == 64))
#error Only 16, 32 or 64 depth is supported for TSNC_MAX_LAYER_SIZE.
#endif // #if !((TSNC_MAX_LAYER_SIZE == 16) || (TSNC_MAX_LAYER_SIZE == 32) || (TSNC_MAX_LAYER_SIZE == 64))

#if !(TSNC_MAX_LAYER_SIZE >= TSNC_MODEL_LAYER1_IN)
#error TSNC_MAX_LAYER_SIZE must be >= TSNC_MODEL_LAYER1_IN.
#endif // #if !(TSNC_MAX_LAYER_SIZE >= TSNC_MODEL_LAYER1_IN)

#if defined(TSNC_LINALG_IMPLEMENTATION)
#if !defined(TSNC_FP16)
#error TSNC_LINALG_IMPLEMENTATION must use TSNC_FP16
#endif // #if !defined(TSNC_FP16)
#endif // #if defined(TSNC_LINALG_IMPLEMENTATION)

void tsncSetChannelData(
#ifdef TSNC_CPU_IMPLEMENTATION
    TSNC_PARAMETER_INOUT  TsncChannels&            channels,
#else
    TSNC_PARAMETER_INOUT  TsncChannels             channels,
#endif
    TSNC_PARAMETER_IN     TsncUInt32               channel,
    TSNC_PARAMETER_IN     TsncReal                 value)
{
    if(channel < TSNC_MAX_CHANNELS)
    {
        channels.data[channel] = value;
    }
}

#if defined(TSNC_LINALG_IMPLEMENTATION)
void tsncDecode(
    TSNC_PARAMETER_INOUT    TsncChannels     channels,
    TSNC_PARAMETER_IN       TsncModel        model)
{
    using Matrix0ATy = dx::linalg::Matrix<dx::linalg::ComponentType::F16, TSNC_MODEL_LAYER0_OUT, TSNC_MODEL_LAYER0_IN, dx::linalg::MatrixUse::A, dx::linalg::MatrixScope::Thread>;
    using Matrix1ATy = dx::linalg::Matrix<dx::linalg::ComponentType::F16, TSNC_MODEL_LAYER1_OUT, TSNC_MODEL_LAYER1_IN, dx::linalg::MatrixUse::A, dx::linalg::MatrixScope::Thread>;
    using Matrix2ATy = dx::linalg::Matrix<dx::linalg::ComponentType::F16, TSNC_MODEL_LAYER2_OUT, TSNC_MODEL_LAYER2_IN, dx::linalg::MatrixUse::A, dx::linalg::MatrixScope::Thread>;

    using Vector0Ty = dx::linalg::VectorRef<dx::linalg::ComponentType::F16, TSNC_MODEL_LAYER0_OUT>;
    using Vector1Ty = dx::linalg::VectorRef<dx::linalg::ComponentType::F16, TSNC_MODEL_LAYER1_OUT>;
    using Vector2Ty = dx::linalg::VectorRef<dx::linalg::ComponentType::F16, TSNC_MODEL_LAYER2_OUT>;

    Matrix0ATy weight0 = Matrix0ATy::Load<dx::linalg::MatrixLayout::MulOptimal>(model.layers[0].weightBuffer, 0, 0);
    Matrix1ATy weight1 = Matrix1ATy::Load<dx::linalg::MatrixLayout::MulOptimal>(model.layers[1].weightBuffer, 0, 0);
    Matrix2ATy weight2 = Matrix2ATy::Load<dx::linalg::MatrixLayout::MulOptimal>(model.layers[2].weightBuffer, 0, 0);
    Vector0Ty biases0  = { model.layers[0].biasesBuffer, 0 };
    Vector1Ty biases1  = { model.layers[1].biasesBuffer, 0 };
    Vector2Ty biases2  = { model.layers[2].biasesBuffer, 0 };

    // Evaluate the network.
    vector<TsncReal, TSNC_MODEL_LAYER0_OUT> layer0 = dx::linalg::MultiplyAdd<TsncReal>(weight0, channels.data, biases0);
    layer0 = tsncActivation(layer0);
    vector<TsncReal, TSNC_MODEL_LAYER1_OUT> layer1 = dx::linalg::MultiplyAdd<TsncReal>(weight1, layer0, biases1);
    layer1 = tsncActivation(layer1);
    vector<TsncReal, TSNC_MODEL_LAYER2_OUT> layer2 = dx::linalg::MultiplyAdd<TsncReal>(weight2, layer1, biases2);
    
    // Store results to the channel data.
    channels.data[0] = layer2[0];
    channels.data[1] = layer2[1];
    channels.data[2] = layer2[2];
#if (TSNC_MODEL_LAYER2_OUT > 3)
    channels.data[3] = layer2[3];
    channels.data[4] = layer2[4];
    channels.data[5] = layer2[5];
#endif // #if (TSNC_MODEL_LAYER2_OUT > 3)
#if (TSNC_MODEL_LAYER2_OUT > 6)
    channels.data[6] = layer2[6];
    channels.data[7] = layer2[7];
    channels.data[8] = layer2[8];
#endif // #if (TSNC_MODEL_LAYER2_OUT > 6)
#if (TSNC_MODEL_LAYER2_OUT > 9)
    channels.data[9] = layer2[9];
    channels.data[10] = layer2[10];
    channels.data[11] = layer2[11];
#endif // #if (TSNC_MODEL_LAYER2_OUT > 9)
}

#else // #if defined(TSNC_LINALG_IMPLEMENTATION)

// Decode the first layer of the perceptron.
void tsncDecodeLayer0(
    TSNC_PARAMETER_INOUT TsncChannels   channels,
    TSNC_PARAMETER_IN TsncModel         model,
    TSNC_PARAMETER_INOUT TsncReal       intermediateBuffer[TSNC_MAX_LAYER_SIZE * 2])
{
    for (TsncUInt32 xTile = 0u; xTile < TSNC_MODEL_LAYER0_OUT; xTile += 8u)
    {
        // Prime accumulations with biases.
        TsncReal4 acc0 = model.layers[0].biasesBuffer[(xTile >> 2) + 0u];
        TsncReal4 acc1 = model.layers[0].biasesBuffer[(xTile >> 2) + 1u];

        // Apply the weights.
        [unroll(TSNC_MODEL_LAYER0_IN)]
        for (TsncUInt32 y = 0u; y < TSNC_MODEL_LAYER0_IN; ++y)
        {
            const TsncReal   inputVal         = channels.data[y];
            const TsncUInt32 weightVectorBase = ((xTile * TSNC_MODEL_LAYER0_IN) >> 2u) + (y << 1u);
            const TsncReal4  weightX          = model.layers[0].weightBuffer[weightVectorBase + 0u];
            const TsncReal4  weightY          = model.layers[0].weightBuffer[weightVectorBase + 1u];

            acc0 += weightX * inputVal;
            acc1 += weightY * inputVal;
        }

        // Calculate the activations.
        intermediateBuffer[xTile + 0u] = tsncActivation(acc0.x);
        intermediateBuffer[xTile + 1u] = tsncActivation(acc0.y);
        intermediateBuffer[xTile + 2u] = tsncActivation(acc0.z);
        intermediateBuffer[xTile + 3u] = tsncActivation(acc0.w);
        intermediateBuffer[xTile + 4u] = tsncActivation(acc1.x);
        intermediateBuffer[xTile + 5u] = tsncActivation(acc1.y);
        intermediateBuffer[xTile + 6u] = tsncActivation(acc1.z);
        intermediateBuffer[xTile + 7u] = tsncActivation(acc1.w);
    }
}

// Decode the second layer of the perceptron.
void tsncDecodeLayer1(
    TSNC_PARAMETER_IN TsncModel     model,
    TSNC_PARAMETER_INOUT TsncReal   intermediateBuffer[TSNC_MAX_LAYER_SIZE * 2])
{
    TsncUInt32 writeOffset = TSNC_MAX_LAYER_SIZE;

    [loop]
    for (TsncUInt32 xTile = 0u; xTile < TSNC_MODEL_LAYER1_OUT; xTile += 8u)
    {
        // Prime accumulations with biases.
        TsncReal4 acc0 = model.layers[1].biasesBuffer[(xTile >> 2) + 0u];
        TsncReal4 acc1 = model.layers[1].biasesBuffer[(xTile >> 2) + 1u];

        // Apply the weights.
        [unroll(TSNC_MODEL_LAYER1_IN)]
        for (TsncUInt32 y = 0u; y < TSNC_MODEL_LAYER1_IN; ++y)
        {
            const TsncReal   inputVal         = intermediateBuffer[y];
            const TsncUInt32 weightVectorBase = ((xTile * TSNC_MODEL_LAYER1_IN) >> 2u) + (y << 1u);
            const TsncReal4  weight0          = model.layers[1].weightBuffer[weightVectorBase + 0u];
            const TsncReal4  weight1          = model.layers[1].weightBuffer[weightVectorBase + 1u];

            acc0 += weight0 * inputVal;
            acc1 += weight1 * inputVal;
        }

        // Calculate the activations.
        intermediateBuffer[writeOffset + xTile + 0u] = tsncActivation(acc0.x);
        intermediateBuffer[writeOffset + xTile + 1u] = tsncActivation(acc0.y);
        intermediateBuffer[writeOffset + xTile + 2u] = tsncActivation(acc0.z);
        intermediateBuffer[writeOffset + xTile + 3u] = tsncActivation(acc0.w);
        intermediateBuffer[writeOffset + xTile + 4u] = tsncActivation(acc1.x);
        intermediateBuffer[writeOffset + xTile + 5u] = tsncActivation(acc1.y);
        intermediateBuffer[writeOffset + xTile + 6u] = tsncActivation(acc1.z);
        intermediateBuffer[writeOffset + xTile + 7u] = tsncActivation(acc1.w);
    }
}

// Decode the third layer of the perceptron.
void tsncDecodeLayer2(
    TSNC_PARAMETER_INOUT TsncChannels   channels,
    TSNC_PARAMETER_IN TsncModel         model,
    TSNC_PARAMETER_INOUT TsncReal       intermediateBuffer[TSNC_MAX_LAYER_SIZE * 2])
{
    TsncUInt32 readOffset = TSNC_MAX_LAYER_SIZE;

    // Prime accumulations with biases.
    TsncReal4 acc0 = model.layers[2].biasesBuffer[0u];
#if (TSNC_MODEL_LAYER2_OUT > 4)
    TsncReal4 acc1 = model.layers[2].biasesBuffer[1u];
#endif
#if (TSNC_MODEL_LAYER2_OUT > 8)
    TsncReal4 acc2 = model.layers[2].biasesBuffer[2u];
#endif

    // Apply the weights.
    [unroll(TSNC_MODEL_LAYER2_IN)]
    for (TsncUInt32 y = 0u; y < TSNC_MODEL_LAYER2_IN; ++y)
    {
        const TsncReal   inputVal         = intermediateBuffer[readOffset + y];
        const TsncUInt32 weightVectorBase = y * ((TSNC_MODEL_LAYER2_OUT + 3) / 4);
        const TsncReal4  weightX          = model.layers[2].weightBuffer[weightVectorBase + 0u];
    #if (TSNC_MODEL_LAYER2_OUT > 4)
        const TsncReal4  weightY          = model.layers[2].weightBuffer[weightVectorBase + 1u];
    #endif
    #if (TSNC_MODEL_LAYER2_OUT > 8)
        const TsncReal4  weightZ          = model.layers[2].weightBuffer[weightVectorBase + 2u];
    #endif

        acc0 += weightX * inputVal;
    #if (TSNC_MODEL_LAYER2_OUT > 4)
        acc1 += weightY * inputVal;
    #endif
    #if (TSNC_MODEL_LAYER2_OUT > 8)
        acc2 += weightZ * inputVal;
    #endif
    }

    // Store into the channels.
    channels.data[0u] = acc0.x;
    channels.data[1u] = acc0.y;
    channels.data[2u] = acc0.z;
#if (TSNC_MODEL_LAYER2_OUT > 3)
    channels.data[3u] = acc0.w;
    channels.data[4u] = acc1.x;
    channels.data[5u] = acc1.y;
#endif
#if (TSNC_MODEL_LAYER2_OUT > 6)
    channels.data[6u] = acc1.z;
    channels.data[7u] = acc1.w;
    channels.data[8u] = acc2.x;
#endif
#if (TSNC_MODEL_LAYER2_OUT > 9)
    //  Write the others channels from acc2 if we need it.
    channels.data[9u] = acc2.y;
    channels.data[10u] = acc2.z;
    channels.data[11u] = acc2.w;
#endif // TSNC_MODEL_LAYER2_OUT
}

// Main entry-point for TSNC decoding.
void tsncDecode(
#if defined(TSNC_CPU_IMPLEMENTATION)
    TSNC_PARAMETER_INOUT    TsncChannels&   channels,
#elif defined(TSNC_FMA_IMPLEMENTATION)
    TSNC_PARAMETER_INOUT    TsncChannels    channels,
#endif
    TSNC_PARAMETER_IN TsncModel             model)
{
TsncReal intermediateBuffer[TSNC_MAX_LAYER_SIZE * 2]; // This is currently resolving to temp. load/store buffer.

    tsncDecodeLayer0(channels, model, intermediateBuffer);
    tsncDecodeLayer1(model, intermediateBuffer);
    tsncDecodeLayer2(channels, model, intermediateBuffer);
}
#endif // #if defined(TSNC_FMA_IMPLEMENTATION)
#endif // #if !defined(TSNC_INFERENCE_HLSL)
