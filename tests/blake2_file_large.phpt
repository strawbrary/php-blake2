--TEST--
Verify blake2b_file, blake2_file, and b2sum across 8 KB buffer boundaries and missing files
--SKIPIF--
<?php if (!extension_loaded("blake2")) print "skip"; ?>
--FILE--
<?php
$sizes = array(8191, 8192, 8193, 20480);

foreach ($sizes as $size) {
    $payload = '';
    for ($i = 0; $i < $size; $i++) {
        $payload .= chr(($i * 73 + 19) & 0xFF);
    }

    $tmp = tempnam(sys_get_temp_dir(), 'b2f');
    if ($tmp === false) {
        echo "TEMPNAME FAILED\n";
        exit(1);
    }

    try {
        file_put_contents($tmp, $payload);
        $expectedHex = blake2b($payload);
        $expectedRaw = blake2b($payload, 64, '', true);

        if (blake2b_file($tmp) !== $expectedHex ||
            blake2_file($tmp) !== $expectedHex ||
            b2sum($tmp) !== $expectedHex) {
            echo "HEX MISMATCH size=$size\n";
        }

        if (blake2b_file($tmp, true) !== $expectedRaw ||
            blake2_file($tmp, true) !== $expectedRaw ||
            b2sum($tmp, true) !== $expectedRaw) {
            echo "RAW MISMATCH size=$size\n";
        }

        if (PHP_VERSION_ID >= 70400 && hash_file('blake2b', $tmp) !== $expectedHex) {
            echo "EXT/HASH FILE MISMATCH size=$size\n";
        }
    } finally {
        @unlink($tmp);
    }
}

$missing = sys_get_temp_dir() . DIRECTORY_SEPARATOR . 'php_blake2_nonexistent_' . uniqid('', true);
var_dump(@blake2b_file($missing));
echo "OK\n";
?>
--EXPECT--
bool(false)
OK
