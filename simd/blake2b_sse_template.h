/*
   BLAKE2 reference source code package - optimized C implementations

   Copyright 2012, Samuel Neves <sneves@dei.uc.pt>.  You may use this under the
   terms of the CC0, the OpenSSL Licence, or the Apache Public License 2.0, at
   your option.  The terms of these licenses can be found at:

   - CC0 1.0 Universal : http://creativecommons.org/publicdomain/zero/1.0
   - OpenSSL license   : https://www.openssl.org/source/license.html
   - Apache 2.0        : http://www.apache.org/licenses/LICENSE-2.0

   More information about the BLAKE2 hash function can be found at
   https://blake2.net.
*/

#if !defined(BLAKE2B_COMPRESS_FN)
#error "BLAKE2B_COMPRESS_FN must be defined before including blake2b_sse_template.h"
#endif

#if defined(_MSC_VER) && defined(_M_IX86) && (_MSC_VER < 1900) && !defined(__clang__)
static __inline __m128i php_blake2_mm_set_epi64x(uint64_t hi, uint64_t lo)
{
    return _mm_set_epi32((int)(hi >> 32), (int)hi, (int)(lo >> 32), (int)lo);
}
#define _mm_set_epi64x php_blake2_mm_set_epi64x
#define PHP_BLAKE2_DEFINED_SET_EPI64X 1
#endif

#include "blake2b-round.h"

BLAKE2_ALIGN(16)
static const uint64_t php_blake2b_sse_IV[8] =
{
    0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL,
    0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
    0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL,
    0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL
};

BLAKE2_LOCAL void BLAKE2B_COMPRESS_FN(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES])
{
    __m128i row1l, row1h;
    __m128i row2l, row2h;
    __m128i row3l, row3h;
    __m128i row4l, row4h;
    __m128i b0, b1;
    __m128i t0, t1;
#if defined(BLAKE2_IMPL_SSSE3)
    const __m128i r16 = _mm_setr_epi8(2, 3, 4, 5, 6, 7, 0, 1, 10, 11, 12, 13, 14, 15, 8, 9);
    const __m128i r24 = _mm_setr_epi8(3, 4, 5, 6, 7, 0, 1, 2, 11, 12, 13, 14, 15, 8, 9, 10);
#endif
#if defined(BLAKE2_IMPL_SSE41)
    const __m128i m0 = LOADU(block +   0);
    const __m128i m1 = LOADU(block +  16);
    const __m128i m2 = LOADU(block +  32);
    const __m128i m3 = LOADU(block +  48);
    const __m128i m4 = LOADU(block +  64);
    const __m128i m5 = LOADU(block +  80);
    const __m128i m6 = LOADU(block +  96);
    const __m128i m7 = LOADU(block + 112);
#else
    const uint64_t  m0 = load64(block +  0 * sizeof(uint64_t));
    const uint64_t  m1 = load64(block +  1 * sizeof(uint64_t));
    const uint64_t  m2 = load64(block +  2 * sizeof(uint64_t));
    const uint64_t  m3 = load64(block +  3 * sizeof(uint64_t));
    const uint64_t  m4 = load64(block +  4 * sizeof(uint64_t));
    const uint64_t  m5 = load64(block +  5 * sizeof(uint64_t));
    const uint64_t  m6 = load64(block +  6 * sizeof(uint64_t));
    const uint64_t  m7 = load64(block +  7 * sizeof(uint64_t));
    const uint64_t  m8 = load64(block +  8 * sizeof(uint64_t));
    const uint64_t  m9 = load64(block +  9 * sizeof(uint64_t));
    const uint64_t m10 = load64(block + 10 * sizeof(uint64_t));
    const uint64_t m11 = load64(block + 11 * sizeof(uint64_t));
    const uint64_t m12 = load64(block + 12 * sizeof(uint64_t));
    const uint64_t m13 = load64(block + 13 * sizeof(uint64_t));
    const uint64_t m14 = load64(block + 14 * sizeof(uint64_t));
    const uint64_t m15 = load64(block + 15 * sizeof(uint64_t));
#endif

    row1l = LOADU(&S->h[0]);
    row1h = LOADU(&S->h[2]);
    row2l = LOADU(&S->h[4]);
    row2h = LOADU(&S->h[6]);
    row3l = LOADU(&php_blake2b_sse_IV[0]);
    row3h = LOADU(&php_blake2b_sse_IV[2]);
    row4l = _mm_xor_si128(LOADU(&php_blake2b_sse_IV[4]), LOADU(&S->t[0]));
    row4h = _mm_xor_si128(LOADU(&php_blake2b_sse_IV[6]), LOADU(&S->f[0]));

    ROUND(0);
    ROUND(1);
    ROUND(2);
    ROUND(3);
    ROUND(4);
    ROUND(5);
    ROUND(6);
    ROUND(7);
    ROUND(8);
    ROUND(9);
    ROUND(10);
    ROUND(11);

    row1l = _mm_xor_si128(row3l, row1l);
    row1h = _mm_xor_si128(row3h, row1h);
    STOREU(&S->h[0], _mm_xor_si128(LOADU(&S->h[0]), row1l));
    STOREU(&S->h[2], _mm_xor_si128(LOADU(&S->h[2]), row1h));
    row2l = _mm_xor_si128(row4l, row2l);
    row2h = _mm_xor_si128(row4h, row2h);
    STOREU(&S->h[4], _mm_xor_si128(LOADU(&S->h[4]), row2l));
    STOREU(&S->h[6], _mm_xor_si128(LOADU(&S->h[6]), row2h));
}

