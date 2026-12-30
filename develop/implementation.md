# Where Perl and C meet

[QRCode.pm](../lib/Perl/Standalone/QRCode.pm) loads the encoder and decoder
independently. A generator can omit the decoder and its image libraries.
Each call takes one or two byte strings and returns one byte string.
Keep text encoding outside this interface. In particular, a zero-length
result is a successful scan of an empty payload. Only `SIZE_MAX` maps to
`undef` on failure.

| C entry point | First input | Second input | Output |
| --- | --- | --- | --- |
| `qr_encode` | One byte, 0 through 3 for L/M/Q/H | Payload bytes | One byte for side length, then packed modules |
| `qr_decode` | PNG or JPEG bytes | — | First readable payload |
| `qr_decode_gray` | `pack('NN', $width, $height)` | One byte per pixel, black 0 to white 255, no padding | First readable payload |

## Why render in Perl?

The largest symbol (version 40) fits in 3,918 bytes including the side
length (`1 + ceil(177 * 177 / 8)`). A scaled PNG can exceed the 16,401-byte
output buffer in Perl::Standalone::Native v0.2.0. Returning the module grid
keeps that bound independent of rendering scale and lets all renderers
share one encoding.

[qrcodegen](../native/encoder.c) writes the modules continuously in row
order, low bit first, with 1 for black. Use `unpack 'b*'` or `vec` with bit
index `$y * $size + $x`. PNG and PBM both need high bits first and a fresh
byte boundary per row. Only PNG needs the bits inverted and a filter byte
at the beginning of each row. [render.t](../t/render.t) checks the pixels
against a small asymmetric pattern.

## Diagnosing missed scans

- Try the same pixels with `decode_gray` to isolate image conversion from
  QR detection. [decoder.c](../native/decoder.c) composites transparency
  onto white. The independent [fixtures](../t/data/README.md) include
  transparent black backgrounds. The entire image turns black if alpha is
  discarded.
- Keep `QUIRC_MAX_REGIONS=1024` consistent across all quirc translation
  units. At the upstream default of 254, all four maximum-payload scans in
  [roundtrip.t](../t/roundtrip.t) failed on macOS arm64 with the v0.0.1
  sources. Repeated characters can hide this problem. The larger limit
  costs a separate 16-bit region map alongside the 8-bit grayscale image.
- When changing limits, check both sides of the bridge. The 32 MiB input
  limit is enforced by `decode_file` while reading and by `qr_decode` for
  in-memory data. The decoder checks 8,192 pixels per axis and 16 million
  pixels overall. Its 128 MiB guard applies to each stb allocation, not to
  total memory use. The renderer's 4,000-pixel square fits the pixel limit.

## Testing a change to platform support

Run the suite in taint mode to exercise the unsupported ABI path without
another machine. Perl ignores `PERL5LIB` here, so pass both paths explicitly.

```sh
prove -lr --exec 'perl -T -Ilib -Ilocal/lib/perl5' t
```

Expect `decode.t` and `roundtrip.t` to skip with a taint-mode message.
On a supported host, removing an image must still fail the relevant tests.
Keep the skip decision in [QRCodeTest.pm](../t/lib/QRCodeTest.pm) separate
from loading the images so a packaging error cannot look like a skip.
