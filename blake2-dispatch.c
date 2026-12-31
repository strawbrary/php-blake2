#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdint.h>
#include <string.h>

#include "blake2-dispatch.h"

#if defined(BLAKE2_DYNAMIC_DISPATCH)

#if defined(_MSC_VER)
#include <intrin.h>
#endif

BLAKE2_LOCAL php_blake2b_compress_fn php_blake2b_compress_impl = php_blake2b_compress_ref;
BLAKE2_LOCAL php_blake2s_compress_fn php_blake2s_compress_impl = php_blake2s_compress_ref;

static const char *blake2b_active_backend = "ref";
static const char *blake2s_active_backend = "ref";

typedef struct {
    int has_sse2;
    int has_ssse3;
    int has_sse41;
    int has_avx;
    int has_avx2;
} php_blake2_cpu_caps;

#if defined(_MSC_VER)
static void php_blake2_cpuid(uint32_t leaf, uint32_t subleaf,
                             uint32_t *eax, uint32_t *ebx,
                             uint32_t *ecx, uint32_t *edx)
{
    int regs[4];
    __cpuidex(regs, (int)leaf, (int)subleaf);
    *eax = (uint32_t)regs[0];
    *ebx = (uint32_t)regs[1];
    *ecx = (uint32_t)regs[2];
    *edx = (uint32_t)regs[3];
}

static uint64_t php_blake2_xgetbv0(void)
{
#if defined(_MSC_FULL_VER) && _MSC_FULL_VER >= 160040219
    return (uint64_t)_xgetbv(0);
#else
    return 0;
#endif
}
#elif defined(__GNUC__) || defined(__clang__)
static void php_blake2_cpuid(uint32_t leaf, uint32_t subleaf,
                             uint32_t *eax, uint32_t *ebx,
                             uint32_t *ecx, uint32_t *edx)
{
#if defined(__i386__)
    __asm__ __volatile__(
        "movl %%ebx, %%esi\n\t"
        "cpuid\n\t"
        "xchgl %%ebx, %%esi\n\t"
        : "=a"(*eax), "=S"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "0"(leaf), "2"(subleaf)
    );
#else
    __asm__ __volatile__(
        "cpuid\n\t"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "0"(leaf), "2"(subleaf)
    );
#endif
}

static uint64_t php_blake2_xgetbv0(void)
{
    uint32_t eax, edx;
    __asm__ __volatile__(
        ".byte 0x0f, 0x01, 0xd0"
        : "=a"(eax), "=d"(edx)
        : "c"(0)
    );
    return ((uint64_t)edx << 32) | (uint64_t)eax;
}
#endif

static void php_blake2_detect_cpu_caps(php_blake2_cpu_caps *caps)
{
    uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0;
    uint32_t max_basic_leaf = 0;
    int has_osxsave = 0;
    int osxsave_ymm = 0;

    memset(caps, 0, sizeof(*caps));

#if defined(_MSC_VER) || defined(__GNUC__) || defined(__clang__)
    php_blake2_cpuid(0, 0, &eax, &ebx, &ecx, &edx);
    max_basic_leaf = eax;
    if (max_basic_leaf < 1) {
        return;
    }

    php_blake2_cpuid(1, 0, &eax, &ebx, &ecx, &edx);
    caps->has_sse2  = (edx & (1u << 26)) != 0;
    caps->has_ssse3 = caps->has_sse2 && ((ecx & (1u << 9)) != 0);
    caps->has_sse41 = caps->has_ssse3 && ((ecx & (1u << 19)) != 0);
    has_osxsave     = (ecx & (1u << 27)) != 0;

    if (has_osxsave) {
        osxsave_ymm = ((php_blake2_xgetbv0() & 0x6u) == 0x6u);
    }

    caps->has_avx = caps->has_sse41 && osxsave_ymm && ((ecx & (1u << 28)) != 0);

    if (caps->has_avx && max_basic_leaf >= 7) {
        php_blake2_cpuid(7, 0, &eax, &ebx, &ecx, &edx);
        caps->has_avx2 = (ebx & (1u << 5)) != 0;
    }
#endif
}

BLAKE2_LOCAL void php_blake2_dispatch_init(void)
{
    php_blake2_cpu_caps caps;
    php_blake2b_compress_fn b2b_fn = php_blake2b_compress_ref;
    const char *b2b_name = "ref";
    php_blake2s_compress_fn b2s_fn = php_blake2s_compress_ref;
    const char *b2s_name = "ref";

    php_blake2_detect_cpu_caps(&caps);

    /* Select BLAKE2b backend:
     * avx2 (x86_64) -> avx -> sse41 -> ssse3 -> sse2 (i386 only) -> ref */
#if defined(BLAKE2_HAVE_AVX2) && defined(BLAKE2_X86_64_ARCH)
    if (caps.has_avx2) {
        b2b_fn   = php_blake2b_compress_avx2;
        b2b_name = "avx2";
    } else
#endif
#if defined(BLAKE2_HAVE_AVX)
    if (caps.has_avx) {
        b2b_fn   = php_blake2b_compress_avx;
        b2b_name = "avx";
    } else
#endif
#if defined(BLAKE2_HAVE_SSE41)
    if (caps.has_sse41) {
        b2b_fn   = php_blake2b_compress_sse41;
        b2b_name = "sse41";
    } else
#endif
#if defined(BLAKE2_HAVE_SSSE3)
    if (caps.has_ssse3) {
        b2b_fn   = php_blake2b_compress_ssse3;
        b2b_name = "ssse3";
    } else
#endif
#if defined(BLAKE2_HAVE_SSE2) && !defined(BLAKE2_X86_64_ARCH)
    if (caps.has_sse2) {
        b2b_fn   = php_blake2b_compress_sse2;
        b2b_name = "sse2";
    } else
#endif
    {
        (void)0;
    }

    /* Select BLAKE2s backend:
     * avx -> sse41 -> ssse3 -> sse2 -> ref */
#if defined(BLAKE2_HAVE_AVX)
    if (caps.has_avx) {
        b2s_fn   = php_blake2s_compress_avx;
        b2s_name = "avx";
    } else
#endif
#if defined(BLAKE2_HAVE_SSE41)
    if (caps.has_sse41) {
        b2s_fn   = php_blake2s_compress_sse41;
        b2s_name = "sse41";
    } else
#endif
#if defined(BLAKE2_HAVE_SSSE3)
    if (caps.has_ssse3) {
        b2s_fn   = php_blake2s_compress_ssse3;
        b2s_name = "ssse3";
    } else
#endif
#if defined(BLAKE2_HAVE_SSE2)
    if (caps.has_sse2) {
        b2s_fn   = php_blake2s_compress_sse2;
        b2s_name = "sse2";
    } else
#endif
    {
        (void)0;
    }

    php_blake2b_compress_impl = b2b_fn;
    blake2b_active_backend    = b2b_name;
    php_blake2s_compress_impl = b2s_fn;
    blake2s_active_backend    = b2s_name;
}

