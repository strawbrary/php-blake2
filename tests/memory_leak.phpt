--TEST--
Verify blake2(), blake2s(), and blake2_file() do not leak memory on repeated calls
--SKIPIF--
<?php
if (!extension_loaded("blake2")) die("skip blake2 extension not loaded");
if (getenv("USE_ZEND_ALLOC") === "0") die("skip Zend MM disabled");
?>
--FILE--
<?php
$i = 0;
$before = 0;
$after = 0;
$r = null;
$sample = dirname(__FILE__) . '/sample.txt';

for ($i = 0; $i < 200; $i++) {
    $r = blake2('test');
    blake2('test', 32);
    blake2('test', 64, '', true);
    $r = blake2s('test');
    blake2s('test', 32, '', true);
}
for ($i = 0; $i < 20; $i++) {
    $r = blake2_file($sample);
    blake2_file($sample, true);
}

$before = memory_get_usage();
for ($i = 0; $i < 20000; $i++) {
    $r = blake2('test');
    blake2('test', 32);
    blake2('test', 64, '', true);
    $r = blake2s('test');
    blake2s('test', 32, '', true);
}
for ($i = 0; $i < 500; $i++) {
    $r = blake2_file($sample);
    blake2_file($sample, true);
}
$after = memory_get_usage();

if (($after - $before) > 4096) {
    echo "Memory grew by " . ($after - $before) . " bytes\n";
} else {
    echo "OK\n";
}
?>
--EXPECT--
OK
