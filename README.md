# Perl::Standalone::QRCode

Generate QR codes as PNG, SVG, PBM or Unicode text. Read them from PNG,
JPEG or raw grayscale pixels. No compiler, external image library or
command-line tool is needed at install time or runtime.

Supports Perl 5.24+ on Linux x86-64 and arm64 (glibc or musl) and macOS
arm64. The prebuilt encoder and decoder load separately through
[Perl::Standalone::Native](https://github.com/skaji/perl-standalone-native).

## Write a PNG and read it back

```perl
use v5.24;
use Perl::Standalone::QRCode;

my $qr = Perl::Standalone::QRCode->new('https://github.com/skaji', ecc => 'M');
my $png = $qr->png(scale => 8, margin => 4);

open my $fh, '>:raw', 'qr.png' or die $!;
print {$fh} $png;
close $fh or die $!;

my $data = Perl::Standalone::QRCode->decode($png);
say $data if defined $data;
```

Use byte strings for payloads and images. For text, use
`Encode::encode('UTF-8', $text)` before encoding the symbol and
`Encode::decode('UTF-8', $data)` after scanning it. A scan returns the
first readable payload, including an empty string, or `undef` on failure.

## Other formats

```perl
my $svg = $qr->svg;
my $pbm = $qr->pbm(scale => 1);

binmode STDOUT, ':encoding(UTF-8)';
print $qr->terminal(invert => 1);  # Dark background

my $photo = Perl::Standalone::QRCode->decode_file('photo.jpg');
my $scan  = Perl::Standalone::QRCode->decode_gray(
    $pixels, width => 640, height => 480,
);
```

See the [module documentation](lib/Perl/Standalone/QRCode.pm) for
error correction levels, size limits and the packed bitmap layout.

## Try the example from a checkout

```sh
cpm install -L local
export PERL5LIB="$PWD/local/lib/perl5"
prove -lr t
perl -Ilib eg/qr.pl png 'https://github.com/skaji' > qr.png
perl -Ilib eg/qr.pl read qr.png
perl -Ilib eg/qr.pl terminal 'hello'
```

For a single-file application, include only the target modules you use.
For example, a Linux x86-64 generator needs `QRCode.pm`,
`QRCode/Encoder/linux_amd64.pm`, `Native.pm`, `Native/Memfd.pm` and
`Native/Bridge/linux_amd64.pm` under `Perl/Standalone/`.
Add `QRCode/Decoder/linux_amd64.pm` for reading. Preserve the notices in
the image modules when fatpacking.

## Development

See [rebuilding the native images](develop/README.md). The encoder uses
[qrcodegen](https://github.com/nayuki/QR-Code-generator) and the decoder
uses [quirc](https://github.com/dlbeer/quirc) and
[stb_image](https://github.com/nothings/stb).

## License

The Perl library is available under the same terms as Perl itself.
The embedded libraries retain their own licenses and notices.
