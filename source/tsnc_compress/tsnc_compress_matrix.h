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

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

// Perform matrix multiplication for two arbitrary matricies.
//
// NOTE: The memory for the matricies must not alias.
void tsncMatrixMultiply(const float* TSNC_RESTRICT matrixA, const float* TSNC_RESTRICT matrixB, size_t dimensionM, size_t dimensionN, size_t dimensionK, float* TSNC_RESTRICT outMatrix);

void tsncMatrixStandardDeviation(const float* TSNC_RESTRICT matrix, size_t rows, size_t cols, uint32_t axis, float* TSNC_RESTRICT output);

void tsncMatrixDivideColumns(float* TSNC_RESTRICT matrix, size_t rowCount, size_t columnCount, const float* TSNC_RESTRICT columnDivisors);

void tsncMatrixColumnMean(const float* TSNC_RESTRICT matrix, size_t rowCount, size_t columnCount, float* TSNC_RESTRICT output);

void tsnxMatrixDiagonalPseudoInverse(const float* TSNC_RESTRICT matrix, size_t count, float* TSNC_RESTRICT outMatrix);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus