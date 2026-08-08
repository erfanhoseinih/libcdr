#include "png_write.h"

#include <png.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int cdr_png_color_type_from_channels(int channels)
{
    switch (channels)
    {
    case 1: return PNG_COLOR_TYPE_GRAY;
    case 2: return PNG_COLOR_TYPE_GRAY_ALPHA;
    case 3: return PNG_COLOR_TYPE_RGB;
    case 4: return PNG_COLOR_TYPE_RGB_ALPHA;
    default: return -1;
    }
}

/* libpng این رو صدا می‌زنه هر بار که یه تکه بایت آماده‌ی نوشتن باشه.
 * ما فقط پاسش می‌دیم به callback خودِ کاربر (همون func/context که ورودی گرفتیم). */
static void cdr_png_write_data(png_structp png, png_bytep data, png_size_t length)
{
    CDR_PNG_Write_Func func = (CDR_PNG_Write_Func)png_get_io_ptr(png);
    /* context واقعی رو جدا نگه می‌داریم، پایین‌تر توضیح می‌دم */
    (void)func;
    (void)data;
    (void)length;
}

/* چون png_get_io_ptr فقط یه void* می‌ده، هر دو (func + context) رو تو یه struct می‌ذاریم */
typedef struct
{
    CDR_PNG_Write_Func func;
    void *context;
} CDR_PNG_IO_State;

static void cdr_png_write_callback(png_structp png, png_bytep data, png_size_t length)
{
    CDR_PNG_IO_State *state = (CDR_PNG_IO_State *)png_get_io_ptr(png);
    state->func(state->context, data, length);
}

static void cdr_png_flush_callback(png_structp png)
{
    (void)png; /* برای نوشتن تو حافظه نیازی به flush نیست */
}

bool cdr_png_write_to_func(CDR_PNG_Write_Func func, void *context,
                            int width, int height, int channels,
                            const unsigned char *pixels, int stride_bytes)
{
    if (!func || !pixels || width <= 0 || height <= 0)
        return false;


    // printf("width %d height %d channels %d stride_bytes %d\n",width,   height,   channels,stride_bytes);

    int color_type = cdr_png_color_type_from_channels(channels);
    if (color_type < 0)
        return false;

    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png)
        return false;

    png_infop info = png_create_info_struct(png);
    if (!info)
    {
        png_destroy_write_struct(&png, NULL);
        return false;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        png_destroy_write_struct(&png, &info);
        return false;
    }

    CDR_PNG_IO_State state = { func, context };
    png_set_write_fn(png, &state, cdr_png_write_callback, cdr_png_flush_callback);

    png_set_IHDR(png, info, (png_uint_32)width, (png_uint_32)height,
                 8, color_type,
                 PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);

    png_write_info(png, info);

    for (int y = 0; y < height; y++)
    {
        png_write_row(png, (png_bytep)(pixels + (size_t)y * stride_bytes));
    }

    png_write_end(png, NULL);
    png_destroy_write_struct(&png, &info);

    return true;
}