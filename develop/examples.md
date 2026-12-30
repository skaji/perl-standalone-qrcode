# Maintainer examples

Run these commands from the checkout root. The examples use a local install
of Perl::Standalone::Native and the images committed in this repository.

```sh
cpm install -L local --top-level-phase runtime,test
export PERL5LIB="$PWD/local/lib/perl5"
prove -lr t
```

## Build all three targets from an arm64 Mac

This example assumes a running Apple container named `dev-container`
with a `skaji` user, zsh, Perl, GCC and the Linux amd64 cross toolchain
listed in the [build instructions](README.md). Only the build inputs go
into the container. A fresh temporary directory keeps stale images out
of the result.

```sh
(
    set -eo pipefail
    perl develop/build-native.pl arm64
    run_linux() {
        container exec -i --user skaji --workdir /home/skaji --env USER=skaji \
            dev-container zsh -lc "$1"
    }
    COPYFILE_DISABLE=1 tar cf - native develop/build-native.pl |
        run_linux 'set -e
            work=$(mktemp -d)
            cd "$work" >/dev/null
            tar xf -
            perl develop/build-native.pl arm64 >&2
            perl develop/build-native.pl amd64 >&2
            tar cf - native-build' | tar xf -
    perl develop/embed-native.pl darwin_arm64 linux_arm64 linux_amd64
    prove -lr t
    git diff --stat -- lib
)
```

Check the Linux images under both glibc and musl. For example, to test the
same files under Alpine on Apple Silicon, run the following once as written
and once with `--arch amd64 --rosetta` in place of `--arch arm64`.

```sh
container run --rm --arch arm64 --volume "$PWD:/qr:ro" --workdir /qr \
    docker.io/library/alpine:3.23 sh -ec '
        apk add --no-cache perl perl-dev
        PERL5LIB=local/lib/perl5 prove -lr t
    '
```

## Recreate the terminal demo

Install `fatpack-simple` on the build host. Stage only the modules the
[example](../eg/qr.pl) uses. The CLI needs both images because it can
also read files. Keep `--no-strip` to preserve the license notices.

```sh
(
    set -e
    mkdir -p native-build
    stage=$(mktemp -d)
    dest="$stage/Perl/Standalone"
    src=local/lib/perl5/Perl/Standalone
    mkdir -p "$dest/Native/Bridge"
    cp "$src/Native.pm" lib/Perl/Standalone/QRCode.pm "$dest/"
    cp "$src/Native/Memfd.pm" "$dest/Native/"
    cp -R lib/Perl/Standalone/QRCode "$dest/"
    for target in darwin_arm64 linux_arm64 linux_amd64; do
        cp "$src/Native/Bridge/$target.pm" "$dest/Native/Bridge/"
    done
    fatpack-simple --no-strip -d "$stage" -o native-build/qr.pl eg/qr.pl
)
```

Run the script without the checkout or local dependencies on the Perl
search path. The last command reads the actual screenshot in the README
and should print `https://github.com/skaji`.

```sh
env -u PERL5LIB perl native-build/qr.pl terminal 'https://github.com/skaji'
env -u PERL5LIB perl native-build/qr.pl read eg/terminal.png
```
