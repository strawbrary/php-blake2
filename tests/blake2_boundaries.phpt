--TEST--
Verify BLAKE2b and BLAKE2s digests across block boundaries, output lengths, keys, and raw output
--SKIPIF--
<?php if (!extension_loaded("blake2")) print "skip"; ?>
--FILE--
<?php
function make_pattern($len) {
    $out = '';
    for ($i = 0; $i < $len; $i++) {
        $out .= chr(($i * 31 + 17) & 0xFF);
    }
    return $out;
}

$b2b_expected = array(
    0     => '786a02f742015903c6c6fd852552d272912f4740e15847618a86e217f71f5419d25e1031afee585313896444934eb04b903a685b1448b755d56f701afe9be2ce',
    1     => '371e1f84c616b97ec5ba9277066c666ce4e8f82a6f8a0b7d4ad931f359c54e7f8856c28e044620e66886106e4734bb097130c7fbb4246fe4f0578a899c1ec3e6',
    63    => '191c9c1fdceda6f85e8c560189fe4df0bda3f797e7b31b62af6af200047f600b70826605fc8ca98d76f6cb378aeaa1f4267d677753ed33c52a155874fa0af892',
    64    => '0eeab62df93341eda05b5aba9a9a6a08e6fff803e95dbe7e98c9ecf0571b5741626915c9c4d755d2ad6eb1388d6d6dce7921c7900b0be27e8ba67a40ecb30e2f',
    65    => 'd831eda693d5b4db7cc5fd4e4583c6482249c4b038ab487e7db699321adda48d5313ffb9c8726c8931aba648e2f8f1987c12fb2916116fee32b5612cfd48e1f8',
    127   => '329aaa6396f98d5c8289afcbed7e57e2a80ff0fcfd7f4e9429071e59abe77db01b796e86feaa8df4c34e68768aead977fb2ac876d2dd0d719a1cf7cd365899c5',
    128   => '0cbcad6c97e56aeb69df9e3e3969345598d4f098f14d9cfff65f8edd802ba834f1e7947af8601d699d2b1c94f8185c39477c578f20eff2d0a1eecede03e747dd',
    129   => '095a960e1e94b533ddad6a1b948fb88ab833d6736f92b4ad228cd754060e58950aadc9d088eddd4b71c2c085164be6f58774fcfc64fa7a08030febfac11a897b',
    255   => '3f5c7350f7ef15c6509c63e12d00863b75a8eb2605dc2e76f5be00c7099968770ab49689f2df7a378aa9c2746b1f3cde0256663aa3f5c3a42164eb8908cb28e7',
    256   => '51b7f652502279104116504f06f7e4bf37ed7d7d0ee1eb88fd094127971730b585253ee31ee63bc48d1cad8878f148a89f7121b9b19b6da982af6b088b3b80e5',
    1024  => '92ee36537ce379c1e7b02fe408002c777406f8e2ef378bf1378c9540b76fdc4f0f06f132bba632483910bc990cf0e14fec1196026f865e97d2800c90c518cb58',
    16384 => 'e43ea779389c4a5940d4e451815691b7f701f0dba35a7c12aa377596b5cca26aee3c577772c5b6f104436fa6ec7161e3bae3cd27004ef7b2045a54de52d4bbbe',
);

$b2s_expected = array(
    0     => '69217a3079908094e11121d042354a7c1f55b6482ca1a51e1b250dfd1ed0eef9',
    1     => '68d03b44c2912ec1aa170e548089a84dcc8687db6f5d484643d0b7e7d60f18af',
    63    => '10ab22bb90c6366837c1dcbdc9d6dad357f9135b5de8f40ed943f740568fbc0d',
    64    => '2ae8217968b639c1ea035fae9754c1266979564070bf14616b8d5201ae63b9ef',
    65    => 'aceacd84e98a1556b648aedfd9398b866995d2ba120c808f8b2a4fbbb3931a0b',
    127   => 'fda413ade6e619b48742b49b0e4ae7cb2ec2f6332b796ca435b73eacfb19506f',
    128   => 'aa46cee643803abe113f90544729e33109d7863f8b78761dd1065a257a4a296a',
    129   => '7bfac1c177d6fae540fcc71d67179a713fd1f9d8239fa2088d976f9f1a828942',
    255   => '2917a7e5396482f32dfb099d912f277f326d316e487ff3f37e0d11c221022d3f',
    256   => 'fafaf7cda0424cdc7ff5117ce98fa5ee82bfd4ceebfbd838241ae290c602d94c',
    1024  => '4d7f86002b83e20e7a0317ce95894d4ef615f197ee1d0491a9f6f62ba987aa99',
    16384 => 'cf25bcc6782abcd5f3407a2c59554cde6192c0a30ee64c83660eca1e34602306',
);

