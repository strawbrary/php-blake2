#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 70400
#define PHP_BLAKE2_ENABLE_HASH_EXT 1
#include "ext/hash/php_hash.h"
#endif
#include "blake2.h"
#include "blake2-dispatch.h"
#include "php_blake2.h"

#define PHP_BLAKE2_NAME "BLAKE2"
#define PHP_BLAKE2_VERSION "0.1.0"

#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 80000
ZEND_BEGIN_ARG_WITH_RETURN_TYPE_MASK_EX(arginfo_blake2b, 0, 1, MAY_BE_STRING|MAY_BE_FALSE)
    ZEND_ARG_TYPE_INFO(0, str, IS_STRING, 0)
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, outputSize, IS_LONG, 0, "64")
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, key, IS_STRING, 0, "\"\"")
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, rawOutput, _IS_BOOL, 0, "false")
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_MASK_EX(arginfo_blake2s, 0, 1, MAY_BE_STRING|MAY_BE_FALSE)
    ZEND_ARG_TYPE_INFO(0, str, IS_STRING, 0)
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, outputSize, IS_LONG, 0, "32")
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, key, IS_STRING, 0, "\"\"")
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, rawOutput, _IS_BOOL, 0, "false")
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_MASK_EX(arginfo_blake2b_file, 0, 1, MAY_BE_STRING|MAY_BE_FALSE)
    ZEND_ARG_TYPE_INFO(0, filename, IS_STRING, 0)
    ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, rawOutput, _IS_BOOL, 0, "false")
ZEND_END_ARG_INFO()
#else
ZEND_BEGIN_ARG_INFO_EX(arginfo_blake2b, 0, 0, 1)
    ZEND_ARG_INFO(0, str)
    ZEND_ARG_INFO(0, outputSize)
    ZEND_ARG_INFO(0, key)
    ZEND_ARG_INFO(0, rawOutput)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_blake2s, 0, 0, 1)
    ZEND_ARG_INFO(0, str)
    ZEND_ARG_INFO(0, outputSize)
    ZEND_ARG_INFO(0, key)
    ZEND_ARG_INFO(0, rawOutput)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_blake2b_file, 0, 0, 1)
    ZEND_ARG_INFO(0, filename)
    ZEND_ARG_INFO(0, rawOutput)
ZEND_END_ARG_INFO()
#endif

static const zend_function_entry blake2_functions[] = {
    PHP_FE(blake2b, arginfo_blake2b)
    PHP_FALIAS(blake2, blake2b, arginfo_blake2b)
    PHP_FE(blake2s, arginfo_blake2s)
    PHP_FE(blake2b_file, arginfo_blake2b_file)
    PHP_FALIAS(blake2_file, blake2b_file, arginfo_blake2b_file)
    PHP_FALIAS(b2sum, blake2b_file, arginfo_blake2b_file)
    PHP_FE_END
};

static void php_blake2_bin2hex(char *out, const unsigned char *in, size_t in_len)
{
    static const char hexits[17] = "0123456789abcdef";
    size_t i;

    for (i = 0; i < in_len; i++) {
        out[2 * i]     = hexits[in[i] >> 4];
        out[2 * i + 1] = hexits[in[i] & 0x0f];
    }
    out[2 * in_len] = '\0';
}

#ifdef PHP_BLAKE2_ENABLE_HASH_EXT
#if PHP_VERSION_ID >= 80100
#define PHP_BLAKE2_HASH_INIT_PROTO(name) static void name(void *context, HashTable *args)
#define PHP_BLAKE2_HASH_INIT_UNUSED() ((void)args)
#else
#define PHP_BLAKE2_HASH_INIT_PROTO(name) static void name(void *context)
#define PHP_BLAKE2_HASH_INIT_UNUSED() ((void)0)
#endif

#define PHP_BLAKE2B_DEFINE_HASH_INIT(name, outlen) \
PHP_BLAKE2_HASH_INIT_PROTO(name) \
{ \
    PHP_BLAKE2_HASH_INIT_UNUSED(); \
    (void)php_blake2b_init((blake2b_state *)context, (outlen)); \
}

#define PHP_BLAKE2S_DEFINE_HASH_INIT(name, outlen) \
PHP_BLAKE2_HASH_INIT_PROTO(name) \
{ \
    PHP_BLAKE2_HASH_INIT_UNUSED(); \
    (void)php_blake2s_init((blake2s_state *)context, (outlen)); \
}

