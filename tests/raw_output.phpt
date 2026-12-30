--TEST--
Verify blake2, blake2b, blake2s, blake2_file, and b2sum raw binary output and binary-safe inputs
--SKIPIF--
<?php if (!extension_loaded("blake2")) print "skip"; ?>
--FILE--
<?php
$inputs = array('', 'abc', "\x00abc\x00\xff", 'The quick brown fox jumps over the lazy dog');
$keys = array('', 'foobar', "\x00secret\x00key\xff");

foreach ($inputs as $input) {
    if (blake2($input) !== blake2($input, 64, '', false)) {
        echo "DEFAULT ARG MISMATCH blake2\n";
    }
    if (blake2b($input) !== blake2($input)) {
        echo "ALIAS MISMATCH blake2b\n";
    }
    if (blake2s($input) !== blake2s($input, 32, '', false)) {
        echo "DEFAULT ARG MISMATCH blake2s\n";
    }
}

foreach (array(1, 16, 20, 32, 64) as $bytes) {
    foreach ($keys as $key) {
        foreach ($inputs as $input) {
            $raw = blake2($input, $bytes, $key, true);
            $hex = blake2($input, $bytes, $key, false);
            if (strlen($raw) !== $bytes || bin2hex($raw) !== $hex) {
                echo "MISMATCH blake2 bytes=$bytes\n";
            }
            if (blake2b($input, $bytes, $key, true) !== $raw) {
                echo "MISMATCH blake2b raw bytes=$bytes\n";
            }
        }
    }
}

foreach (array(1, 16, 20, 32) as $bytes) {
    foreach ($keys as $key) {
        foreach ($inputs as $input) {
            $raw = blake2s($input, $bytes, $key, true);
            $hex = blake2s($input, $bytes, $key, false);
            if (strlen($raw) !== $bytes || bin2hex($raw) !== $hex) {
                echo "MISMATCH blake2s bytes=$bytes\n";
            }
        }
    }
}

$sample = dirname(__FILE__) . '/sample.txt';
$fileHex = blake2_file($sample, false);
$fileRaw = blake2_file($sample, true);
if (strlen($fileRaw) !== 64 || bin2hex($fileRaw) !== $fileHex) {
    echo "MISMATCH blake2_file raw\n";
}
if (blake2b_file($sample, true) !== $fileRaw || blake2b_file($sample, false) !== $fileHex) {
    echo "MISMATCH blake2b_file raw\n";
}
if (b2sum($sample, true) !== $fileRaw || b2sum($sample, false) !== $fileHex) {
    echo "MISMATCH b2sum raw\n";
}

echo "OK\n";
?>
--EXPECT--
OK
