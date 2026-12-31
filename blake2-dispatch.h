#ifndef BLAKE2_DISPATCH_H
#define BLAKE2_DISPATCH_H

#include "blake2.h"

#if defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86)
#define BLAKE2_X86_ARCH 1
#endif

#if defined(__x86_64__) || defined(_M_X64)
#define BLAKE2_X86_64_ARCH 1
#endif

#if !defined(BLAKE2_DISABLE_SIMD) && defined(BLAKE2_X86_ARCH) && \
    (defined(BLAKE2_HAVE_SSE2) || defined(BLAKE2_HAVE_SSSE3) || \
     defined(BLAKE2_HAVE_SSE41) || defined(BLAKE2_HAVE_AVX) || \
     defined(BLAKE2_HAVE_AVX2))
#define BLAKE2_DYNAMIC_DISPATCH 1
#endif

typedef void (*php_blake2b_compress_fn)(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
typedef void (*php_blake2s_compress_fn)(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES]);

#if defined(BLAKE2_DYNAMIC_DISPATCH)
extern BLAKE2_LOCAL php_blake2b_compress_fn php_blake2b_compress_impl;
extern BLAKE2_LOCAL php_blake2s_compress_fn php_blake2s_compress_impl;

BLAKE2_LOCAL void php_blake2b_compress_ref(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
BLAKE2_LOCAL void php_blake2s_compress_ref(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES]);

#if defined(BLAKE2_HAVE_SSE2)
#if !defined(BLAKE2_X86_64_ARCH) || defined(BLAKE2_ENABLE_BACKEND_OVERRIDE)
BLAKE2_LOCAL void php_blake2b_compress_sse2(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
#endif
BLAKE2_LOCAL void php_blake2s_compress_sse2(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES]);
#endif

#if defined(BLAKE2_HAVE_SSSE3)
BLAKE2_LOCAL void php_blake2b_compress_ssse3(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
BLAKE2_LOCAL void php_blake2s_compress_ssse3(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES]);
#endif

#if defined(BLAKE2_HAVE_SSE41)
BLAKE2_LOCAL void php_blake2b_compress_sse41(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
BLAKE2_LOCAL void php_blake2s_compress_sse41(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES]);
#endif

#if defined(BLAKE2_HAVE_AVX)
BLAKE2_LOCAL void php_blake2b_compress_avx(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
BLAKE2_LOCAL void php_blake2s_compress_avx(blake2s_state *S, const uint8_t block[BLAKE2S_BLOCKBYTES]);
#endif

#if defined(BLAKE2_HAVE_AVX2) && defined(BLAKE2_X86_64_ARCH)
BLAKE2_LOCAL void php_blake2b_compress_avx2(blake2b_state *S, const uint8_t block[BLAKE2B_BLOCKBYTES]);
#endif
#endif /* BLAKE2_DYNAMIC_DISPATCH */

BLAKE2_LOCAL void php_blake2_dispatch_init(void);
BLAKE2_LOCAL const char *php_blake2b_backend_name(void);
BLAKE2_LOCAL const char *php_blake2s_backend_name(void);

#ifdef BLAKE2_ENABLE_BACKEND_OVERRIDE
BLAKE2_LOCAL int php_blake2b_dispatch_select(const char *name);
BLAKE2_LOCAL int php_blake2s_dispatch_select(const char *name);
#endif

#endif /* BLAKE2_DISPATCH_H */
