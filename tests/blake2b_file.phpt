--TEST--
Verify blake2b_file output and alias parity with blake2_file and b2sum
--SKIPIF--
<?php if (!extension_loaded("blake2")) print "skip"; ?>
--FILE--
<?php
$digest = blake2b_file('tests/sample.txt');
if ($digest !== blake2_file('tests/sample.txt') || $digest !== b2sum('tests/sample.txt')) {
    echo "ALIAS MISMATCH\n";
}
echo $digest . PHP_EOL;
?>
--EXPECT--
a61b779ff667fbcc4775cbb02cd0763b9b5312fe6359a44a003f582ce6897c81a38a876122ce91dfec547d582fe269f6ea9bd291b60bccf95006dac10a4316f2
