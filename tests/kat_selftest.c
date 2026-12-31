/*
 * Standalone Known-Answer Test (KAT) & optional microbenchmark harness for
 * php-blake2. Compile with -DBLAKE2_ENABLE_BACKEND_OVERRIDE to sweep every
 * compiled & CPU-supported SIMD tier.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "blake2.h"
#include "blake2-dispatch.h"

static void selftest_seq(uint8_t *out, size_t len, uint32_t seed)
{
    size_t i;
    uint32_t t, a, b;

    a = 0xDEAD4BADu * seed;
    b = 1u;

    for (i = 0; i < len; ++i) {
        t = a + b;
        a = b;
        b = t;
        out[i] = (uint8_t)((t >> 24) & 0xFFu);
    }
}

static int hex_decode(uint8_t *out, size_t out_len, const char *hex)
{
    size_t i;

    if (strlen(hex) != out_len * 2) {
        return -1;
    }
    for (i = 0; i < out_len; ++i) {
        unsigned int hi, lo;
        char c1 = hex[2 * i];
        char c2 = hex[2 * i + 1];

        if (c1 >= '0' && c1 <= '9') hi = (unsigned int)(c1 - '0');
        else if (c1 >= 'a' && c1 <= 'f') hi = (unsigned int)(c1 - 'a' + 10);
        else if (c1 >= 'A' && c1 <= 'F') hi = (unsigned int)(c1 - 'A' + 10);
        else return -1;

        if (c2 >= '0' && c2 <= '9') lo = (unsigned int)(c2 - '0');
        else if (c2 >= 'a' && c2 <= 'f') lo = (unsigned int)(c2 - 'a' + 10);
        else if (c2 >= 'A' && c2 <= 'F') lo = (unsigned int)(c2 - 'A' + 10);
        else return -1;

        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return 0;
}

static void print_hex(FILE *fp, const uint8_t *buf, size_t len)
{
    size_t i;
    for (i = 0; i < len; ++i) {
        fprintf(fp, "%02x", (unsigned int)buf[i]);
    }
}

static int verify_digest(const char *label, const uint8_t *actual, size_t len, const char *expected_hex)
{
    uint8_t expected[64];

    if (len > sizeof(expected) || hex_decode(expected, len, expected_hex) != 0) {
        fprintf(stderr, "FAIL [%s]: invalid expected hex\n", label);
        return -1;
    }
    if (memcmp(actual, expected, len) != 0) {
        fprintf(stderr, "FAIL [%s]:\n  actual:   ", label);
        print_hex(stderr, actual, len);
        fprintf(stderr, "\n  expected: %s\n", expected_hex);
        return -1;
    }
    return 0;
}

/* RFC 7693 Appendix E grand self-test for BLAKE2b */
static int test_blake2b_rfc7693(void)
{
    static const size_t b2b_md_len[4] = { 20, 32, 48, 64 };
    static const size_t b2b_in_len[6] = { 0, 3, 128, 129, 255, 1024 };
    blake2b_state ctx;
    uint8_t md[64], key[64], in[1024], out[32];
    size_t i, j;

    if (php_blake2b_init(&ctx, 32) != 0) {
        return -1;
    }

    for (i = 0; i < 4; ++i) {
        size_t outlen = b2b_md_len[i];
        for (j = 0; j < 6; ++j) {
            size_t inlen = b2b_in_len[j];

            selftest_seq(in, inlen, (uint32_t)inlen);
            if (php_blake2b(md, outlen, in, inlen, NULL, 0) != 0) {
                return -1;
            }
            php_blake2b_update(&ctx, md, outlen);

            selftest_seq(key, outlen, (uint32_t)outlen);
            if (php_blake2b(md, outlen, in, inlen, key, outlen) != 0) {
                return -1;
            }
            php_blake2b_update(&ctx, md, outlen);
        }
    }

    if (php_blake2b_final(&ctx, out, 32) != 0) {
        return -1;
    }

    return verify_digest("blake2b/rfc7693-appendix-e", out, 32,
        "c23a7800d98123bd10f506c61e29da5603d763b8bbad2e737f5e765a7bccd475");
}

