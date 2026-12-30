The fixtures use one independently encoded QR symbol. They have no runtime
dependencies beyond the module under test.

- `modules.txt` is the matrix from
  [go-qrcode](https://github.com/skip2/go-qrcode/tree/da1b6568686e)
  (`qrcode.New("perl\x00QR\xff", qrcode.Medium)`, then `Bitmap()`), with
  the four-module quiet zone removed. A `#` denotes a dark module.
- The images use four pixels per module and a four-module white or
  transparent border. Go 1.27.5's image/png and image/jpeg encoded them.
- `palette.png` and `rgba.png` use opaque black and transparent black.
  Discarding alpha would turn either image entirely black.
- `rotated.jpg` uses grayscale, rotated 90 degrees clockwise at quality 75.
- `blank.png` is an all-black grayscale image of the same size.
