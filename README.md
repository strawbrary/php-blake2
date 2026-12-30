PHP BLAKE2 Extension
============================

[![CI](https://github.com/strawbrary/php-blake2/actions/workflows/ci.yml/badge.svg)](https://github.com/strawbrary/php-blake2/actions/workflows/ci.yml)

BLAKE2 is an improved version of BLAKE, one the finalists in the NIST SHA-3 competition. Like BLAKE or SHA-3, BLAKE2 offers the highest security, yet is fast as MD5 on 64-bit platforms and requires at least 33% less RAM than SHA-2 or SHA-3 on low-end systems. This implementation uses the BLAKE2b variant of the algorithm which is optimized for 64-bit systems, as well as BLAKE2s for 32-bit platforms. The algorithm was designed by Jean-Philippe Aumasson, Samuel Neves, Zooko Wilcox-O'Hearn, and Christian Winnerlein.

> **Note:** PHP 7.2 and newer include native BLAKE2b support via `ext/sodium` (`sodium_crypto_generichash*()`). This extension remains useful when you need PHP `ext/hash` integration (`hash()`, `hash_file()`, `hash_init()`, `hash_hmac()`, `hash_pbkdf2()`, `hash_hkdf()`), BLAKE2s (`blake2s()`), arbitrary 1–64 byte digest or key lengths, single-call `blake2b_file()`/`blake2_file()`/`b2sum()`, PHP < 7.2, or compatibility with existing `blake2*()` code.

Installation
------------

### Linux / macOS
Clone the repository and compile it:
```sh
git clone https://github.com/strawbrary/php-blake2.git
cd php-blake2
phpize
./configure --enable-blake2
make
make test # optional
make install # use sudo make install if installing into a system PHP directory
```

Enable the extension by adding the following line to your `php.ini` file:

```ini
extension=blake2.so
```

You may need to restart your web server / PHP-FPM to load the extension. You can verify it is loaded by running `php -m` (look for `BLAKE2`).

### Windows

#### Prebuilt DLLs
Tagged releases attach prebuilt `php_blake2.dll` archives for PHP 8.1–8.5 (`x64`/`x86`, `ts`/`nts`) on the [GitHub Releases](https://github.com/strawbrary/php-blake2/releases) page. Download the archive that matches your PHP installation's **PHP major.minor version**, **thread safety** (`ts` vs `nts`), **Visual C++ toolset** (`vs16` / `vs17`), and **architecture** (`x64` vs `x86`), copy `php_blake2.dll` into PHP's `ext\` directory, and enable it in `php.ini`.

#### Building from Source (PHP SDK)
1. Check your installed PHP build parameters with `php -i` and note:
   * **PHP Version** (e.g., `8.3`)
   * **Architecture** (`x64` or `x86`)
   * **Thread Safety** (`enabled` = `ts`, `disabled` = `nts`)
   * **Compiler** (e.g., `Visual C++ 2019` = `vs16` for PHP 8.0–8.3, `Visual C++ 2022` = `vs17` for PHP 8.4–8.5, `Visual C++ 2026` = `vs18` for PHP 8.6+)
1. Install **Visual Studio** (or **Build Tools for Visual Studio**) with the **Desktop development with C++** workload matching your PHP compiler toolset.
1. Download [php-sdk-binary-tools](https://github.com/php/php-sdk-binary-tools) and the matching **PHP Development Pack** (`php-devel-pack-<version>[-nts]-Win32-<vs16|vs17|vs18>-<x64|x86>.zip`, omitting `-nts` for Thread Safe builds) from [windows.php.net/download](https://windows.php.net/download/).
1. Open the PHP SDK shell matching your compiler and architecture (for example `phpsdk-vs16-x64.bat` or `phpsdk-vs17-x64.bat`), add the extracted `php-devel-pack` directory (and your PHP binary directory) to `PATH`, and run (replace `C:\path\to\php` with your PHP installation directory; `--with-prefix` may be omitted only if PHP is installed in `C:\php`):

```bat
git clone https://github.com/strawbrary/php-blake2.git
cd php-blake2
phpize
configure --enable-blake2 --with-prefix=C:\path\to\php
nmake
set NO_INTERACTION=1
nmake test TESTS=tests
```

1. Copy the compiled `php_blake2.dll` (from `x64\Release_TS\` for x64 TS, `x64\Release\` for x64 NTS, or `Release_TS\` / `Release\` for x86) into your PHP `ext\` directory.
1. In your `php.ini`, ensure `extension_dir = "ext"` is uncommented and enable the extension:

```ini
extension_dir = "ext"

; PHP 7.2+
extension=blake2

; PHP 7.1 and earlier
; extension=php_blake2.dll
```

Restart your web server / PHP FastCGI service and verify with `php -m` (look for `BLAKE2`).


Usage
----
```php
string|false blake2b ( string $str [, int $outputSize = 64, string $key = "", bool $rawOutput = false ] )
```

* `$str`: The string to hash
* `$outputSize`: The length of the output hash in bytes (between `1` and `64`; defaults to `64`)
* `$key`: Turns the output into a keyed hash using the specified key (up to `64` bytes; empty string for unkeyed)
* `$rawOutput`: If set to `true`, then the hash is returned in raw binary format
* Return value: A hex (or raw binary) string containing the BLAKE2b hash of the input string, or `false` (with an `E_WARNING`) on invalid lengths or hashing errors

```php
string|false blake2 ( string $str [, int $outputSize = 64, string $key = "", bool $rawOutput = false ] )
```

is a backward-compatible alias to `blake2b`


```php
string|false blake2s ( string $str [, int $outputSize = 32, string $key = "", bool $rawOutput = false ] )
```

* `$str`: The string to hash
* `$outputSize`: The length of the output hash in bytes (between `1` and `32`; defaults to `32`)
* `$key`: Turns the output into a keyed hash using the specified key (up to `32` bytes; empty string for unkeyed)
* `$rawOutput`: If set to `true`, then the hash is returned in raw binary format
* Return value: A hex (or raw binary) string containing the BLAKE2s hash of the input string, or `false` (with an `E_WARNING`) on invalid lengths or hashing errors

```php
string|false blake2b_file ( string $filename [, bool $rawOutput = false ] )
```

* `$filename`: The filename of the file to hash
* `$rawOutput`: If set to `true`, then the hash is returned in raw binary format
* Return value: A hex (or raw binary) string containing the BLAKE2b hash of the input file, or `false` on read or hashing errors

```php
string|false blake2_file ( string $filename [, bool $rawOutput = false ] )
string|false b2sum ( string $filename [, bool $rawOutput = false ] )
```

are aliases to `blake2b_file`


### PHP `ext/hash` Integration (PHP 7.4+)

On PHP 7.4 and newer, loading this extension registers unkeyed BLAKE2b and BLAKE2s algorithms with PHP's standard `ext/hash` framework (`hash_algos()`, `hash_hmac_algos()`, `hash()`, `hash_file()`, `hash_init()`, `hash_update()`, `hash_update_stream()`, `hash_update_file()`, `hash_copy()`, `hash_final()`, `hash_hmac()`, `hash_pbkdf2()`, and `hash_hkdf()`):

* `blake2b` / `blake2b-512` (64-byte digest, 128-byte block)
* `blake2b-384` (48-byte digest, 128-byte block)
* `blake2b-256` (32-byte digest, 128-byte block)
* `blake2s` / `blake2s-256` (32-byte digest, 64-byte block)
* `blake2s-224` (28-byte digest, 64-byte block)
* `blake2s-160` (20-byte digest, 64-byte block)
* `blake2s-128` (16-byte digest, 64-byte block)

> **Note on keyed hashing:** `ext/hash` algorithms use unkeyed BLAKE2 (`key = ""`). Calling `hash_hmac('blake2b', $data, $key)` computes standard RFC 2104 HMAC-BLAKE2b, which differs from BLAKE2's native keyed mode `blake2b($data, 64, $key)`.


Examples
--------
```php
echo blake2b('');
```

786a02f742015903c6c6fd852552d272912f4740e15847618a86e217f71f5419d25e1031afee585313896444934eb04b903a685b1448b755d56f701afe9be2ce

```php
echo blake2b('Hello world', 20);
```

5ad31b81fc4dde5554e36af1e884d83ff5b24eb0

```php
echo blake2b('Hello world', 20, 'foobar');
```

5b4bbc84b59ab5d9146089b143fd52f38638dcac


```php
echo blake2s('');
```

Outputs : 69217a3079908094e11121d042354a7c1f55b6482ca1a51e1b250dfd1ed0eef9

```php
echo b2sum('tests/sample.txt');
```

Outputs : a61b779ff667fbcc4775cbb02cd0763b9b5312fe6359a44a003f582ce6897c81a38a876122ce91dfec547d582fe269f6ea9bd291b60bccf95006dac10a4316f2

```php
echo hash('blake2b-256', 'Hello world');
echo hash_file('blake2b', 'tests/sample.txt');

$ctx = hash_init('blake2s');
hash_update($ctx, 'Hello ');
hash_update($ctx, 'world');
echo hash_final($ctx);
```

More Info
---------
https://blake2.net/
