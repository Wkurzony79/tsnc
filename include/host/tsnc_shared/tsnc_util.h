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

#ifndef ISPC
#    include <host/tsnc_shared/tsnc_types.h>
#    include <stddef.h>
#endif  // #ifdef ISPC

/// A macro to increment a pointer.
///
/// @ingroup tsnc
#define TSNC_VOID_PTR_INC(p, n) ((void*)((char*)(p) + (n)))

/// A macro to compute the min of two values.
///
/// @ingroup tsnc
#define TSNC_MIN(X, Y) (((X) < (Y)) ? (X) : (Y))

/// A macro to compute the max of two values.
///
/// @ingroup tsnc
#define TSNC_MAX(X, Y) (((X) > (Y)) ? (X) : (Y))

/// A macro to clamp a value between a lo and hi threshold.
///
/// @ingroup tsnc
#define TSNC_CLAMP(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

/// A macro to mark variables as unused to avoid warnings.
///
/// @ingroup tsnc
#define TSNC_UNUSED(value) ((void)value)

/// A macro to check if a value is a power of 2.
///
/// @ingroup tsnc
#define TSNC_IS_POW2(value) ((value & ((value) - 1)) == 0)

/// A macro to align down to a specified value to power of 2 boundary.
///
/// @ingroup tsnc
#define TSNC_ALIGN_DOWN(value, align) ((value) & ~((align) - 1))

/// A macro to align up to a specified value to power of 2 boundary.
///
/// @ingroup tsnc
#define TSNC_ALIGN_UP(value, align) ((value) + ((align) - 1) & ~((align) - 1))

/// A macro to compute the offset of a field in a structure.
///
/// @ingroup tsnc
#define TSNC_OFFSETOF(type, member) offsetof(type, member)

/// A macro to count the number of elements in an array.
///
/// @ingroup tsnc
#define TSNC_ARRAY_ELEMENT_COUNT(a) ((sizeof(a) / sizeof(a[0])))

/// A definition of the value of PI.
///
/// @ingroup tsnc
#define TSNC_PI (3.1415926535897932384f)

/// A definition of the value of an epsilon.
///
/// @ingroup tsnc
#define TSNC_EPSILON (1.0e-12f)

/// A defintion to check if a value is a NaN.
///
/// @ingroup tsnc
#define TSNC_IS_NAN(x) (!(x == x))

#define TSNC_COUNTER __COUNTER__

// Stringify an expression
#define TSNC_STRINGIFY(value)  TSNC_STRINGIFY2(value)
#define TSNC_STRINGIFY2(value) #value

// Contatenate two operands.
#define _TSNC_CONCAT_IMPL(value, y) value##y
#define TSNC_CONCAT(value, y)       _TSNC_CONCAT_IMPL(value, y)

// Emit a specific token if condition is true.
#define TSNC_EMPTY()
#define TSNC_DEFER1(macro) macro TSNC_EMPTY()
#define TSNC_DEFER2(macro) macro TSNC_EMPTY TSNC_EMPTY()()

