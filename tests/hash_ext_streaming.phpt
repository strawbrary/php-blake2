--TEST--
Verify incremental BLAKE2 streaming via hash_init, hash_update, hash_update_stream, hash_update_file, hash_copy, and hash_final
--SKIPIF--
<?php
if (!extension_loaded("blake2")) die("skip blake2 extension not loaded");
if (!extension_loaded("hash")) die("skip hash extension not loaded");
if (PHP_VERSION_ID < 70400) die("skip requires PHP 7.4+");
?>
--FILE--
<?php
$chunks = array(
    'a',
    str_repeat('b', 17),
    str_repeat('c', 64),
    str_repeat('d', 128),
    str_repeat('e', 129),
    str_repeat("\x00\xff", 130),
);
$full = implode('', $chunks);

foreach (array('blake2b', 'blake2b-256', 'blake2s', 'blake2s-128') as $algo) {
    $ctx = hash_init($algo);
    foreach ($chunks as $chunk) {
        hash_update($ctx, $chunk);
    }
    $streamDigest = hash_final($ctx);
    if ($streamDigest !== hash($algo, $full)) {
        echo "STREAM MISMATCH $algo\n";
    }

    /* Verify hash_copy branches independently without mutating original */
    $base = hash_init($algo);
    hash_update($base, $chunks[0] . $chunks[1] . $chunks[2]);
    $copy = hash_copy($base);
    hash_update($base, 'branch-A');
    hash_update($copy, 'branch-B');
    $digestA = hash_final($base);
    $digestB = hash_final($copy);
    if ($digestA !== hash($algo, $chunks[0] . $chunks[1] . $chunks[2] . 'branch-A')) {
        echo "COPY BASE MISMATCH $algo\n";
    }
    if ($digestB !== hash($algo, $chunks[0] . $chunks[1] . $chunks[2] . 'branch-B')) {
        echo "COPY CLONE MISMATCH $algo\n";
    }
    if ($digestA === $digestB) {
        echo "COPY COLLISION $algo\n";
    }

    /* Verify hash_update_stream and hash_update_file */
    $mem = fopen('php://memory', 'rb+');
    fwrite($mem, $full);
    rewind($mem);
    $streamCtx = hash_init($algo);
    hash_update_stream($streamCtx, $mem);
    fclose($mem);
    if (hash_final($streamCtx, true) !== hash($algo, $full, true)) {
        echo "UPDATE_STREAM MISMATCH $algo\n";
    }

    $sample = dirname(__FILE__) . '/sample.txt';
    $fileCtx = hash_init($algo);
    hash_update_file($fileCtx, $sample);
    if (hash_final($fileCtx) !== hash_file($algo, $sample)) {
        echo "UPDATE_FILE MISMATCH $algo\n";
    }
}

echo "OK\n";
?>
--EXPECT--
OK
