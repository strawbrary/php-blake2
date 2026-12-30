--TEST--
Verify blake2 extension arginfo and reflection metadata
--SKIPIF--
<?php if (!extension_loaded("blake2")) print "skip"; ?>
--FILE--
<?php
$specs = array(
    'blake2' => array(
        'params' => array('str', 'outputSize', 'key', 'rawOutput'),
        'types' => array('string', 'int', 'string', 'bool'),
        'defaults' => array(1 => 64, 2 => '', 3 => false),
    ),
    'blake2b' => array(
        'params' => array('str', 'outputSize', 'key', 'rawOutput'),
        'types' => array('string', 'int', 'string', 'bool'),
        'defaults' => array(1 => 64, 2 => '', 3 => false),
    ),
    'blake2s' => array(
        'params' => array('str', 'outputSize', 'key', 'rawOutput'),
        'types' => array('string', 'int', 'string', 'bool'),
        'defaults' => array(1 => 32, 2 => '', 3 => false),
    ),
    'blake2b_file' => array(
        'params' => array('filename', 'rawOutput'),
        'types' => array('string', 'bool'),
        'defaults' => array(1 => false),
    ),
    'blake2_file' => array(
        'params' => array('filename', 'rawOutput'),
        'types' => array('string', 'bool'),
        'defaults' => array(1 => false),
    ),
    'b2sum' => array(
        'params' => array('filename', 'rawOutput'),
        'types' => array('string', 'bool'),
        'defaults' => array(1 => false),
    ),
);

foreach ($specs as $fn => $spec) {
    $rf = new ReflectionFunction($fn);
    $expectedCount = count($spec['params']);
    if ($rf->getNumberOfParameters() !== $expectedCount || $rf->getNumberOfRequiredParameters() !== 1) {
        echo "BAD PARAM COUNT FOR $fn\n";
    }

    $params = $rf->getParameters();
    $names = array();
    foreach ($params as $idx => $p) {
        $names[] = $p->getName();
        if (($idx === 0 && $p->isOptional()) || ($idx > 0 && !$p->isOptional())) {
            echo "BAD OPTIONAL FLAG FOR $fn AT $idx\n";
        }
    }
    echo $fn . ':' . implode(',', $names) . "\n";

    if (PHP_VERSION_ID >= 80000) {
        $retType = $rf->getReturnType();
        $retNames = array();
        if ($retType instanceof ReflectionUnionType) {
            foreach ($retType->getTypes() as $t) {
                $retNames[] = $t->getName();
            }
        }
        sort($retNames);
        if ($retNames !== array('false', 'string')) {
            echo "BAD RETURN TYPE FOR $fn: " . implode('|', $retNames) . "\n";
        }

        foreach ($spec['types'] as $idx => $expectedType) {
            $paramType = $params[$idx]->getType();
            if (!($paramType instanceof ReflectionNamedType)
                || $paramType->getName() !== $expectedType
                || $paramType->allowsNull()) {
                echo "BAD PARAM TYPE FOR $fn AT $idx\n";
            }
        }

        foreach ($spec['defaults'] as $idx => $expectedDefault) {
            if (!$params[$idx]->isDefaultValueAvailable() || $params[$idx]->getDefaultValue() !== $expectedDefault) {
                echo "BAD PARAM DEFAULT FOR $fn AT $idx\n";
            }
        }
    }
}

if (PHP_VERSION_ID >= 80000) {
    $sample = dirname(__FILE__) . '/sample.txt';
    if (bin2hex(eval('return blake2("Hello world", rawOutput: true);')) !== blake2('Hello world')) {
        echo "BAD NAMED ARG blake2\n";
    }
    if (bin2hex(eval('return blake2b("Hello world", rawOutput: true);')) !== blake2b('Hello world')) {
        echo "BAD NAMED ARG blake2b\n";
    }
    if (bin2hex(eval('return blake2s("Hello world", rawOutput: true);')) !== blake2s('Hello world')) {
        echo "BAD NAMED ARG blake2s\n";
    }
    if (bin2hex(eval('return blake2b_file($sample, rawOutput: true);')) !== blake2b_file($sample)) {
        echo "BAD NAMED ARG blake2b_file\n";
    }
    if (bin2hex(eval('return blake2_file($sample, rawOutput: true);')) !== blake2_file($sample)) {
        echo "BAD NAMED ARG blake2_file\n";
    }
    if (bin2hex(eval('return b2sum($sample, rawOutput: true);')) !== b2sum($sample)) {
        echo "BAD NAMED ARG b2sum\n";
    }
}
echo "OK\n";
?>
--EXPECT--
blake2:str,outputSize,key,rawOutput
blake2b:str,outputSize,key,rawOutput
blake2s:str,outputSize,key,rawOutput
blake2b_file:filename,rawOutput
blake2_file:filename,rawOutput
b2sum:filename,rawOutput
OK
