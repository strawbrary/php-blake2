PHP_ARG_ENABLE(blake2,
[Whether to enable BLAKE2 support],
[--enable-blake2           Enable BLAKE2 Extension])

PHP_ARG_ENABLE(blake2-simd,
[Whether to enable BLAKE2 SIMD optimizations],
[--disable-blake2-simd     Disable BLAKE2 SIMD optimizations], yes, no)

if test "$PHP_BLAKE2" != "no"; then
    AC_DEFINE(HAVE_BLAKE2, 1, [Whether you have BLAKE2 support])

    if test "$PHP_BLAKE2_SIMD" = "no"; then
        AC_DEFINE(BLAKE2_DISABLE_SIMD, 1, [Whether BLAKE2 SIMD dispatch is disabled])
    else
        blake2_try_x86_simd=no
        blake2_try_x86_64_simd=no
        blake2_has_arch_flag=no
        blake2_prev_arg=""

        for blake2_arg in $CFLAGS $CPPFLAGS $CC; do
            if test "$blake2_prev_arg" = "-arch"; then
                blake2_has_arch_flag=yes
                case "$blake2_arg" in
                    x86_64|x86_64h)
                        blake2_try_x86_simd=yes
                        blake2_try_x86_64_simd=yes
                        ;;
                    i386)
                        blake2_try_x86_simd=yes
                        ;;
                esac
                blake2_prev_arg=""
            elif test "$blake2_arg" = "-arch"; then
                blake2_prev_arg="-arch"
            else
                blake2_prev_arg=""
            fi
        done

        if test "$blake2_has_arch_flag" = "no"; then
            case "$host_cpu" in
                x86_64*|amd64|i?86)
                    blake2_try_x86_simd=yes
                    blake2_try_x86_64_simd=yes
                    ;;
            esac
        fi

        if test "$blake2_try_x86_simd" = "yes"; then
            AC_MSG_CHECKING([for BLAKE2 SSE2 target pragma support])
            AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#if defined(__x86_64__) || defined(__i386__)
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2")
#endif
#include <emmintrin.h>
static void blake2_probe_sse2(void *p) { __m128i v = _mm_loadu_si128((const __m128i *)p); _mm_storeu_si128((__m128i *)p, _mm_add_epi64(v, v)); }
#if defined(__clang__)
#pragma clang attribute pop
#endif
#endif
            ]], [[
#if defined(__x86_64__) || defined(__i386__)
void (*volatile blake2_probe_fn)(void *) = blake2_probe_sse2;
(void)blake2_probe_fn;
#endif
            ]])], [
                AC_MSG_RESULT([yes])
                AC_DEFINE(BLAKE2_HAVE_SSE2, 1, [Whether compiler supports BLAKE2 SSE2 target pragma])
            ], [
                AC_MSG_RESULT([no])
            ])

            AC_MSG_CHECKING([for BLAKE2 SSSE3 target pragma support])
            AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#if defined(__x86_64__) || defined(__i386__)
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3")
#endif
#include <tmmintrin.h>
static void blake2_probe_ssse3(void *p) { __m128i v = _mm_loadu_si128((const __m128i *)p); _mm_storeu_si128((__m128i *)p, _mm_shuffle_epi8(v, v)); }
#if defined(__clang__)
#pragma clang attribute pop
#endif
#endif
            ]], [[
#if defined(__x86_64__) || defined(__i386__)
void (*volatile blake2_probe_fn)(void *) = blake2_probe_ssse3;
(void)blake2_probe_fn;
#endif
            ]])], [
                AC_MSG_RESULT([yes])
                AC_DEFINE(BLAKE2_HAVE_SSSE3, 1, [Whether compiler supports BLAKE2 SSSE3 target pragma])
            ], [
                AC_MSG_RESULT([no])
            ])

            AC_MSG_CHECKING([for BLAKE2 SSE4.1 target pragma support])
            AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#if defined(__x86_64__) || defined(__i386__)
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3,sse4.1"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3,sse4.1")
#endif
#include <smmintrin.h>
static void blake2_probe_sse41(void *p) { __m128i v = _mm_loadu_si128((const __m128i *)p); _mm_storeu_si128((__m128i *)p, _mm_blend_epi16(v, _mm_add_epi64(v, v), 0xC3)); }
#if defined(__clang__)
#pragma clang attribute pop
#endif
#endif
            ]], [[
#if defined(__x86_64__) || defined(__i386__)
void (*volatile blake2_probe_fn)(void *) = blake2_probe_sse41;
(void)blake2_probe_fn;
#endif
            ]])], [
                AC_MSG_RESULT([yes])
                AC_DEFINE(BLAKE2_HAVE_SSE41, 1, [Whether compiler supports BLAKE2 SSE4.1 target pragma])
            ], [
                AC_MSG_RESULT([no])
            ])

            AC_MSG_CHECKING([for BLAKE2 AVX target pragma support])
            AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#if defined(__x86_64__) || defined(__i386__)
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3,sse4.1,avx"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3,sse4.1,avx")
#endif
#include <immintrin.h>
static void blake2_probe_avx(float *p) { __m256 v = _mm256_loadu_ps(p); _mm256_storeu_ps(p, _mm256_add_ps(v, v)); }
#if defined(__clang__)
#pragma clang attribute pop
#endif
#endif
            ]], [[
#if defined(__x86_64__) || defined(__i386__)
void (*volatile blake2_probe_fn)(float *) = blake2_probe_avx;
(void)blake2_probe_fn;
#endif
            ]])], [
                AC_MSG_RESULT([yes])
                AC_DEFINE(BLAKE2_HAVE_AVX, 1, [Whether compiler supports BLAKE2 AVX target pragma])
            ], [
                AC_MSG_RESULT([no])
            ])
        fi

        if test "$blake2_try_x86_64_simd" = "yes"; then
            AC_MSG_CHECKING([for BLAKE2 AVX2 target pragma support])
            AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#if defined(__i386__)
