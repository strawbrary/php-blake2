#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#include "blake2.h"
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
#if ZEND_MODULE_API_NO >= 20010901
    STANDARD_MODULE_HEADER,
#endif
    PHP_BLAKE2_NAME,
    blake2_functions,
    NULL,
    NULL,
#if defined(ZTS) && defined(COMPILE_DL_BLAKE2) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
    PHP_RINIT(blake2),
#else
    NULL,
#endif
    NULL,
    NULL,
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

    result = blake2b(hashOutput, (size_t)hashByteLength, data, (size_t)dataByteLength, key, (size_t)keyLength);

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

    result = blake2s(hashOutput, (size_t)hashByteLength, data, (size_t)dataByteLength, key, (size_t)keyLength);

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
    char buf[1024];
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

    if (blake2b_init(S, hashByteLength) != 0) {
        php_stream_close(stream);
        zend_error(E_WARNING, "Error generating BLAKE2 hash");
        RETURN_FALSE;
    }

    while ((n = (ssize_t)php_stream_read(stream, buf, sizeof(buf))) > 0) {
        if (blake2b_update(S, (const uint8_t *)buf, (size_t)n) != 0) {
            php_stream_close(stream);
            zend_error(E_WARNING, "Error generating BLAKE2 hash");
            RETURN_FALSE;
        }
    }

    php_stream_close(stream);

    if (n < 0) {
        RETURN_FALSE;
    }

    if (blake2b_final(S, hashOutput, hashByteLength) != 0) {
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
