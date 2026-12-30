--TEST--
Verify BLAKE2 algorithms are registered in ext/hash (hash_algos, hash, hash_file)
--SKIPIF--
<?php
if (!extension_loaded("blake2")) die("skip blake2 extension not loaded");
if (!extension_loaded("hash")) die("skip hash extension not loaded");
if (PHP_VERSION_ID < 70400) die("skip requires PHP 7.4+");
?>
--FILE--
<?php
$blake2bAlgos = array(
    'blake2b'     => 64,
    'blake2b-512' => 64,
    'blake2b-384' => 48,
    'blake2b-256' => 32,
);

$blake2sAlgos = array(
    'blake2s'     => 32,
    'blake2s-256' => 32,
    'blake2s-224' => 28,
    'blake2s-160' => 20,
    'blake2s-128' => 16,
);

$algos = hash_algos();
$hmacAlgos = hash_hmac_algos();

foreach (array_merge(array_keys($blake2bAlgos), array_keys($blake2sAlgos)) as $algo) {
    if (!in_array($algo, $algos, true)) {
        echo "MISSING FROM hash_algos: $algo\n";
    }
    if (!in_array($algo, $hmacAlgos, true)) {
        echo "MISSING FROM hash_hmac_algos: $algo\n";
    }
}

$inputs = array(
    '',
    'Hello world',
    "\x00abc\x00\xff",
    str_repeat('0123456789abcdef', 25),
);

foreach ($blake2bAlgos as $algo => $bytes) {
    foreach ($inputs as $input) {
        if (hash($algo, $input, false) !== blake2($input, $bytes, '', false)) {
            echo "HEX MISMATCH $algo\n";
        }
        $raw = hash($algo, $input, true);
        if (strlen($raw) !== $bytes || $raw !== blake2($input, $bytes, '', true)) {
            echo "RAW MISMATCH $algo\n";
        }
    }
}

foreach ($blake2sAlgos as $algo => $bytes) {
    foreach ($inputs as $input) {
        if (hash($algo, $input, false) !== blake2s($input, $bytes, '', false)) {
            echo "HEX MISMATCH $algo\n";
        }
        $raw = hash($algo, $input, true);
        if (strlen($raw) !== $bytes || $raw !== blake2s($input, $bytes, '', true)) {
            echo "RAW MISMATCH $algo\n";
        }
    }
}

$sample = dirname(__FILE__) . '/sample.txt';
$sampleBytes = file_get_contents($sample);

if (hash_file('blake2b', $sample) !== blake2_file($sample)) {
    echo "FILE MISMATCH blake2b vs blake2_file\n";
}
if (hash_file('blake2b', $sample, true) !== blake2_file($sample, true)) {
    echo "FILE RAW MISMATCH blake2b vs blake2_file\n";
}

foreach ($blake2bAlgos as $algo => $bytes) {
    if (hash_file($algo, $sample) !== blake2($sampleBytes, $bytes)) {
        echo "FILE MISMATCH $algo\n";
    }
}

foreach ($blake2sAlgos as $algo => $bytes) {
    if (hash_file($algo, $sample) !== blake2s($sampleBytes, $bytes)) {
        echo "FILE MISMATCH $algo\n";
    }
}

echo "OK\n";
?>
--EXPECT--
OK