PHP_BLAKE2B_DEFINE_HASH_INIT(php_blake2b_512_hash_init, 64)
PHP_BLAKE2B_DEFINE_HASH_INIT(php_blake2b_384_hash_init, 48)
PHP_BLAKE2B_DEFINE_HASH_INIT(php_blake2b_256_hash_init, 32)
PHP_BLAKE2S_DEFINE_HASH_INIT(php_blake2s_256_hash_init, 32)
PHP_BLAKE2S_DEFINE_HASH_INIT(php_blake2s_224_hash_init, 28)
PHP_BLAKE2S_DEFINE_HASH_INIT(php_blake2s_160_hash_init, 20)
PHP_BLAKE2S_DEFINE_HASH_INIT(php_blake2s_128_hash_init, 16)

static void php_blake2b_hash_update(void *context, const unsigned char *input, size_t len)
{
    (void)php_blake2b_update((blake2b_state *)context, input, len);
}

static void php_blake2s_hash_update(void *context, const unsigned char *input, size_t len)
{
    (void)php_blake2s_update((blake2s_state *)context, input, len);
}

static void php_blake2b_hash_final(unsigned char *digest, void *context)
{
    blake2b_state *state = (blake2b_state *)context;

    (void)php_blake2b_final(state, digest, state->outlen);
#ifdef ZEND_SECURE_ZERO
    ZEND_SECURE_ZERO(state, sizeof(*state));
#else
    memset(state, 0, sizeof(*state));
#endif
}

static void php_blake2s_hash_final(unsigned char *digest, void *context)
{
    blake2s_state *state = (blake2s_state *)context;

    (void)php_blake2s_final(state, digest, state->outlen);
#ifdef ZEND_SECURE_ZERO
    ZEND_SECURE_ZERO(state, sizeof(*state));
#else
    memset(state, 0, sizeof(*state));
#endif
}

#if PHP_VERSION_ID >= 80400
static zend_result php_blake2_hash_copy(const void *ops, const void *orig_context, void *dest_context)
#else
static int php_blake2_hash_copy(const void *ops, void *orig_context, void *dest_context)
#endif
{
    const php_hash_ops *hash_ops = (const php_hash_ops *)ops;

    memcpy(dest_context, orig_context, hash_ops->context_size);
    return SUCCESS;
}

#if PHP_VERSION_ID >= 80000
#define PHP_BLAKE2_DEFINE_HASH_OPS(sym, algo_name, init_fn, update_fn, final_fn, digest_bytes, block_bytes, ctx_type) \
static const php_hash_ops sym = { \
    .algo = algo_name, \
    .hash_init = init_fn, \
    .hash_update = update_fn, \
    .hash_final = final_fn, \
    .hash_copy = php_blake2_hash_copy, \
    .hash_serialize = NULL, \
    .hash_unserialize = NULL, \
    .serialize_spec = NULL, \
    .digest_size = (digest_bytes), \
    .block_size = (block_bytes), \
    .context_size = sizeof(ctx_type), \
    .is_crypto = 1 \
}
#else
#define PHP_BLAKE2_DEFINE_HASH_OPS(sym, algo_name, init_fn, update_fn, final_fn, digest_bytes, block_bytes, ctx_type) \
static const php_hash_ops sym = { \
    init_fn, \
    update_fn, \
    final_fn, \
    php_blake2_hash_copy, \
    (digest_bytes), \
    (block_bytes), \
    sizeof(ctx_type), \
    1 \
}
#endif

PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2b_ops, "blake2b", php_blake2b_512_hash_init, php_blake2b_hash_update, php_blake2b_hash_final, 64, BLAKE2B_BLOCKBYTES, blake2b_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2b_512_ops, "blake2b-512", php_blake2b_512_hash_init, php_blake2b_hash_update, php_blake2b_hash_final, 64, BLAKE2B_BLOCKBYTES, blake2b_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2b_384_ops, "blake2b-384", php_blake2b_384_hash_init, php_blake2b_hash_update, php_blake2b_hash_final, 48, BLAKE2B_BLOCKBYTES, blake2b_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2b_256_ops, "blake2b-256", php_blake2b_256_hash_init, php_blake2b_hash_update, php_blake2b_hash_final, 32, BLAKE2B_BLOCKBYTES, blake2b_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2s_ops, "blake2s", php_blake2s_256_hash_init, php_blake2s_hash_update, php_blake2s_hash_final, 32, BLAKE2S_BLOCKBYTES, blake2s_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2s_256_ops, "blake2s-256", php_blake2s_256_hash_init, php_blake2s_hash_update, php_blake2s_hash_final, 32, BLAKE2S_BLOCKBYTES, blake2s_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2s_224_ops, "blake2s-224", php_blake2s_224_hash_init, php_blake2s_hash_update, php_blake2s_hash_final, 28, BLAKE2S_BLOCKBYTES, blake2s_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2s_160_ops, "blake2s-160", php_blake2s_160_hash_init, php_blake2s_hash_update, php_blake2s_hash_final, 20, BLAKE2S_BLOCKBYTES, blake2s_state);
PHP_BLAKE2_DEFINE_HASH_OPS(php_hash_blake2s_128_ops, "blake2s-128", php_blake2s_128_hash_init, php_blake2s_hash_update, php_blake2s_hash_final, 16, BLAKE2S_BLOCKBYTES, blake2s_state);