#define TSNC_COMMA()         ,
#define TSNC_0(a, ...)       a
#define TSNC_1(a, b, ...)    b
#define TSNC_2(a, b, c, ...) c
#define _TSNC_BOOL_0         0
#define _TSNC_BOOL_1         1
#define _TSNC_BOOL_2         1
#define _TSNC_BOOL_3         1
#define _TSNC_BOOL_4         1
#define _TSNC_BOOL_5         1
#define _TSNC_BOOL_6         1
#define _TSNC_BOOL_7         1
#define _TSNC_BOOL_8         1
#define _TSNC_BOOL_9         1
#define _TSNC_BOOL_10        1
#define _TSNC_BOOL_11        1
#define _TSNC_BOOL_12        1
#define _TSNC_BOOL_13        1
#define _TSNC_BOOL_14        1
#define _TSNC_BOOL_15        1
#define _TSNC_BOOL_16        1
#define _TSNC_BOOL_17        1
#define _TSNC_BOOL_18        1
#define _TSNC_BOOL_19        1
#define _TSNC_BOOL_20        1
#define _TSNC_BOOL_21        1
#define _TSNC_BOOL_22        1
#define _TSNC_BOOL_23        1
#define _TSNC_BOOL_24        1
#define _TSNC_BOOL_25        1
#define _TSNC_BOOL_26        1
#define _TSNC_BOOL_27        1
#define _TSNC_BOOL_28        1
#define _TSNC_BOOL_29        1
#define _TSNC_BOOL_30        1
#define _TSNC_BOOL_31        1
#define _TSNC_BOOL_32        1
#define _TSNC_BOOL_33        1
#define _TSNC_BOOL_34        1
#define _TSNC_BOOL_35        1
#define _TSNC_BOOL_36        1
#define _TSNC_BOOL_37        1
#define _TSNC_BOOL_38        1
#define _TSNC_BOOL_39        1
#define _TSNC_BOOL_40        1
#define _TSNC_BOOL_41        1
#define _TSNC_BOOL_42        1
#define _TSNC_BOOL_43        1
#define _TSNC_BOOL_44        1
#define _TSNC_BOOL_45        1
#define _TSNC_BOOL_46        1
#define _TSNC_BOOL_47        1
#define _TSNC_BOOL_48        1
#define _TSNC_BOOL_49        1
#define _TSNC_BOOL_50        1
#define _TSNC_BOOL_51        1
#define _TSNC_BOOL_52        1
#define _TSNC_BOOL_53        1
#define _TSNC_BOOL_54        1
#define _TSNC_BOOL_55        1
#define _TSNC_BOOL_56        1
#define _TSNC_BOOL_57        1
#define _TSNC_BOOL_58        1
#define _TSNC_BOOL_59        1
#define _TSNC_BOOL_60        1
#define _TSNC_BOOL_61        1
#define _TSNC_BOOL_62        1
#define _TSNC_BOOL_63        1
#define _TSNC_BOOL_64        1
#define _TSNC_BOOL_65        1
#define _TSNC_BOOL_66        1
#define _TSNC_BOOL_67        1
#define _TSNC_BOOL_68        1
#define _TSNC_BOOL_69        1
#define _TSNC_BOOL_70        1
#define _TSNC_BOOL_71        1
#define _TSNC_BOOL_72        1
#define _TSNC_BOOL_73        1
#define _TSNC_BOOL_74        1
#define _TSNC_BOOL_75        1
#define _TSNC_BOOL_76        1
#define _TSNC_BOOL_77        1
#define _TSNC_BOOL_78        1
#define _TSNC_BOOL_79        1
#define _TSNC_BOOL_80        1
#define _TSNC_BOOL_81        1
#define _TSNC_BOOL_82        1
#define _TSNC_BOOL_83        1
#define _TSNC_BOOL_84        1
#define _TSNC_BOOL_85        1
#define _TSNC_BOOL_86        1
#define _TSNC_BOOL_87        1
#define _TSNC_BOOL_88        1
#define _TSNC_BOOL_89        1
#define _TSNC_BOOL_90        1
#define _TSNC_BOOL_91        1
#define _TSNC_BOOL_92        1
#define _TSNC_BOOL_93        1
#define _TSNC_BOOL_94        1
#define _TSNC_BOOL_95        1
#define _TSNC_BOOL_96        1
#define _TSNC_BOOL_97        1
#define _TSNC_BOOL_98        1
#define _TSNC_BOOL_99        1
#define _TSNC_BOOL_100       1
#define _TSNC_BOOL_101       1
#define _TSNC_BOOL_102       1
#define _TSNC_BOOL_103       1
#define _TSNC_BOOL_104       1
#define _TSNC_BOOL_105       1
#define _TSNC_BOOL_106       1
#define _TSNC_BOOL_107       1
#define _TSNC_BOOL_108       1
#define _TSNC_BOOL_109       1
#define _TSNC_BOOL_110       1
#define _TSNC_BOOL_111       1
#define _TSNC_BOOL_112       1
#define _TSNC_BOOL_113       1
#define _TSNC_BOOL_114       1
#define _TSNC_BOOL_115       1
#define _TSNC_BOOL_116       1
#define _TSNC_BOOL_117       1
#define _TSNC_BOOL_118       1
#define _TSNC_BOOL_119       1
#define _TSNC_BOOL_120       1
#define _TSNC_BOOL_121       1
#define _TSNC_BOOL_122       1
#define _TSNC_BOOL_123       1
#define _TSNC_BOOL_124       1
#define _TSNC_BOOL_125       1
#define _TSNC_BOOL_126       1
#define _TSNC_BOOL_127       1
#define _TSNC_BOOL_128       1
#define _TSNC_BOOL_129       1
#define _TSNC_BOOL_130       1
#define _TSNC_BOOL_131       1
#define _TSNC_BOOL_132       1
#define _TSNC_BOOL_133       1
#define _TSNC_BOOL_134       1
#define _TSNC_BOOL_135       1
#define _TSNC_BOOL_136       1
#define _TSNC_BOOL_137       1
#define _TSNC_BOOL_138       1
#define _TSNC_BOOL_139       1
#define _TSNC_BOOL_140       1
#define _TSNC_BOOL_141       1
#define _TSNC_BOOL_142       1
#define _TSNC_BOOL_143       1
#define _TSNC_BOOL_144       1
#define _TSNC_BOOL_145       1
#define _TSNC_BOOL_146       1
#define _TSNC_BOOL_147       1
#define _TSNC_BOOL_148       1
#define _TSNC_BOOL_149       1
#define _TSNC_BOOL_150       1
#define _TSNC_BOOL_151       1
#define _TSNC_BOOL_152       1
#define _TSNC_BOOL_153       1
#define _TSNC_BOOL_154       1
#define _TSNC_BOOL_155       1
#define _TSNC_BOOL_156       1
#define _TSNC_BOOL_157       1
#define _TSNC_BOOL_158       1
#define _TSNC_BOOL_159       1
#define _TSNC_BOOL_160       1
#define _TSNC_BOOL_161       1
#define _TSNC_BOOL_162       1
#define _TSNC_BOOL_163       1
#define _TSNC_BOOL_164       1
#define _TSNC_BOOL_165       1
#define _TSNC_BOOL_166       1
#define _TSNC_BOOL_167       1
#define _TSNC_BOOL_168       1
#define _TSNC_BOOL_169       1
#define _TSNC_BOOL_170       1
#define _TSNC_BOOL_171       1
#define _TSNC_BOOL_172       1
#define _TSNC_BOOL_173       1
#define _TSNC_BOOL_174       1
#define _TSNC_BOOL_175       1
#define _TSNC_BOOL_176       1
#define _TSNC_BOOL_177       1
#define _TSNC_BOOL_178       1
#define _TSNC_BOOL_179       1
#define _TSNC_BOOL_180       1
#define _TSNC_BOOL_181       1
#define _TSNC_BOOL_182       1
#define _TSNC_BOOL_183       1
#define _TSNC_BOOL_184       1
#define _TSNC_BOOL_185       1
#define _TSNC_BOOL_186       1
#define _TSNC_BOOL_187       1
#define _TSNC_BOOL_188       1
#define _TSNC_BOOL_189       1
#define _TSNC_BOOL_190       1
#define _TSNC_BOOL_191       1
#define _TSNC_BOOL_192       1
#define _TSNC_BOOL_193       1
#define _TSNC_BOOL_194       1
#define _TSNC_BOOL_195       1
#define _TSNC_BOOL_196       1
#define _TSNC_BOOL_197       1
#define _TSNC_BOOL_198       1
#define _TSNC_BOOL_199       1
#define _TSNC_BOOL_200       1
#define _TSNC_BOOL_201       1
#define _TSNC_BOOL_202       1
#define _TSNC_BOOL_203       1
#define _TSNC_BOOL_204       1
#define _TSNC_BOOL_205       1
#define _TSNC_BOOL_206       1
#define _TSNC_BOOL_207       1
#define _TSNC_BOOL_208       1
#define _TSNC_BOOL_209       1
#define _TSNC_BOOL_210       1
#define _TSNC_BOOL_211       1
#define _TSNC_BOOL_212       1
#define _TSNC_BOOL_213       1
#define _TSNC_BOOL_214       1
#define _TSNC_BOOL_215       1
#define _TSNC_BOOL_216       1
#define _TSNC_BOOL_217       1
#define _TSNC_BOOL_218       1
#define _TSNC_BOOL_219       1
#define _TSNC_BOOL_220       1
#define _TSNC_BOOL_221       1
#define _TSNC_BOOL_222       1
#define _TSNC_BOOL_223       1
#define _TSNC_BOOL_224       1
#define _TSNC_BOOL_225       1
#define _TSNC_BOOL_226       1
#define _TSNC_BOOL_227       1
#define _TSNC_BOOL_228       1
#define _TSNC_BOOL_229       1
#define _TSNC_BOOL_230       1
#define _TSNC_BOOL_231       1
#define _TSNC_BOOL_232       1
#define _TSNC_BOOL_233       1
#define _TSNC_BOOL_234       1
#define _TSNC_BOOL_235       1
#define _TSNC_BOOL_236       1
#define _TSNC_BOOL_237       1
#define _TSNC_BOOL_238       1
#define _TSNC_BOOL_239       1
#define _TSNC_BOOL_240       1
#define _TSNC_BOOL_241       1
#define _TSNC_BOOL_242       1
#define _TSNC_BOOL_243       1
#define _TSNC_BOOL_244       1
#define _TSNC_BOOL_245       1
#define _TSNC_BOOL_246       1
#define _TSNC_BOOL_247       1
#define _TSNC_BOOL_248       1
#define _TSNC_BOOL_249       1
#define _TSNC_BOOL_250       1
#define _TSNC_BOOL_251       1
#define _TSNC_BOOL_252       1
#define _TSNC_BOOL_253       1
#define _TSNC_BOOL_254       1
#define _TSNC_BOOL_255       1