BLAKE2_LOCAL const char *php_blake2b_backend_name(void)
{
    return blake2b_active_backend;
}

BLAKE2_LOCAL const char *php_blake2s_backend_name(void)
{
    return blake2s_active_backend;
}

#ifdef BLAKE2_ENABLE_BACKEND_OVERRIDE
BLAKE2_LOCAL int php_blake2b_dispatch_select(const char *name)
{
    php_blake2_cpu_caps caps;

    if (name == NULL) {
        return -1;
    }
    if (strcmp(name, "ref") == 0) {
        php_blake2b_compress_impl = php_blake2b_compress_ref;
        blake2b_active_backend    = "ref";
        return 0;
    }

    php_blake2_detect_cpu_caps(&caps);

#if defined(BLAKE2_HAVE_SSE2)
    if (strcmp(name, "sse2") == 0 && caps.has_sse2) {
        php_blake2b_compress_impl = php_blake2b_compress_sse2;
        blake2b_active_backend    = "sse2";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_SSSE3)
    if (strcmp(name, "ssse3") == 0 && caps.has_ssse3) {
        php_blake2b_compress_impl = php_blake2b_compress_ssse3;
        blake2b_active_backend    = "ssse3";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_SSE41)
    if (strcmp(name, "sse41") == 0 && caps.has_sse41) {
        php_blake2b_compress_impl = php_blake2b_compress_sse41;
        blake2b_active_backend    = "sse41";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_AVX)
    if (strcmp(name, "avx") == 0 && caps.has_avx) {
        php_blake2b_compress_impl = php_blake2b_compress_avx;
        blake2b_active_backend    = "avx";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_AVX2) && defined(BLAKE2_X86_64_ARCH)
    if (strcmp(name, "avx2") == 0 && caps.has_avx2) {
        php_blake2b_compress_impl = php_blake2b_compress_avx2;
        blake2b_active_backend    = "avx2";
        return 0;
    }
#endif
    return -1;
}

BLAKE2_LOCAL int php_blake2s_dispatch_select(const char *name)
{
    php_blake2_cpu_caps caps;

    if (name == NULL) {
        return -1;
    }
    if (strcmp(name, "ref") == 0) {
        php_blake2s_compress_impl = php_blake2s_compress_ref;
        blake2s_active_backend    = "ref";
        return 0;
    }

    php_blake2_detect_cpu_caps(&caps);

#if defined(BLAKE2_HAVE_SSE2)
    if (strcmp(name, "sse2") == 0 && caps.has_sse2) {
        php_blake2s_compress_impl = php_blake2s_compress_sse2;
        blake2s_active_backend    = "sse2";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_SSSE3)
    if (strcmp(name, "ssse3") == 0 && caps.has_ssse3) {
        php_blake2s_compress_impl = php_blake2s_compress_ssse3;
        blake2s_active_backend    = "ssse3";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_SSE41)
    if (strcmp(name, "sse41") == 0 && caps.has_sse41) {
        php_blake2s_compress_impl = php_blake2s_compress_sse41;
        blake2s_active_backend    = "sse41";
        return 0;
    }
#endif
#if defined(BLAKE2_HAVE_AVX)
    if (strcmp(name, "avx") == 0 && caps.has_avx) {
        php_blake2s_compress_impl = php_blake2s_compress_avx;
        blake2s_active_backend    = "avx";
        return 0;
    }
#endif
    return -1;
}
#endif /* BLAKE2_ENABLE_BACKEND_OVERRIDE */

#else /* !BLAKE2_DYNAMIC_DISPATCH */

BLAKE2_LOCAL void php_blake2_dispatch_init(void)
{
}

BLAKE2_LOCAL const char *php_blake2b_backend_name(void)
{
    return "ref";
}

BLAKE2_LOCAL const char *php_blake2s_backend_name(void)
{
    return "ref";
}

#ifdef BLAKE2_ENABLE_BACKEND_OVERRIDE
BLAKE2_LOCAL int php_blake2b_dispatch_select(const char *name)
{
    return (name != NULL && strcmp(name, "ref") == 0) ? 0 : -1;
}

BLAKE2_LOCAL int php_blake2s_dispatch_select(const char *name)
{
    return (name != NULL && strcmp(name, "ref") == 0) ? 0 : -1;
}
#endif

#endif /* BLAKE2_DYNAMIC_DISPATCH */