static void php_blake2_register_hash_algo(const char *name, const php_hash_ops *ops)
{
    size_t name_len = strlen(name);
#if PHP_VERSION_ID >= 80000
    zend_string *algo = zend_string_init(name, name_len, 1);

    if (php_hash_fetch_ops(algo) == NULL) {
        php_hash_register_algo(name, ops);
    }
    zend_string_release(algo);
#else
    if (php_hash_fetch_ops(name, name_len) == NULL) {
        php_hash_register_algo(name, ops);
    }
#endif
}

static const zend_module_dep blake2_deps[] = {
    ZEND_MOD_REQUIRED("hash")
    ZEND_MOD_END
};
#endif

PHP_MINIT_FUNCTION(blake2)
{
    (void)type;
    (void)module_number;

    php_blake2_dispatch_init();

#ifdef PHP_BLAKE2_ENABLE_HASH_EXT
    php_blake2_register_hash_algo("blake2b", &php_hash_blake2b_ops);
    php_blake2_register_hash_algo("blake2b-512", &php_hash_blake2b_512_ops);
    php_blake2_register_hash_algo("blake2b-384", &php_hash_blake2b_384_ops);
    php_blake2_register_hash_algo("blake2b-256", &php_hash_blake2b_256_ops);
    php_blake2_register_hash_algo("blake2s", &php_hash_blake2s_ops);
    php_blake2_register_hash_algo("blake2s-256", &php_hash_blake2s_256_ops);
    php_blake2_register_hash_algo("blake2s-224", &php_hash_blake2s_224_ops);
    php_blake2_register_hash_algo("blake2s-160", &php_hash_blake2s_160_ops);
    php_blake2_register_hash_algo("blake2s-128", &php_hash_blake2s_128_ops);
#endif

    return SUCCESS;
}

PHP_MINFO_FUNCTION(blake2)
{
    (void)zend_module;

    php_info_print_table_start();
    php_info_print_table_row(2, "BLAKE2 support", "enabled");
    php_info_print_table_row(2, "Extension version", PHP_BLAKE2_VERSION);
    php_info_print_table_row(2, "BLAKE2b backend", php_blake2b_backend_name());
    php_info_print_table_row(2, "BLAKE2s backend", php_blake2s_backend_name());
    php_info_print_table_end();
}

#if defined(ZTS) && defined(COMPILE_DL_BLAKE2) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
PHP_RINIT_FUNCTION(blake2)
{
    (void)type;
    (void)module_number;
    ZEND_TSRMLS_CACHE_UPDATE();
    return SUCCESS;
}
#endif

zend_module_entry blake2_module_entry = {
#ifdef PHP_BLAKE2_ENABLE_HASH_EXT
    STANDARD_MODULE_HEADER_EX,
    NULL,
    blake2_deps,
#elif ZEND_MODULE_API_NO >= 20010901
    STANDARD_MODULE_HEADER,
#endif
    PHP_BLAKE2_NAME,
    blake2_functions,
    PHP_MINIT(blake2),
    NULL,
#if defined(ZTS) && defined(COMPILE_DL_BLAKE2) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
    PHP_RINIT(blake2),
#else
    NULL,
#endif
    NULL,
    PHP_MINFO(blake2),
#if ZEND_MODULE_API_NO >= 20010901
    PHP_BLAKE2_VERSION,
#endif
    STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_BLAKE2
#if defined(ZTS) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(blake2)
#endif

PHP_FUNCTION(blake2b)
{
#if ZEND_MODULE_API_NO >= 20151012
    zend_long hashByteLength = BLAKE2B_OUTBYTES;
    size_t dataByteLength;
    size_t keyLength = 0;
#else
    long hashByteLength = BLAKE2B_OUTBYTES;
    int dataByteLength;
    int keyLength = 0;
#endif
    char *data;
    char *key = NULL;
#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 80000
    bool rawOutput = false;
#else
    zend_bool rawOutput = 0;
#endif
    int hasError = 0;
    unsigned char hashOutput[BLAKE2B_OUTBYTES];
    int result;

#if ZEND_MODULE_API_NO >= 20151012
    if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|lsb", &data, &dataByteLength, &hashByteLength, &key, &keyLength, &rawOutput) == FAILURE) {
        return;
    }
#else
    if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "s|lsb", &data, &dataByteLength, &hashByteLength, &key, &keyLength, &rawOutput) == FAILURE) {
        return;
    }
    if (dataByteLength < 0 || keyLength < 0) {
        zend_error(E_WARNING, "Invalid BLAKE2 input length");
        RETURN_FALSE;
    }