#define TSNC_BOOL(value) _TSNC_BOOL_##value
#define _TSNC_ELSE_0(...)
#define _TSNC_ELSE_1(...)   __VA_ARGS__
#define _TSNC_IF_0(...)     __VA_ARGS__ _TSNC_ELSE_1
#define _TSNC_IF_1(...)     _TSNC_ELSE_0
#define _TSNC_IF_ELSE(cond) TSNC_CONCAT(_TSNC_IF_, cond)
#define TSNC_IF_ELSE(cond)  _TSNC_IF_ELSE(TSNC_BOOL(cond))

#define _TSNC_IF_ONLY_0(...)
#define _TSNC_IF_ONLY_1(...) __VA_ARGS__
#define _TSNC_IF(cond)       TSNC_CONCAT(_TSNC_IF_ONLY_, cond)
#define TSNC_IF(cond)        _TSNC_IF(TSNC_BOOL(cond))

#define TSNC_H1(str, i, value)   (value * 65599u + (uint8_t)str[(i) < sizeof(str) ? sizeof(str) - 1 - (i) : sizeof(str)])
#define TSNC_H4(str, i, value)   TSNC_H1(str, i, TSNC_H1(str, i + 1, TSNC_H1(str, i + 2, TSNC_H1(str, i + 3, value))))
#define TSNC_H16(str, i, value)  TSNC_H4(str, i, TSNC_H4(str, i + 4, TSNC_H4(str, i + 8, TSNC_H4(str, i + 12, value))))
#define TSNC_H64(str, i, value)  TSNC_H16(str, i, TSNC_H16(str, i + 16, TSNC_H16(str, i + 32, TSNC_H16(str, i + 48, value))))
#define TSNC_H256(str, i, value) TSNC_H64(str, i, TSNC_H64(str, i + 64, TSNC_H64(str, i + 128, TSNC_H64(str, i + 192, value))))
#define TSNC_HASH(str)           ((uint32_t)(TSNC_H256(str, 0, 0) ^ (TSNC_H256(str, 0, 0) >> 16)))

