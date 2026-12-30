/*
 * ISC License
 *
 * Copyright (c) 2013-2026
 * Frank Denis <j at pureftpd dot org>
 * Based on the BLAKE2 AVX2 implementation by Samuel Neves <sneves@dei.uc.pt>
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "blake2-dispatch.h"

#if !defined(BLAKE2_DISABLE_SIMD) && defined(BLAKE2_HAVE_AVX2) && defined(BLAKE2_X86_64_ARCH)

#include <stdint.h>
#include <string.h>
#include "blake2-impl.h"

#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3,sse4.1,avx,avx2"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3,sse4.1,avx,avx2")
#endif

#ifdef _MSC_VER
#include <intrin.h>
#endif
#include <emmintrin.h>
#include <tmmintrin.h>
#include <smmintrin.h>
#include <immintrin.h>

#include "blake2b-compress-avx2.h"

BLAKE2_ALIGN(64)
static const uint64_t blake2b_IV[8] = {
    0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL,
    0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
    0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL,
    0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL
};

BLAKE2_LOCAL void php_blake2b_compress_avx2(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES])
{
    __m256i a = LOADU(&S->h[0]);
    __m256i b = LOADU(&S->h[4]);

    BLAKE2B_COMPRESS_V1(a, b, block, S->t[0], S->t[1], S->f[0], S->f[1]);

    STOREU(&S->h[0], a);
    STOREU(&S->h[4], b);
}

#undef BLAKE2B_COMPRESS_AVX2_H
#undef blake2b_load_avx2_H
#undef LOADU128
#undef LOADU
#undef STOREU
#undef ROTATE16
#undef ROTATE24
#undef ADD
#undef XOR
#undef ROT32
#undef ROT24
#undef ROT16
#undef ROT63
#undef BLAKE2B_G1_V1
#undef BLAKE2B_G2_V1
#undef BLAKE2B_DIAG_V1
#undef BLAKE2B_UNDIAG_V1
#undef BLAKE2B_ROUND_V1
#undef BLAKE2B_ROUNDS_V1
#undef DECLARE_MESSAGE_WORDS
#undef BLAKE2B_COMPRESS_V1
#undef BLAKE2B_LOAD_MSG_0_1
#undef BLAKE2B_LOAD_MSG_0_2
#undef BLAKE2B_LOAD_MSG_0_3
#undef BLAKE2B_LOAD_MSG_0_4
#undef BLAKE2B_LOAD_MSG_1_1
#undef BLAKE2B_LOAD_MSG_1_2
#undef BLAKE2B_LOAD_MSG_1_3
#undef BLAKE2B_LOAD_MSG_1_4
#undef BLAKE2B_LOAD_MSG_2_1
#undef BLAKE2B_LOAD_MSG_2_2
#undef BLAKE2B_LOAD_MSG_2_3
#undef BLAKE2B_LOAD_MSG_2_4
#undef BLAKE2B_LOAD_MSG_3_1
#undef BLAKE2B_LOAD_MSG_3_2
#undef BLAKE2B_LOAD_MSG_3_3
#undef BLAKE2B_LOAD_MSG_3_4
#undef BLAKE2B_LOAD_MSG_4_1
#undef BLAKE2B_LOAD_MSG_4_2
#undef BLAKE2B_LOAD_MSG_4_3
#undef BLAKE2B_LOAD_MSG_4_4
#undef BLAKE2B_LOAD_MSG_5_1
#undef BLAKE2B_LOAD_MSG_5_2
#undef BLAKE2B_LOAD_MSG_5_3
#undef BLAKE2B_LOAD_MSG_5_4
#undef BLAKE2B_LOAD_MSG_6_1
#undef BLAKE2B_LOAD_MSG_6_2
#undef BLAKE2B_LOAD_MSG_6_3
#undef BLAKE2B_LOAD_MSG_6_4
#undef BLAKE2B_LOAD_MSG_7_1
#undef BLAKE2B_LOAD_MSG_7_2
#undef BLAKE2B_LOAD_MSG_7_3
#undef BLAKE2B_LOAD_MSG_7_4
#undef BLAKE2B_LOAD_MSG_8_1
#undef BLAKE2B_LOAD_MSG_8_2
#undef BLAKE2B_LOAD_MSG_8_3
#undef BLAKE2B_LOAD_MSG_8_4
#undef BLAKE2B_LOAD_MSG_9_1
#undef BLAKE2B_LOAD_MSG_9_2
#undef BLAKE2B_LOAD_MSG_9_3
#undef BLAKE2B_LOAD_MSG_9_4
#undef BLAKE2B_LOAD_MSG_10_1
#undef BLAKE2B_LOAD_MSG_10_2
#undef BLAKE2B_LOAD_MSG_10_3
#undef BLAKE2B_LOAD_MSG_10_4
#undef BLAKE2B_LOAD_MSG_11_1
#undef BLAKE2B_LOAD_MSG_11_2
#undef BLAKE2B_LOAD_MSG_11_3
#undef BLAKE2B_LOAD_MSG_11_4

#if defined(__clang__)
#pragma clang attribute pop
#endif

#else
typedef int php_blake2_avx2_unused_t;
#endif