#endif

    if (hashByteLength < 1) {
        hasError = 1;
        zend_error(E_WARNING, "BLAKE2 output length is too short");
    } else if (hashByteLength > BLAKE2B_OUTBYTES) {
        hasError = 1;
        zend_error(E_WARNING, "BLAKE2 output length is too long");
    }

    if ((size_t)keyLength > (size_t)BLAKE2B_KEYBYTES) {
        hasError = 1;
        zend_error(E_WARNING, "BLAKE2 key length is too long");
    }

    if (hasError) {
        RETURN_FALSE;
    }

#ifdef ZEND_ASSERT
    ZEND_ASSERT((size_t)hashByteLength <= sizeof(hashOutput));
#endif
    if ((size_t)hashByteLength > sizeof(hashOutput)) {
        zend_error(E_WARNING, "BLAKE2 output length is too long");
        RETURN_FALSE;
    }

    result = php_blake2b(hashOutput, (size_t)hashByteLength, data, (size_t)dataByteLength, key, (size_t)keyLength);

    if (result != 0) {
        zend_error(E_WARNING, "Error generating BLAKE2 hash");
        RETURN_FALSE;
    }

    if (rawOutput) {
#if ZEND_MODULE_API_NO >= 20151012
        RETURN_STRINGL((char *)hashOutput, (size_t)hashByteLength);
#else
        RETURN_STRINGL((char *)hashOutput, (int)hashByteLength, 1);
#endif
    } else {
#if ZEND_MODULE_API_NO >= 20151012
        zend_string *hexDigest = zend_string_alloc((size_t)hashByteLength * 2, 0);

        php_blake2_bin2hex(ZSTR_VAL(hexDigest), hashOutput, (size_t)hashByteLength);
        RETURN_NEW_STR(hexDigest);
#else
        char *hexDigest = safe_emalloc((size_t)hashByteLength, 2, 1);

        php_blake2_bin2hex(hexDigest, hashOutput, (size_t)hashByteLength);
        RETURN_STRINGL(hexDigest, (int)(hashByteLength * 2), 0);
#endif
    }
}

PHP_FUNCTION(blake2s)
{
#if ZEND_MODULE_API_NO >= 20151012
    zend_long hashByteLength = BLAKE2S_OUTBYTES;
    size_t dataByteLength;
    size_t keyLength = 0;
#else
    long hashByteLength = BLAKE2S_OUTBYTES;
    int dataByteLength;
    int keyLength = 0;
#endif
    char *data;
    char *key = NULL;
#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 80000
    bool rawOutput = false;
#else
    zend_bool rawOutput = 0;
#endif
    int hasError = 0;
    unsigned char hashOutput[BLAKE2S_OUTBYTES];
    int result;

#if ZEND_MODULE_API_NO >= 20151012
    if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|lsb", &data, &dataByteLength, &hashByteLength, &key, &keyLength, &rawOutput) == FAILURE) {
        return;
    }
#else
    if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "s|lsb", &data, &dataByteLength, &hashByteLength, &key, &keyLength, &rawOutput) == FAILURE) {
        return;
    }
    if (dataByteLength < 0 || keyLength < 0) {
        zend_error(E_WARNING, "Invalid BLAKE2s input length");
        RETURN_FALSE;
    }
#endif

    if (hashByteLength < 1) {
        hasError = 1;
        zend_error(E_WARNING, "BLAKE2s output length is too short");
    } else if (hashByteLength > BLAKE2S_OUTBYTES) {
        hasError = 1;
        zend_error(E_WARNING, "BLAKE2s output length is too long");
    }

    if ((size_t)keyLength > (size_t)BLAKE2S_KEYBYTES) {
        hasError = 1;
        zend_error(E_WARNING, "BLAKE2s key length is too long");
    }

    if (hasError) {
        RETURN_FALSE;
    }

