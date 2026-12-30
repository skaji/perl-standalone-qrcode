// Use CPU instructions for the math calls in qrcodegen and quirc.
#include <math.h>
#include <stdlib.h>
#define abs(x) __builtin_abs(x)
#define labs(x) __builtin_labs(x)
#define fabs(x) __builtin_fabs(x)
#define sqrt(x) __builtin_sqrt(x)
// Both calls in quirc's perspective map immediately cast the result to int.
#define rint(x) __builtin_lrint(x)
