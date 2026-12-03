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

// clang-format off
#include <host/tsnc_shared/tsnc_assert.h>
#include <host/tsnc_shared/tsnc_debug.h>
#include <host/tsnc_shared/tsnc_error.h>
#include <math.h>    // for sqrt
#include <string.h>  // for memset
#include "tsnc_compress_matrix.h"
// clang-format on

// The size of a cache block size for matrix values.
#define MATRIX_BLOCK_SIZE (64)

// Matrix multiplication of two large matricies.
void tsncMatrixMultiply(const float* matrixA, const float* matrixB, size_t dimensionM, size_t dimensionN, size_t dimensionK, float* outMatrix)
{
    memset(outMatrix, 0, dimensionM * dimensionK * sizeof(float));

    for (size_t kk = 0; kk < dimensionN; kk += MATRIX_BLOCK_SIZE)
    {
        size_t kEnd = TSNC_MIN(kk + MATRIX_BLOCK_SIZE, dimensionN);

        for (size_t ii = 0; ii < dimensionM; ii += MATRIX_BLOCK_SIZE)
        {
            size_t iEnd = TSNC_MIN(ii + MATRIX_BLOCK_SIZE, dimensionM);

            for (size_t jj = 0; jj < dimensionK; jj += MATRIX_BLOCK_SIZE)
            {
                size_t jEnd = TSNC_MIN(jj + MATRIX_BLOCK_SIZE, dimensionK);

                for (size_t i = ii; i < iEnd; ++i)
                {
                    float* cRow = &outMatrix[i * dimensionK];

                    for (size_t k = kk; k < kEnd; ++k)
                    {
                        float aVal = matrixA[i * dimensionN + k];

                        const float* bRow = &matrixB[k * dimensionK];

                        for (size_t j = jj; j < jEnd; ++j)
                        {
                            cRow[j] += aVal * bRow[j];
                        }
                    }
                }
            }
        }
    }
}

static void matrixStdDevColumn(const float* TSNC_RESTRICT matrix, size_t rowCount, size_t columnCount, float* TSNC_RESTRICT output)
{
    for (size_t currentColumnIndex = 0; currentColumnIndex < columnCount; ++currentColumnIndex)
    {
        double mean     = 0.0;
        double variance = 0.0;

        for (size_t currentRowIndex = 0; currentRowIndex < rowCount; ++currentRowIndex)
        {
            mean += matrix[currentRowIndex * columnCount + currentColumnIndex];
        }

        mean /= (double)rowCount;

        for (size_t currentRowIndex = 0; currentRowIndex < rowCount; ++currentRowIndex)
        {
            double diff = matrix[currentRowIndex * columnCount + currentColumnIndex] - mean;
            variance += diff * diff;
        }

        variance /= (double)rowCount;

        output[currentColumnIndex] = (float)sqrt(variance);
    }
}

static void matrixStdDevRow(const float* TSNC_RESTRICT matrix, size_t rowCount, size_t columnCount, float* TSNC_RESTRICT output)
{
    for (size_t currentRowIndex = 0; currentRowIndex < rowCount; ++currentRowIndex)
    {
        double mean     = 0.0;
        double variance = 0.0;

        for (size_t currentColumnIndex = 0; currentColumnIndex < columnCount; ++currentColumnIndex)
        {
            mean += matrix[currentRowIndex * columnCount + currentColumnIndex];
        }

        mean /= (double)columnCount;

        for (size_t currentColumnIndex = 0; currentColumnIndex < columnCount; ++currentColumnIndex)
        {
            double diff = matrix[currentRowIndex * columnCount + currentColumnIndex] - mean;
            variance += diff * diff;
        }

        variance /= (double)columnCount;

        output[currentRowIndex] = (float)sqrt(variance);
    }
}

void tsncMatrixStandardDeviation(const float* TSNC_RESTRICT matrix, size_t rows, size_t columns, uint32_t axis, float* TSNC_RESTRICT output)
{
    if (axis == 0)
    {
        matrixStdDevColumn(matrix, rows, columns, output);
    }
    else if (axis == 1)
    {
        matrixStdDevRow(matrix, rows, columns, output);
    }
}

void tsncMatrixDivideColumns(float* TSNC_RESTRICT matrix, size_t rowCount, size_t columnCount, const float* TSNC_RESTRICT columnDivisors)
{
    for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
    {
        float* row = &matrix[rowIndex * columnCount];

        for (size_t columnIndex = 0; columnIndex < columnCount; ++columnIndex)
        {
            row[columnIndex] /= columnDivisors[columnIndex];
        }
    }
}

void tsncMatrixColumnMean(const float* TSNC_RESTRICT matrix, size_t rowCount, size_t columnCount, float* TSNC_RESTRICT output)
{
    for (size_t columnIndex = 0; columnIndex < columnCount; ++columnIndex)
    {
        double sum = 0.0;

        for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
        {
            sum += matrix[rowIndex * columnCount + columnIndex];
        }

        output[columnIndex] = (float)(sum / (double)rowCount);
    }
}

void tsnxMatrixDiagonalPseudoInverse(const float* TSNC_RESTRICT matrix, size_t count, float* TSNC_RESTRICT outMatrix)
{
    for (size_t currentElementIndex = 0; currentElementIndex < count; ++currentElementIndex)
    {
        float value = matrix[currentElementIndex];

        if ((value > TSNC_EPSILON) || (value < -TSNC_EPSILON))
        {
            outMatrix[currentElementIndex] = 1.0f / value;
        }
        else
        {
            outMatrix[currentElementIndex] = 0.0f;
        }
    }
}