/* RFC 7693 Appendix E grand self-test for BLAKE2s */
static int test_blake2s_rfc7693(void)
{
    static const size_t b2s_md_len[4] = { 16, 20, 28, 32 };
    static const size_t b2s_in_len[6] = { 0, 3, 64, 65, 255, 1024 };
    blake2s_state ctx;
    uint8_t md[32], key[32], in[1024], out[32];
    size_t i, j;

    if (php_blake2s_init(&ctx, 32) != 0) {
        return -1;
    }

    for (i = 0; i < 4; ++i) {
        size_t outlen = b2s_md_len[i];
        for (j = 0; j < 6; ++j) {
            size_t inlen = b2s_in_len[j];

            selftest_seq(in, inlen, (uint32_t)inlen);
            if (php_blake2s(md, outlen, in, inlen, NULL, 0) != 0) {
                return -1;
            }
            php_blake2s_update(&ctx, md, outlen);

            selftest_seq(key, outlen, (uint32_t)outlen);
            if (php_blake2s(md, outlen, in, inlen, key, outlen) != 0) {
                return -1;
            }
            php_blake2s_update(&ctx, md, outlen);
        }
    }

    if (php_blake2s_final(&ctx, out, 32) != 0) {
        return -1;
    }

    return verify_digest("blake2s/rfc7693-appendix-e", out, 32,
        "6a411f08ce25adcdfb02aba641451cec53c598b24f4fc787fbdc88797f4c1dfe");
}

