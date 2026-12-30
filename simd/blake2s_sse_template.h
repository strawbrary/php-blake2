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

#if !defined(BLAKE2S_COMPRESS_FN)
#error "BLAKE2S_COMPRESS_FN must be defined before including blake2s_sse_template.h"
#endif

#include "blake2s-round.h"

BLAKE2_ALIGN(16)
static const uint32_t php_blake2s_sse_IV[8] =
{
    0x6A09E667UL, 0xBB67AE85UL, 0x3C6EF372UL, 0xA54FF53AUL,
    0x510E527FUL, 0x9B05688CUL, 0x1F83D9ABUL, 0x5BE0CD19UL
};

BLAKE2_LOCAL void BLAKE2S_COMPRESS_FN(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES])
{
    __m128i row1, row2, row3, row4;
    __m128i buf1, buf2, buf3, buf4;
#if defined(BLAKE2_IMPL_SSE41)
    __m128i t0, t1, t2;
#endif
    __m128i ff0, ff1;
#if defined(BLAKE2_IMPL_SSSE3)
    const __m128i r8 = _mm_set_epi8(12, 15, 14, 13, 8, 11, 10, 9, 4, 7, 6, 5, 0, 3, 2, 1);
    const __m128i r16 = _mm_set_epi8(13, 12, 15, 14, 9, 8, 11, 10, 5, 4, 7, 6, 1, 0, 3, 2);
#endif
#if defined(BLAKE2_IMPL_SSE41)
    const __m128i m0 = LOADU(block +  0);
    const __m128i m1 = LOADU(block + 16);
    const __m128i m2 = LOADU(block + 32);
    const __m128i m3 = LOADU(block + 48);
#else
    const uint32_t  m0 = load32(block +  0 * sizeof(uint32_t));
    const uint32_t  m1 = load32(block +  1 * sizeof(uint32_t));
    const uint32_t  m2 = load32(block +  2 * sizeof(uint32_t));
    const uint32_t  m3 = load32(block +  3 * sizeof(uint32_t));
    const uint32_t  m4 = load32(block +  4 * sizeof(uint32_t));
    const uint32_t  m5 = load32(block +  5 * sizeof(uint32_t));
    const uint32_t  m6 = load32(block +  6 * sizeof(uint32_t));
    const uint32_t  m7 = load32(block +  7 * sizeof(uint32_t));
    const uint32_t  m8 = load32(block +  8 * sizeof(uint32_t));
    const uint32_t  m9 = load32(block +  9 * sizeof(uint32_t));
    const uint32_t m10 = load32(block + 10 * sizeof(uint32_t));
    const uint32_t m11 = load32(block + 11 * sizeof(uint32_t));
    const uint32_t m12 = load32(block + 12 * sizeof(uint32_t));
    const uint32_t m13 = load32(block + 13 * sizeof(uint32_t));
    const uint32_t m14 = load32(block + 14 * sizeof(uint32_t));
    const uint32_t m15 = load32(block + 15 * sizeof(uint32_t));
#endif

    row1 = ff0 = LOADU(&S->h[0]);
    row2 = ff1 = LOADU(&S->h[4]);
    row3 = LOADU(&php_blake2s_sse_IV[0]);
    row4 = _mm_xor_si128(
        LOADU(&php_blake2s_sse_IV[4]),
        _mm_unpacklo_epi64(
            _mm_loadl_epi64((const __m128i *)(const void *)&S->t[0]),
            _mm_loadl_epi64((const __m128i *)(const void *)&S->f[0])
        )
    );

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

    STOREU(&S->h[0], _mm_xor_si128(ff0, _mm_xor_si128(row1, row3)));
    STOREU(&S->h[4], _mm_xor_si128(ff1, _mm_xor_si128(row2, row4)));
}

#undef BLAKE2S_COMPRESS_FN
#undef BLAKE2S_ROUND_H
#undef BLAKE2S_LOAD_SSE2_H
#undef BLAKE2S_LOAD_SSE41_H
#undef LOADU
#undef STOREU
#undef TOF
#undef TOI
#undef BLAKE2S_ROTR32_16
#undef BLAKE2S_ROTR32_12
#undef BLAKE2S_ROTR32_8
#undef BLAKE2S_ROTR32_7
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