foreach ($b2b_expected as $len => $exp) {
    $data = make_pattern($len);
    $hex = blake2b($data);
    $alias = blake2($data);
    $raw = blake2b($data, 64, '', true);
    if ($hex !== $exp || $alias !== $exp || bin2hex($raw) !== $exp) {
        echo "FAIL b2b len=$len\n";
    }
    if (PHP_VERSION_ID >= 70400 && hash('blake2b', $data) !== $exp) {
        echo "FAIL ext/hash b2b len=$len\n";
    }
}

foreach ($b2s_expected as $len => $exp) {
    $data = make_pattern($len);
    $hex = blake2s($data);
    $raw = blake2s($data, 32, '', true);
    if ($hex !== $exp || bin2hex($raw) !== $exp) {
        echo "FAIL b2s len=$len\n";
    }
    if (PHP_VERSION_ID >= 70400 && hash('blake2s', $data) !== $exp) {
        echo "FAIL ext/hash b2s len=$len\n";
    }
}

$p257 = make_pattern(257);

$b2b_outlens = array(
    1  => 'f1',
    16 => '5cd8547d412cad115c74ba03d7ed2221',
    20 => '3dbc593f22ec8375536f671e3a8accfc0fc79c85',
    32 => '9128a885c5e9c93e047630189f270239d2cf485d5d046e64f652987ce848611c',
    48 => '04158b6272e566f4a4865c14a417ecb50950d5a8d457fc8ba55caaa2527471076c8c64a4f2f7b36159ffc4fb993bcfd3',
    64 => '9229ad35beb858ef6314519bc3f2280479b3818c945f5a3ab94fdb53dd26d3c5b5a8541ad852f573d2894fa79f98992c475a15e2354b6e2da09da8a7301ae459',
);
foreach ($b2b_outlens as $outlen => $exp) {
    $hex = blake2b($p257, $outlen);
    $raw = blake2b($p257, $outlen, '', true);
    if ($hex !== $exp || strlen($raw) !== $outlen || bin2hex($raw) !== $exp) {
        echo "FAIL b2b outlen=$outlen\n";
    }
}

$b2s_outlens = array(
    1  => '94',
    16 => '9da29a50671946b6227e267141d9172e',
    20 => 'ecd580b1030dff3c41582c24488151dc4ccd1c16',
    28 => '116a8522425854ca50550092f170f3717665ce244eaaf7602ecac619',
    32 => '9938a8882892d4e6461e79e258941ba1c8da412b1b6fe279d6af49baa6048f65',
);
foreach ($b2s_outlens as $outlen => $exp) {
    $hex = blake2s($p257, $outlen);
    $raw = blake2s($p257, $outlen, '', true);
    if ($hex !== $exp || strlen($raw) !== $outlen || bin2hex($raw) !== $exp) {
        echo "FAIL b2s outlen=$outlen\n";
    }
}

$b2b_keys = array(
    1  => '117b6a1810020f4b5901616e1ba34ce8b851186aa4ee7a7ab8f8eca81e5cfe43aa79cfabfb2aff64357d454a4f21b73f400c53657cab299e9675386ed43c6262',
    32 => '9532f473fac9585269c143f23d9f7485468a3110da802f628d83a4151266c072a922be489710c70ca1aac17192c0be41c29c22fe8ef71822b834ad708c0d6459',
    64 => '1622a4af32f858b70641debc50c4ea4b83df2b6f29bc3dd330c1aa6e0d5b222367ac02af1133709cf1c5644b107c7839cd635a9326dc1ea1212da312a9b7d2d9',
);
foreach ($b2b_keys as $klen => $exp) {
    $k = make_pattern($klen);
    $hex = blake2b($p257, 64, $k);
    $raw = blake2b($p257, 64, $k, true);
    if ($hex !== $exp || bin2hex($raw) !== $exp) {
        echo "FAIL b2b keylen=$klen\n";
    }
}

$b2s_keys = array(
    1  => 'a6b6920c5a04f6e0de4f694f5f6e2f798c90a418b82a8c8b5f3e7735861389d0',
    16 => 'cc51b27e904dfec3d7cf38348705116f0dd233331d22abbc566a748c171750b5',
    32 => '689518f345fd9b70c1b3034990e6818c41fd6420ce71188d2768b8784f77a625',
);
foreach ($b2s_keys as $klen => $exp) {
    $k = make_pattern($klen);
    $hex = blake2s($p257, 32, $k);
    $raw = blake2s($p257, 32, $k, true);
    if ($hex !== $exp || bin2hex($raw) !== $exp) {
        echo "FAIL b2s keylen=$klen\n";
    }
}

echo "OK\n";
?>
--EXPECT--
OK
