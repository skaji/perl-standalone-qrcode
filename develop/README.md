# Rebuilding the native images

Run the following commands from the checkout root. End users install the
prebuilt modules and do not need a compiler or the sources under `native/`.

Use Apple Clang on macOS arm64 and GCC with GNU binutils on Linux. Each build
writes an encoder and a decoder to `native-build/`. For a Linux cross-build,
install the corresponding GCC cross toolchain and target libc headers.

```sh
# On macOS
perl develop/build-native.pl arm64

# On Linux
perl develop/build-native.pl arm64
perl develop/build-native.pl amd64
```

For example, Debian's `gcc-x86-64-linux-gnu` and `libc6-dev-amd64-cross`
provide the amd64 toolchain on arm64. No Perl development headers are used.

Collect the files in one `native-build/` directory. With
Perl::Standalone::Native v0.2.0 installed, package the images, run the tests
on each platform, and review the changes under `lib/`.

```sh
perl develop/embed-native.pl darwin_arm64 linux_arm64 linux_amd64
prove -lr t
```

To update one platform, pass only its name. The script adds the license
notices to each generated module. Keep them when fatpacking.

The encoder exports `qr_encode` and imports no functions. The decoder exports
`qr_decode` and `qr_decode_gray`. It uses the process allocator through
`malloc`, `calloc`, `realloc`, and `free`. The build checks both symbol lists.
Linux images must have no shared library or symbol version requirements, so
one image per CPU can run with glibc and musl. macOS bundles use libSystem.

The upstream versions and licenses are recorded under
[qrcodegen](../native/qrcodegen/), [quirc](../native/quirc/) and
[stb](../native/stb/). When updating quirc, review the math calls in
`identify.c` against [the builtin mappings](../native/builtins.h).

## What to check before shipping

- Run `prove -lr t` before and after embedding. The first run exercises the
  committed images. The second exercises the new host images. A successful
  cross-build alone tells you nothing about loading the other CPU's image.
- The [release workflow](../.github/workflows/ci.yaml) archives the tagged
  tree. CI rebuilds are tests only. Commit the generated modules together
  with changes to the C sources or build flags. The CPAN archive excludes
  `native/`, `develop/` and `eg/`.
- For a new target, update both build scripts, the target list in
  [QRCodeTest.pm](../t/lib/QRCodeTest.pm), the README and POD. Check that
  `decode.t` and `roundtrip.t` actually run. Unsupported targets still run
  the module loading and rendering tests. The macOS CI job runs only on
  manual dispatch.

See [the implementation notes](implementation.md) for the byte layouts,
image limits and regression cases. The [example recipes](examples.md)
cover cross-building from a Mac and recreating the single-file demo.