/* Folded 0..255 official KAT sweep + streaming step 1..129 + unaligned multi-block */
static int test_blake2b_suite(void)
{
    uint8_t key[BLAKE2B_KEYBYTES];
    uint8_t buf[256];
    uint8_t md[BLAKE2B_OUTBYTES];
    uint8_t md_stream[BLAKE2B_OUTBYTES];
    uint8_t large[16384 + 64];
    uint8_t large_ref[BLAKE2B_OUTBYTES];
    uint8_t overread_buf[64];
    blake2b_state ctx_k, ctx_u, overread_st;
    size_t i, step, off;

    if (test_blake2b_rfc7693() != 0) {
        return -1;
    }

    /* RFC 7693 "abc" */
    if (php_blake2b(md, 64, "abc", 3, NULL, 0) != 0 ||
        verify_digest("blake2b/abc", md, 64,
            "ba80a53f981c4d0d6a2797b69f12f6e94c212f14685ac4b74b12bb6fdbffa2d1"
            "7d87c5392aab792dc252d5de4533cc9518d38aa8dbf1925ab92386edd4009923") != 0) {
        return -1;
    }

    /* Regression test for blake2b_final() not writing beyond S->outlen when outlen > S->outlen */
    memset(overread_buf, 0xAA, sizeof(overread_buf));
    if (php_blake2b_init(&overread_st, 20) != 0 ||
        php_blake2b_update(&overread_st, "abc", 3) != 0 ||
        php_blake2b_final(&overread_st, overread_buf, sizeof(overread_buf)) != 0) {
        fprintf(stderr, "FAIL [blake2b/final-overread-regression]: call failed\n");
        return -1;
    }
    if (verify_digest("blake2b/final-overread-digest", overread_buf, 20,
            "384264f676f39536840523f284921cdc68b6846b") != 0) {
        return -1;
    }
    for (i = 20; i < sizeof(overread_buf); ++i) {
        if (overread_buf[i] != 0xAA) {
            fprintf(stderr, "FAIL [blake2b/final-overread-regression]: byte %u clobbered (0x%02x)\n",
                    (unsigned int)i, (unsigned int)overread_buf[i]);
            return -1;
        }
    }

    for (i = 0; i < sizeof(key); ++i) key[i] = (uint8_t)i;
    for (i = 0; i < sizeof(buf); ++i) buf[i] = (uint8_t)i;

    php_blake2b_init(&ctx_k, 64);
    php_blake2b_init(&ctx_u, 64);
    for (i = 0; i < 256; ++i) {
        if (php_blake2b(md, 64, buf, i, key, sizeof(key)) != 0) return -1;
        php_blake2b_update(&ctx_k, md, 64);

        if (php_blake2b(md, 64, buf, i, NULL, 0) != 0) return -1;
        php_blake2b_update(&ctx_u, md, 64);
    }
    php_blake2b_final(&ctx_k, md, 64);
    if (verify_digest("blake2b/kat256-keyed", md, 64,
            "79a51f891c56679c1fff4cff93a7f1ed2922d668560b880f2debecf630d3cdaf"
            "f59d3bb380d18c3c24d91e214c20085e6b4b081adccb8fc3025a96e520eb7c34") != 0) {
        return -1;
    }
    php_blake2b_final(&ctx_u, md, 64);
    if (verify_digest("blake2b/kat256-unkeyed", md, 64,
            "9509f3cc828c6fb8e7db1f607ea4bb2eb5f523f81fad4be5fabdf4b4f58b6a60"
            "daf580513ea5d404a692c91db485776daa30156fece3c1d7f3b2991d2213e111") != 0) {
        return -1;
    }

    /* Streaming across every chunk step 1..129 on length 255 */
    if (php_blake2b(md, 64, buf, 255, key, sizeof(key)) != 0) return -1;
    for (step = 1; step <= 129; ++step) {
        blake2b_state st;
        size_t pos = 0;

        if (php_blake2b_init_key(&st, 64, key, sizeof(key)) != 0) return -1;
        while (pos < 255) {
            size_t chunk = (255 - pos < step) ? (255 - pos) : step;
            php_blake2b_update(&st, buf + pos, chunk);
            pos += chunk;
        }
        if (php_blake2b_final(&st, md_stream, 64) != 0) return -1;
        if (memcmp(md, md_stream, 64) != 0) {
            fprintf(stderr, "FAIL [blake2b/stream step=%u]\n", (unsigned int)step);
            return -1;
        }
    }

    /* Multi-block unaligned input offsets 0..31 (16384 bytes) */
    for (i = 0; i < 16384; ++i) {
        large[i] = (uint8_t)((i * 31u + 17u) & 0xFFu);
    }
    if (php_blake2b(large_ref, 64, large, 16384, NULL, 0) != 0 ||
        verify_digest("blake2b/16k-aligned", large_ref, 64,
            "e43ea779389c4a5940d4e451815691b7f701f0dba35a7c12aa377596b5cca26a"
            "ee3c577772c5b6f104436fa6ec7161e3bae3cd27004ef7b2045a54de52d4bbbe") != 0) {
        return -1;
    }
    for (off = 1; off < 32; ++off) {
        memmove(large + off, large + (off - 1), 16384);
        if (php_blake2b(md, 64, large + off, 16384, NULL, 0) != 0 ||
            memcmp(md, large_ref, 64) != 0) {
            fprintf(stderr, "FAIL [blake2b/unaligned off=%u]\n", (unsigned int)off);
            return -1;
        }
    }

    /* Counter high-word wraparound (t[0] -> t[1]) + last_node (f[1] != 0) */
    {
        blake2b_state st;
        if (php_blake2b_init(&st, 64) != 0) return -1;
        st.t[0] = ~(uint64_t)0 - 64ULL;
        st.t[1] = 0x0123456789ABCDEFULL;
        st.last_node = 1;
        php_blake2b_update(&st, buf, 200);
        if (php_blake2b_final(&st, md, 64) != 0 ||
            verify_digest("blake2b/wrap-lastnode", md, 64,
                "c604ef4619b7dfe799a05f6c115bee2ebffe665b1d3e87360f3bb352eab2770f"
                "e258eb8d81c0387135c3b7c74ec05fdbe7d54ecc52595ce712443bfccdc5f801") != 0) {
            return -1;
        }
    }

#if defined(BLAKE2_DYNAMIC_DISPATCH)
    /* Differential compress check with 4 distinct non-zero t[0], t[1], f[0], f[1] */
    {
        blake2b_state st_ref, st_impl;
        if (php_blake2b_init(&st_ref, 64) != 0) return -1;
        st_ref.t[0] = 0x0123456789ABCDEFULL;
        st_ref.t[1] = 0xFEDCBA9876543210ULL;
        st_ref.f[0] = 0x0F1E2D3C4B5A6978ULL;
        st_ref.f[1] = 0x8796A5B4C3D2E1F0ULL;
        st_impl = st_ref;
        php_blake2b_compress_ref(&st_ref, buf + 1);
        php_blake2b_compress_impl(&st_impl, buf + 1);
        if (memcmp(st_ref.h, st_impl.h, sizeof(st_ref.h)) != 0) {
            fprintf(stderr, "FAIL [blake2b/compress-tf-differential]\n");
            return -1;
        }
    }
#endif

    return 0;
}

