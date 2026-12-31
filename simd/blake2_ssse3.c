#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "blake2-dispatch.h"

#if !defined(BLAKE2_DISABLE_SIMD) && defined(BLAKE2_HAVE_SSSE3) && defined(BLAKE2_X86_ARCH)

#include <stdint.h>
#include <string.h>
#include "blake2-impl.h"

#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3")
#endif

#ifdef _MSC_VER
#include <intrin.h>
#endif
#include <emmintrin.h>
#include <tmmintrin.h>

#define BLAKE2_IMPL_SSE2 1
#define BLAKE2_IMPL_SSSE3 1

#define BLAKE2B_COMPRESS_FN php_blake2b_compress_ssse3
#include "blake2b_sse_template.h"

#define BLAKE2S_COMPRESS_FN php_blake2s_compress_ssse3
#include "blake2s_sse_template.h"

#if defined(__clang__)
#pragma clang attribute pop
#endif

#else
typedef int php_blake2_ssse3_unused_t;
#endif
