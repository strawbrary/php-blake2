--TEST--
Verify BLAKE2 support in hash_hmac, hash_pbkdf2, hash_hkdf, and HashContext serialization refusal
--SKIPIF--
<?php
if (!extension_loaded("blake2")) die("skip blake2 extension not loaded");
if (!extension_loaded("hash")) die("skip hash extension not loaded");
if (PHP_VERSION_ID < 70400) die("skip requires PHP 7.4+");
?>
--FILE--
<?php
function rfc2104_hmac($hashFn, $outBytes, $blockSize, $msg, $key) {
    if (strlen($key) > $blockSize) {
        $key = $hashFn($key, $outBytes, '', true);
    }
    $key = str_pad($key, $blockSize, "\x00");
    $ipad = $key ^ str_repeat("\x36", $blockSize);
    $opad = $key ^ str_repeat("\x5c", $blockSize);
    return bin2hex($hashFn($opad . $hashFn($ipad . $msg, $outBytes, '', true), $outBytes, '', true));
}

$msg = 'The quick brown fox jumps over the lazy dog';
$keys = array('short-key', str_repeat('K', 200));

foreach ($keys as $key) {
    $expected2b = rfc2104_hmac('blake2', 64, 128, $msg, $key);
    if (hash_hmac('blake2b', $msg, $key) !== $expected2b) {
        echo "HMAC MISMATCH blake2b\n";
    }
    $hmacCtx = hash_init('blake2b', HASH_HMAC, $key);
    hash_update($hmacCtx, substr($msg, 0, 15));
    hash_update($hmacCtx, substr($msg, 15));
    if (hash_final($hmacCtx) !== $expected2b) {
        echo "HMAC STREAM MISMATCH blake2b\n";
    }

    $expected2s = rfc2104_hmac('blake2s', 32, 64, $msg, $key);
    if (hash_hmac('blake2s', $msg, $key) !== $expected2s) {
        echo "HMAC MISMATCH blake2s\n";
    }
}

$sample = dirname(__FILE__) . '/sample.txt';
$sampleBytes = file_get_contents($sample);
if (hash_hmac_file('blake2b-256', $sample, 'secret') !== hash_hmac('blake2b-256', $sampleBytes, 'secret')) {
    echo "HMAC_FILE MISMATCH blake2b-256\n";
}

foreach (array('blake2b', 'blake2b-256', 'blake2s', 'blake2s-256') as $algo) {
    $pbkdf2 = hash_pbkdf2($algo, 'password', 'salt', 10, 32);
    $pbkdf2Raw = hash_pbkdf2($algo, 'password', 'salt', 10, 16, true);
    if (strlen($pbkdf2) !== 32 || strlen($pbkdf2Raw) !== 16 || bin2hex($pbkdf2Raw) !== $pbkdf2) {
        echo "PBKDF2 BAD OUTPUT $algo\n";
    }
    $hkdf = hash_hkdf($algo, 'input-key-material', 32, 'info', 'salt');
    if (strlen($hkdf) !== 32) {
        echo "HKDF BAD OUTPUT $algo\n";
    }

    if (PHP_VERSION_ID >= 80000) {
        $threw = false;
        try {
            serialize(hash_init($algo));
        } catch (Exception $e) {
            $threw = (stripos($e->getMessage(), 'serialize') !== false);
        }
        if (!$threw) {
            echo "SERIALIZE DID NOT THROW $algo\n";
        }
    }
}

echo "OK\n";
?>
--EXPECT--
OK
