#ifndef PHP_BLAKE2_H
#define PHP_BLAKE2_H

PHP_MINIT_FUNCTION(blake2);
PHP_MINFO_FUNCTION(blake2);
#if defined(ZTS) && defined(COMPILE_DL_BLAKE2) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
PHP_RINIT_FUNCTION(blake2);
#endif

PHP_FUNCTION(blake2b);
PHP_FUNCTION(blake2s);
PHP_FUNCTION(blake2b_file);

extern zend_module_entry blake2_module_entry;
#define phpext_blake2_ptr &blake2_module_entry

#if defined(ZTS) && defined(COMPILE_DL_BLAKE2) && defined(ZEND_ENABLE_STATIC_TSRMLS_CACHE) && defined(ZEND_MODULE_API_NO) && ZEND_MODULE_API_NO >= 20151012
ZEND_TSRMLS_CACHE_EXTERN()
#endif

#endif
