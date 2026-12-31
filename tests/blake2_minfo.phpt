--TEST--
Verify BLAKE2 phpinfo() / ReflectionExtension::info() reports extension version and active backends
--SKIPIF--
<?php
if (!extension_loaded("blake2")) print "skip";
if (PHP_SAPI !== 'cli') print "skip CLI only";
?>
--FILE--
<?php
$ext = new ReflectionExtension('BLAKE2');
ob_start();
$ext->info();
$info = ob_get_clean();

$checks = array(
    'support' => '/^BLAKE2 support => enabled\r?$/m',
    'version' => '/^Extension version => [0-9]+\.[0-9]+\.[0-9]+.*\r?$/m',
    'blake2b' => '/^BLAKE2b backend => (avx2|avx|sse41|ssse3|sse2|ref)\r?$/m',
    'blake2s' => '/^BLAKE2s backend => (avx|sse41|ssse3|sse2|ref)\r?$/m',
);

foreach ($checks as $name => $pattern) {
    if (!preg_match($pattern, $info)) {
        echo "MISSING $name\n";
        echo $info;
    }
}
echo "OK\n";
?>
--EXPECT--
OK