#error "AVX2 BLAKE2b kernel is x86_64-only"
#elif defined(__x86_64__)
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2,ssse3,sse4.1,avx,avx2"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC target("sse2,ssse3,sse4.1,avx,avx2")
#endif
#include <immintrin.h>
static void blake2_probe_avx2(void *p) { __m256i v = _mm256_loadu_si256((const __m256i *)p); _mm256_storeu_si256((__m256i *)p, _mm256_permute4x64_epi64(v, 0x1B)); }
#if defined(__clang__)
#pragma clang attribute pop
#endif
#endif
            ]], [[
#if defined(__x86_64__)
void (*volatile blake2_probe_fn)(void *) = blake2_probe_avx2;
(void)blake2_probe_fn;
#endif
            ]])], [
                AC_MSG_RESULT([yes])
                AC_DEFINE(BLAKE2_HAVE_AVX2, 1, [Whether compiler supports BLAKE2 AVX2 target pragma])
            ], [
                AC_MSG_RESULT([no])
            ])
        fi
    fi

    PHP_NEW_EXTENSION(blake2,
        php_blake2.c blake2b-ref.c blake2s-ref.c blake2-dispatch.c simd/blake2_sse2.c simd/blake2_ssse3.c simd/blake2_sse41.c simd/avx/blake2_avx.c simd/avx2/blake2b_avx2.c,
        $ext_shared,,
        -I@ext_srcdir@ -I@ext_srcdir@/simd -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1)
    PHP_ADD_BUILD_DIR([$ext_builddir/simd])
    PHP_ADD_BUILD_DIR([$ext_builddir/simd/avx])
    PHP_ADD_BUILD_DIR([$ext_builddir/simd/avx2])
    PHP_ADD_EXTENSION_DEP(blake2, hash, true)
fi
