// #define STB_IMAGE_WRITE_IMPLEMENTATION
// #include "stb.h"


#ifndef CDR_PNG_WRITE_H
#define CDR_PNG_WRITE_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* دقیقاً هم‌شکل stbi_write_func: هر بار که libpng یه تکه بایت آماده کرد صداش می‌زنه */
typedef void (*CDR_PNG_Write_Func)(void *context, const void *data, size_t size);

/*
 * width/height    : ابعاد تصویر
 * channels        : 1=GRAY, 2=GRAY+ALPHA, 3=RGB, 4=RGBA
 * pixels           : بافر پیکسل، row-major، بدون padding اضافه بین ردیف‌ها مگر با stride مشخص بشه
 * stride_bytes     : تعداد بایت هر ردیف (معمولاً width * channels)
 *
 * برمی‌گردونه true در صورت موفقیت.
 */
bool cdr_png_write_to_func(CDR_PNG_Write_Func func, void *context,
                            int width, int height, int channels,
                            const unsigned char *pixels, int stride_bytes);

#ifdef __cplusplus
}
#endif

#endif /* CDR_PNG_WRITE_H */