#ifdef PHP_BLAKE2_DEFINED_SET_EPI64X
#undef _mm_set_epi64x
#undef PHP_BLAKE2_DEFINED_SET_EPI64X
#endif

#undef BLAKE2B_COMPRESS_FN
#undef BLAKE2B_ROUND_H
#undef BLAKE2B_LOAD_SSE2_H
#undef BLAKE2B_LOAD_SSE41_H
#undef LOADU
#undef STOREU
#undef BLAKE2B_ROTR64_32
#undef BLAKE2B_ROTR64_24
#undef BLAKE2B_ROTR64_16
#undef BLAKE2B_ROTR64_63
#undef G1
#undef G2
#undef DIAGONALIZE
#undef UNDIAGONALIZE
#undef ROUND
#undef LOAD_MSG_0_1
#undef LOAD_MSG_0_2
#undef LOAD_MSG_0_3
#undef LOAD_MSG_0_4
#undef LOAD_MSG_1_1
#undef LOAD_MSG_1_2
#undef LOAD_MSG_1_3
#undef LOAD_MSG_1_4
#undef LOAD_MSG_2_1
#undef LOAD_MSG_2_2
#undef LOAD_MSG_2_3
#undef LOAD_MSG_2_4
#undef LOAD_MSG_3_1
#undef LOAD_MSG_3_2
#undef LOAD_MSG_3_3
#undef LOAD_MSG_3_4
#undef LOAD_MSG_4_1
#undef LOAD_MSG_4_2
#undef LOAD_MSG_4_3
#undef LOAD_MSG_4_4
#undef LOAD_MSG_5_1
#undef LOAD_MSG_5_2
#undef LOAD_MSG_5_3
#undef LOAD_MSG_5_4
#undef LOAD_MSG_6_1
#undef LOAD_MSG_6_2
#undef LOAD_MSG_6_3
#undef LOAD_MSG_6_4
#undef LOAD_MSG_7_1
#undef LOAD_MSG_7_2
#undef LOAD_MSG_7_3
#undef LOAD_MSG_7_4
#undef LOAD_MSG_8_1
#undef LOAD_MSG_8_2
#undef LOAD_MSG_8_3
#undef LOAD_MSG_8_4
#undef LOAD_MSG_9_1
#undef LOAD_MSG_9_2
#undef LOAD_MSG_9_3
#undef LOAD_MSG_9_4
#undef LOAD_MSG_10_1
#undef LOAD_MSG_10_2
#undef LOAD_MSG_10_3
#undef LOAD_MSG_10_4
#undef LOAD_MSG_11_1
#undef LOAD_MSG_11_2
#undef LOAD_MSG_11_3
#undef LOAD_MSG_11_4
