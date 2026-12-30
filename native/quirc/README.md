# quirc

The files in `lib/` and the [ISC license](LICENSE) are copied unchanged from
[dlbeer/quirc at 92ebeb5](https://github.com/dlbeer/quirc/tree/92ebeb5430247769c13c7836e6855fd75b75c850).

Compile all translation units with `QUIRC_MAX_REGIONS=1024`. The upstream
default of 254 can miss dense version 40 symbols. This increases the internal
region map from one to two bytes per pixel.