#ifdef __cplusplus
extern "C"
{
#endif  // #ifdef __cplusplus

inline uint32_t tsncGenerateMaskBits(int32_t bitCount)
{
    const uint32_t mask = (1 << bitCount) - 1;
    return mask;
}

inline int32_t tsncCountSetBits(uint32_t v)
{
    v = v - ((v >> 1) & 0x55555555);
    v = (v & 0x33333333) + ((v >> 2) & 0x33333333);
    v = (v + (v >> 4)) & 0x0F0F0F0F;
    v = v + (v >> 8);
    v = v + (v >> 16);
    return v & 0x3F;
}

inline int32_t tsncCountSetBitsInRange(uint32_t v, int32_t range)
{
    const uint32_t mask = tsncGenerateMaskBits(range);
    v &= ~mask;
    return tsncCountSetBits(v);
}

inline int32_t tsncCountZeroBits(uint32_t value)
{
    return 32 - tsncCountSetBits(value);
}

inline int32_t tsncCountZeroBitsInRange(uint32_t v, int32_t range)
{
    const uint32_t mask = tsncGenerateMaskBits(range);
    v |= ~mask;
    return tsncCountZeroBits(v);
}

inline uint32_t tsncBitfieldExtract(uint32_t value, int32_t bitIndex, int32_t bitLength)
{
    const uint32_t dword  = value >> bitIndex;
    const uint32_t mask   = TSNC_ALIGN_UP(1, (1 << bitLength)) - 1;
    const uint32_t result = dword & mask;
    return result;
}

#ifndef ISPC
inline float tsncBitcastU32(uint32_t value)
{
    union
    {
        uint32_t u;
        float    f;
    } u;

    u.u = value;
    return u.f;
}

inline uint32_t tsncBitcastF32(float value)
{
    union
    {
        uint32_t u;
        float    f;
    } u;

    u.f = value;
    return u.u;
}
#endif  // #ifndef ISPC

#ifdef __cplusplus
}
#endif  // #ifdef __cplusplus