static int test_blake2s_suite(void)
{
    uint8_t key[BLAKE2S_KEYBYTES];
    uint8_t buf[256];
    uint8_t md[BLAKE2S_OUTBYTES];
    uint8_t md_stream[BLAKE2S_OUTBYTES];
    uint8_t large[16384 + 64];
    uint8_t large_ref[BLAKE2S_OUTBYTES];
    uint8_t overread_buf[64];
    blake2s_state ctx_k, ctx_u, overread_st;
    size_t i, step, off;

    if (test_blake2s_rfc7693() != 0) {
        return -1;
    }

    /* RFC 7693 "abc" */
    if (php_blake2s(md, 32, "abc", 3, NULL, 0) != 0 ||
        verify_digest("blake2s/abc", md, 32,
            "508c5e8c327c14e2e1a72ba34eeb452f37458b209ed63a294d999b4c86675982") != 0) {
        return -1;
    }

    /* Regression test for blake2s_final() stack buffer over-read when outlen > S->outlen */
    memset(overread_buf, 0xAA, sizeof(overread_buf));
    if (php_blake2s_init(&overread_st, 16) != 0 ||
        php_blake2s_update(&overread_st, "abc", 3) != 0 ||
        php_blake2s_final(&overread_st, overread_buf, sizeof(overread_buf)) != 0) {
        fprintf(stderr, "FAIL [blake2s/final-overread-regression]: call failed\n");
        return -1;
    }
    if (verify_digest("blake2s/final-overread-digest", overread_buf, 16,
            "aa4938119b1dc7b87cbad0ffd200d0ae") != 0) {
        return -1;
    }
    for (i = 16; i < sizeof(overread_buf); ++i) {
        if (overread_buf[i] != 0xAA) {
            fprintf(stderr, "FAIL [blake2s/final-overread-regression]: byte %u clobbered (0x%02x)\n",
                    (unsigned int)i, (unsigned int)overread_buf[i]);
            return -1;
        }
    }

    for (i = 0; i < sizeof(key); ++i) key[i] = (uint8_t)i;
    for (i = 0; i < sizeof(buf); ++i) buf[i] = (uint8_t)i;

    php_blake2s_init(&ctx_k, 32);
    php_blake2s_init(&ctx_u, 32);
    for (i = 0; i < 256; ++i) {
        if (php_blake2s(md, 32, buf, i, key, sizeof(key)) != 0) return -1;
        php_blake2s_update(&ctx_k, md, 32);

        if (php_blake2s(md, 32, buf, i, NULL, 0) != 0) return -1;
        php_blake2s_update(&ctx_u, md, 32);
    }
    php_blake2s_final(&ctx_k, md, 32);
    if (verify_digest("blake2s/kat256-keyed", md, 32,
            "2582f7b18a91f66ef22aa9455384ada69b2590306a6470ee8588df75ee982f02") != 0) {
        return -1;
    }
    php_blake2s_final(&ctx_u, md, 32);
    if (verify_digest("blake2s/kat256-unkeyed", md, 32,
            "6d86d20a9d486cc270bc10f4523a3e811f7f88636204b0a9a76277823b30b672") != 0) {
        return -1;
    }

    /* Streaming across every chunk step 1..129 on length 255 */
    if (php_blake2s(md, 32, buf, 255, key, sizeof(key)) != 0) return -1;
    for (step = 1; step <= 129; ++step) {
        blake2s_state st;
        size_t pos = 0;

        if (php_blake2s_init_key(&st, 32, key, sizeof(key)) != 0) return -1;
        while (pos < 255) {
            size_t chunk = (255 - pos < step) ? (255 - pos) : step;
            php_blake2s_update(&st, buf + pos, chunk);
            pos += chunk;
        }
        if (php_blake2s_final(&st, md_stream, 32) != 0) return -1;
        if (memcmp(md, md_stream, 32) != 0) {
            fprintf(stderr, "FAIL [blake2s/stream step=%u]\n", (unsigned int)step);
            return -1;
        }
    }

    /* Multi-block unaligned input offsets 0..31 (16384 bytes) */
    for (i = 0; i < 16384; ++i) {
        large[i] = (uint8_t)((i * 31u + 17u) & 0xFFu);
    }
    if (php_blake2s(large_ref, 32, large, 16384, NULL, 0) != 0 ||
        verify_digest("blake2s/16k-aligned", large_ref, 32,
            "cf25bcc6782abcd5f3407a2c59554cde6192c0a30ee64c83660eca1e34602306") != 0) {
        return -1;
    }
    for (off = 1; off < 32; ++off) {
        memmove(large + off, large + (off - 1), 16384);
        if (php_blake2s(md, 32, large + off, 16384, NULL, 0) != 0 ||
            memcmp(md, large_ref, 32) != 0) {
            fprintf(stderr, "FAIL [blake2s/unaligned off=%u]\n", (unsigned int)off);
            return -1;
        }
    }

    /* Counter high-word wraparound (t[0] -> t[1]) + last_node (f[1] != 0) */
    {
        blake2s_state st;
        if (php_blake2s_init(&st, 32) != 0) return -1;
        st.t[0] = ~(uint32_t)0 - 32U;
        st.t[1] = 0x12345678U;
        st.last_node = 1;
        php_blake2s_update(&st, buf, 100);
        if (php_blake2s_final(&st, md, 32) != 0 ||
            verify_digest("blake2s/wrap-lastnode", md, 32,
                "52e2726c86ca72bd40b8dd3acee006ea7e93506fbb35aac1a295a3ab3ddf56c3") != 0) {
            return -1;
        }
    }

#if defined(BLAKE2_DYNAMIC_DISPATCH)
    /* Differential compress check with 4 distinct non-zero t[0], t[1], f[0], f[1] */
    {
        blake2s_state st_ref, st_impl;
        if (php_blake2s_init(&st_ref, 32) != 0) return -1;
        st_ref.t[0] = 0x01234567U;
        st_ref.t[1] = 0x89ABCDEFU;
        st_ref.f[0] = 0xFEDCBA98U;
        st_ref.f[1] = 0x76543210U;
        st_impl = st_ref;
        php_blake2s_compress_ref(&st_ref, buf + 1);
        php_blake2s_compress_impl(&st_impl, buf + 1);
        if (memcmp(st_ref.h, st_impl.h, sizeof(st_ref.h)) != 0) {
            fprintf(stderr, "FAIL [blake2s/compress-tf-differential]\n");
            return -1;
        }
    }
#endif

    return 0;
}

