# app_math

`app_math_sin()`: a single-precision sine for per-pixel and per-sample work. Do not
call `sinf()` there: on the ESP32-S31 it takes about 2920 cycles.