#ifdef ZEND_ASSERT
    ZEND_ASSERT((size_t)hashByteLength <= sizeof(hashOutput));
#endif
    if ((size_t)hashByteLength > sizeof(hashOutput)) {
        zend_error(E_WARNING, "BLAKE2s output length is too long");
        RETURN_FALSE;
    }

    result = php_blake2s(hashOutput, (size_t)hashByteLength, data, (size_t)dataByteLength, key, (size_t)keyLength);

    if (result != 0) {
        zend_error(E_WARNING, "Error generating BLAKE2s hash");
        RETURN_FALSE;
    }

    if (rawOutput) {
#if ZEND_MODULE_API_NO >= 20151012
        RETURN_STRINGL((char *)hashOutput, (size_t)hashByteLength);
#else
        RETURN_STRINGL((char *)hashOutput, (int)hashByteLength, 1);
#endif
    } else {
#if ZEND_MODULE_API_NO >= 20151012
        zend_string *hexDigest = zend_string_alloc((size_t)hashByteLength * 2, 0);

        php_blake2_bin2hex(ZSTR_VAL(hexDigest), hashOutput, (size_t)hashByteLength);
        RETURN_NEW_STR(hexDigest);
#else
        char *hexDigest = safe_emalloc((size_t)hashByteLength, 2, 1);

        php_blake2_bin2hex(hexDigest, hashOutput, (size_t)hashByteLength);
        RETURN_STRINGL(hexDigest, (int)(hashByteLength * 2), 0);
#endif
    }
}

PHP_FUNCTION(blake2b_file)
{
    const size_t hashByteLength = BLAKE2B_OUTBYTES;
#if ZEND_MODULE_API_NO >= 20151012
    size_t dataByteLength;
#else
    int dataByteLength;
#endif
    char *data;
#if defined(PHP_VERSION_ID) && PHP_VERSION_ID >= 80000
    bool rawOutput = false;
#else
    zend_bool rawOutput = 0;
#endif
    php_stream *stream;
    ssize_t n;
    BLAKE2_ALIGN(32) char buf[8192];
    blake2b_state S[1];
    unsigned char hashOutput[BLAKE2B_OUTBYTES];

#if ZEND_MODULE_API_NO >= 20151012
    if (zend_parse_parameters(ZEND_NUM_ARGS(), "p|b", &data, &dataByteLength, &rawOutput) == FAILURE) {
        return;
    }
#else
    if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "p|b", &data, &dataByteLength, &rawOutput) == FAILURE) {
        return;
    }
#endif
    (void)dataByteLength;

    stream = php_stream_open_wrapper(data, "rb", REPORT_ERRORS, NULL);
    if (!stream) {
        RETURN_FALSE;
    }

    if (php_blake2b_init(S, hashByteLength) != 0) {
        php_stream_close(stream);
        zend_error(E_WARNING, "Error generating BLAKE2 hash");
        RETURN_FALSE;
    }

    while ((n = (ssize_t)php_stream_read(stream, buf, sizeof(buf))) > 0) {
        if (php_blake2b_update(S, (const uint8_t *)buf, (size_t)n) != 0) {
            php_stream_close(stream);
            zend_error(E_WARNING, "Error generating BLAKE2 hash");
            RETURN_FALSE;
        }
    }

    php_stream_close(stream);

    if (n < 0) {
        RETURN_FALSE;
    }

    if (php_blake2b_final(S, hashOutput, hashByteLength) != 0) {
        zend_error(E_WARNING, "Error generating BLAKE2 hash");
        RETURN_FALSE;
    }

    if (rawOutput) {
#if ZEND_MODULE_API_NO >= 20151012
        RETURN_STRINGL((char *)hashOutput, hashByteLength);
#else
        RETURN_STRINGL((char *)hashOutput, (int)hashByteLength, 1);
#endif
    } else {
#if ZEND_MODULE_API_NO >= 20151012
        zend_string *hexDigest = zend_string_alloc(hashByteLength * 2, 0);

        php_blake2_bin2hex(ZSTR_VAL(hexDigest), hashOutput, hashByteLength);
        RETURN_NEW_STR(hexDigest);
#else
        char *hexDigest = safe_emalloc(hashByteLength, 2, 1);

        php_blake2_bin2hex(hexDigest, hashOutput, hashByteLength);
        RETURN_STRINGL(hexDigest, (int)(hashByteLength * 2), 0);
#endif
    }
}
