#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "blake2-dispatch.h"

#if !defined(BLAKE2_DISABLE_SIMD) && defined(BLAKE2_HAVE_AVX) && defined(BLAKE2_X86_ARCH)

#include <stdint.h>
#include <string.h>
#include "blake2-impl.h"

#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3,sse4.1,avx"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3,sse4.1,avx")
#endif

#ifdef _MSC_VER
#include <intrin.h>
#endif
#include <emmintrin.h>
#include <tmmintrin.h>
#include <smmintrin.h>
#include <immintrin.h>

#define BLAKE2_IMPL_SSE2 1
#define BLAKE2_IMPL_SSSE3 1
#define BLAKE2_IMPL_SSE41 1
#define BLAKE2_IMPL_AVX 1

#define BLAKE2B_COMPRESS_FN php_blake2b_compress_avx
#include "blake2b_sse_template.h"

#define BLAKE2S_COMPRESS_FN php_blake2s_compress_avx
#include "blake2s_sse_template.h"

#if defined(__clang__)
#pragma clang attribute pop
#endif

#else
typedef int php_blake2_avx_unused_t;
#endif