static double now_sec(void)
{
    return (double)clock() / (double)CLOCKS_PER_SEC;
}

static void run_bench_b2b(const char *backend)
{
    static const size_t sizes[3] = { 32, 4096, 1048576 };
    static const int iters[3] = { 200000, 10000, 100 };
    uint8_t *buf = (uint8_t *)malloc(1048576);
    uint8_t out[64];
    int s, k;

    if (buf == NULL) return;
    memset(buf, 0x42, 1048576);

    for (s = 0; s < 3; ++s) {
        double t0 = now_sec();
        double dt;
        for (k = 0; k < iters[s]; ++k) {
            php_blake2b(out, 64, buf, sizes[s], NULL, 0);
        }
        dt = now_sec() - t0;
        if (dt <= 0.0) dt = 1e-9;
        printf("  bench blake2b[%-5s] %7u B: %8.1f MB/s (out[0]=%02x)\n",
               backend, (unsigned int)sizes[s],
               ((double)sizes[s] * (double)iters[s]) / (dt * 1048576.0),
               (unsigned int)out[0]);
    }
    free(buf);
}

static void run_bench_b2s(const char *backend)
{
    static const size_t sizes[3] = { 32, 4096, 1048576 };
    static const int iters[3] = { 200000, 10000, 100 };
    uint8_t *buf = (uint8_t *)malloc(1048576);
    uint8_t out[32];
    int s, k;

    if (buf == NULL) return;
    memset(buf, 0x42, 1048576);

    for (s = 0; s < 3; ++s) {
        double t0 = now_sec();
        double dt;
        for (k = 0; k < iters[s]; ++k) {
            php_blake2s(out, 32, buf, sizes[s], NULL, 0);
        }
        dt = now_sec() - t0;
        if (dt <= 0.0) dt = 1e-9;
        printf("  bench blake2s[%-5s] %7u B: %8.1f MB/s (out[0]=%02x)\n",
               backend, (unsigned int)sizes[s],
               ((double)sizes[s] * (double)iters[s]) / (dt * 1048576.0),
               (unsigned int)out[0]);
    }
    free(buf);
}

int main(int argc, char **argv)
{
    int do_bench = (argc > 1 && strcmp(argv[1], "--bench") == 0);
#ifdef BLAKE2_ENABLE_BACKEND_OVERRIDE
    static const char *b2b_tiers[] = { "ref", "sse2", "ssse3", "sse41", "avx", "avx2" };
    static const char *b2s_tiers[] = { "ref", "sse2", "ssse3", "sse41", "avx" };
    size_t t;
    int tested_b2b = 0;
    int tested_b2s = 0;
#endif

    php_blake2_dispatch_init();
    printf("default backends: blake2b=%s blake2s=%s\n",
           php_blake2b_backend_name(), php_blake2s_backend_name());

    if (test_blake2b_suite() != 0 || test_blake2s_suite() != 0) {
        return 1;
    }
    printf("PASS default (blake2b=%s, blake2s=%s)\n",
           php_blake2b_backend_name(), php_blake2s_backend_name());

#ifdef BLAKE2_ENABLE_BACKEND_OVERRIDE
    for (t = 0; t < sizeof(b2b_tiers) / sizeof(b2b_tiers[0]); ++t) {
        if (php_blake2b_dispatch_select(b2b_tiers[t]) == 0) {
            if (test_blake2b_suite() != 0) {
                fprintf(stderr, "FAIL blake2b tier=%s\n", b2b_tiers[t]);
                return 1;
            }
            printf("PASS blake2b tier=%s\n", b2b_tiers[t]);
            if (do_bench) {
                run_bench_b2b(b2b_tiers[t]);
            }
            ++tested_b2b;
        }
    }

    for (t = 0; t < sizeof(b2s_tiers) / sizeof(b2s_tiers[0]); ++t) {
        if (php_blake2s_dispatch_select(b2s_tiers[t]) == 0) {
            if (test_blake2s_suite() != 0) {
                fprintf(stderr, "FAIL blake2s tier=%s\n", b2s_tiers[t]);
                return 1;
            }
            printf("PASS blake2s tier=%s\n", b2s_tiers[t]);
            if (do_bench) {
                run_bench_b2s(b2s_tiers[t]);
            }
            ++tested_b2s;
        }
    }

    if (tested_b2b == 0 || tested_b2s == 0) {
        fprintf(stderr, "FAIL: no backends tested\n");
        return 1;
    }
#else
    if (do_bench) {
        run_bench_b2b(php_blake2b_backend_name());
        run_bench_b2s(php_blake2s_backend_name());
    }
#endif

    printf("ALL KAT TESTS PASSED\n");
    return 0;
}
