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

#include <host/tsnc_shared/tsnc_half.h>
#include <host/tsnc_shared/tsnc_types.h>

/// A structure encapsulating a memory buffer.
///
/// @ingroup tsnc
typedef struct TsncMemoryBuffer
{
    void*  memoryBuffer;      //< A pointer to a buffer of memory to manage.
    size_t memoryBufferSize;  //< The size (in bytes) of the buffer pointed to by <c>memoryBuffer</c>.
    size_t offset;            //< The current offset within <c>memoryBuffer</c>.
} TsncMemoryBuffer;

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

/// Create a <c>TsncMemoryBuffer</c> which can serialize to and deserialize from a buffer of memory.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  buffer                         A pointer to a buffer of memory.
/// @param [in]  bufferSize                     The size of the buffer of memory pointed to by <c>buffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> or <c>buffer</c> was NULL.
/// @retval
/// TSNC_ERROR_INVALID_ARGUMENT                 The parameter <c>bufferSize</c> was 0.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferInitialize(TsncMemoryBuffer* memoryBuffer, void* buffer, size_t bufferSize);

/// Reset the offset within a <c>TsncMemoryBuffer</c> object to the beginning of its buffer.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferReset(TsncMemoryBuffer* memoryBuffer);

/// Get the base address of the buffer managed by <c>TsncMemoryBuffer</c>.
///
/// @param [in]  memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outBaseAddress                 The address of a pointer where the base address of the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> or <c>outBaseAddress</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferGetBaseAddress(TsncMemoryBuffer* memoryBuffer, void** outBaseAddress);

/// Get the current offset within the buffer managed by <c>TsncMemoryBuffer</c>.
///
/// @param [in]  memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outOffset                      The address of a <c>size_t</c> where the current offset into the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> or <c>outOffset</c> was NULL.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferGetOffset(TsncMemoryBuffer* memoryBuffer, size_t* outOffset);

/// Set the current offset within the buffer managed by <c>TsncMemoryBuffer</c>.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  offset                         The offset into the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The parameter <c>offset</c> was larger than the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferSetOffset(TsncMemoryBuffer* memoryBuffer, size_t offset);

/// Read a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outValue                       A pointer to location where a value read from the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to read would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferReadUInt8(TsncMemoryBuffer* memoryBuffer, uint8_t* outValue);

/// Read a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outValue                       A pointer to location where a value read from the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to read would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferReadUInt32(TsncMemoryBuffer* memoryBuffer, uint32_t* outValue);

/// Read a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outValue                       A pointer to location where a value read from the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to read would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferReadFloat16(TsncMemoryBuffer* memoryBuffer, TsncFloat16* outValue);

/// Read a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outValue                       A pointer to location where a value read from the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to read would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferReadFloat32(TsncMemoryBuffer* memoryBuffer, float* outValue);

/// Read a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [out] outValue                       A pointer to location where a value read from the buffer managed by <c>memoryBuffer</c> can be written.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to read would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferReadUInt64(TsncMemoryBuffer* memoryBuffer, uint64_t* outValue);

/// Write a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  value                          The value to write to the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to write would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferWriteUInt8(TsncMemoryBuffer* memoryBuffer, uint8_t value);

/// Write a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  value                          The value to write to the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to write would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferWriteUInt32(TsncMemoryBuffer* memoryBuffer, uint32_t value);

/// Write a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  value                          The value to write to the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to write would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferWriteFloat16(TsncMemoryBuffer* memoryBuffer, TsncFloat16 value);

/// Write a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  value                          The value to write to the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to write would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferWriteFloat32(TsncMemoryBuffer* memoryBuffer, float value);

/// Write a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  value                          The value to write to the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to write would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferWriteUInt64(TsncMemoryBuffer* memoryBuffer, uint64_t value);

/// Write a value at the current offset within the buffer managed by <c>TsncMemoryBuffer</c>, and advance the pointer by the size of the type.
///
/// @param [out] memoryBuffer                   A pointer to a <c>TsncMemoryBuffer</c> structure to initialize.
/// @param [in]  value                          The value to write to the buffer managed by <c>memoryBuffer</c>.
///
/// @retval
/// TSNC_OK                                     The operation completed successfully.
/// @retval
/// TSNC_ERROR_NULL_POINTER                     The parameter <c>memoryBuffer</c> was NULL.
/// @retval
/// TSNC_ERROR_OUT_OF_BOUNDS                    The size of the type to write would cause the <c>offset</c> field of <c>memoryBuffer</c> to exceed the size of the buffer managed by <c>memoryBuffer</c>.
///
/// @ingroup tsnc
TSNC_INTERFACE tsncMemoryBufferWriteBytes(TsncMemoryBuffer* memoryBuffer, const void* buffer, size_t bufferSize);

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus