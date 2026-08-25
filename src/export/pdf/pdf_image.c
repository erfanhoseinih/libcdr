#include <string.h>

#include "pdf_internal.h"

void imglist_init(ImgResList *l)
{
    l->capacity = 8;
    l->items = malloc(sizeof(ImgRes) * l->capacity);
    l->count = 0;
}

void imglist_push(ImgResList *l, const char *name, int obj_id)
{
    if (l->count >= l->capacity)
    {
        l->capacity *= 2;
        l->items = realloc(l->items, sizeof(ImgRes) * l->capacity);
    }
    strncpy(l->items[l->count].name, name, sizeof(l->items[0].name) - 1);
    l->items[l->count].name[sizeof(l->items[0].name) - 1] = '\0';
    l->items[l->count].obj_id = obj_id;
    l->count++;
}

static unsigned char *strip_row_padding(const unsigned char *pixels,
                                        const unsigned char *alphas,
                                        int width, int height,
                                        CDR_Bitmap_Channel channel)
{
    int channels;

    switch (channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:  channels = 1; break;
    case CDR_BITMAP_CHANNEL_GRAYA: channels = 2; break;
    case CDR_BITMAP_CHANNEL_RGB:   channels = 3; break;
    case CDR_BITMAP_CHANNEL_RGBA:  channels = 4; break;
    default: return NULL;
    }

    int color_channels = (channel == CDR_BITMAP_CHANNEL_GRAY || channel == CDR_BITMAP_CHANNEL_GRAYA) ? 1 : 3;
    int src_stride = (width * color_channels + 3) & ~3;
    int alpha_stride = (alphas != NULL) ? ((width + 3) & ~3) : 0;
    int dst_stride = width * channels;

    unsigned char *dst = malloc((size_t)dst_stride * height);
    if (!dst)
        return NULL;

    for (int y = 0; y < height; y++)
    {
        const unsigned char *src_row = pixels + (size_t)y * src_stride;
        const unsigned char *alpha_row = alphas ? alphas + (size_t)y * alpha_stride : NULL;
        unsigned char *dst_row = dst + (size_t)y * dst_stride;

        for (int x = 0; x < width; x++)
        {
            switch (channel)
            {
            case CDR_BITMAP_CHANNEL_GRAY:
                dst_row[x] = src_row[x];
                break;

            case CDR_BITMAP_CHANNEL_GRAYA:
                dst_row[x * 2 + 0] = src_row[x];
                dst_row[x * 2 + 1] = alpha_row ? alpha_row[x] : 255;
                break;

            case CDR_BITMAP_CHANNEL_RGB:
            {
                const unsigned char *s = src_row + x * 3;
                dst_row[x * 3 + 0] = s[2];
                dst_row[x * 3 + 1] = s[1];
                dst_row[x * 3 + 2] = s[0];
                break;
            }

            case CDR_BITMAP_CHANNEL_RGBA:
            {
                const unsigned char *s = src_row + x * 3;
                dst_row[x * 4 + 0] = s[2];
                dst_row[x * 4 + 1] = s[1];
                dst_row[x * 4 + 2] = s[0];
                dst_row[x * 4 + 3] = alpha_row ? alpha_row[x] : 255;
                break;
            }

            default:
                free(dst);
                return NULL;
            }
        }
    }

    return dst;
}

static unsigned char *pdf_extract_rgb(const unsigned char *rgba, size_t pixels)
{
    unsigned char *rgb = malloc(pixels * 3);
    if (!rgb) return NULL;
    for (size_t i = 0; i < pixels; i++)
    {
        rgb[i * 3 + 0] = rgba[i * 4 + 0];
        rgb[i * 3 + 1] = rgba[i * 4 + 1];
        rgb[i * 3 + 2] = rgba[i * 4 + 2];
    }
    return rgb;
}

static unsigned char *pdf_extract_alpha(const unsigned char *rgba, size_t pixels)
{
    unsigned char *alpha = malloc(pixels);
    if (!alpha) return NULL;
    for (size_t i = 0; i < pixels; i++)
        alpha[i] = rgba[i * 4 + 3];
    return alpha;
}

static unsigned char *pdf_extract_gray(const unsigned char *graya, size_t pixels)
{
    unsigned char *gray = malloc(pixels);
    if (!gray) return NULL;
    for (size_t i = 0; i < pixels; i++)
        gray[i] = graya[i * 2];
    return gray;
}

static unsigned char *pdf_extract_gray_alpha(const unsigned char *graya, size_t pixels)
{
    unsigned char *alpha = malloc(pixels);
    if (!alpha) return NULL;
    for (size_t i = 0; i < pixels; i++)
        alpha[i] = graya[i * 2 + 1];
    return alpha;
}

static int pdf_write_smask(PDF_Writer *w, int width, int height, const unsigned char *alpha)
{
    char dict[256];

    snprintf(dict, sizeof(dict),
             "/Type /XObject /Subtype /Image /Width %d /Height %d "
             "/ColorSpace /DeviceGray /BitsPerComponent 8",
             width, height);

    return pdf_write_stream_obj(w, dict, alpha, (size_t)width * height);
}



void pdf_write_image(PDF_Writer *w, pdf_buf *content, CDR_Object *obj, ImgResList *images)
{
    CDR_Bitmap *bmp = &obj->data.bitmap;

    if (!bmp || !bmp->pixels)
        return;

    unsigned char *src = strip_row_padding(bmp->pixels, bmp->alphas, bmp->width, bmp->height, bmp->channel);
    if (!src)
        return;

    size_t pixel_count = (size_t)bmp->width * bmp->height;

    unsigned char *color = NULL;
    unsigned char *alpha = NULL;
    const char *colorspace = NULL;
    size_t color_size = 0;

    switch (bmp->channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        color = src;
        colorspace = "/DeviceGray";
        color_size = pixel_count;
        break;

    case CDR_BITMAP_CHANNEL_GRAYA:
        color = pdf_extract_gray(src, pixel_count);
        alpha = pdf_extract_gray_alpha(src, pixel_count);
        free(src);
        if (!color || !alpha) { free(color); free(alpha); return; }
        colorspace = "/DeviceGray";
        color_size = pixel_count;
        break;

    case CDR_BITMAP_CHANNEL_RGB:
        color = src;
        colorspace = "/DeviceRGB";
        color_size = pixel_count * 3;
        break;

    case CDR_BITMAP_CHANNEL_RGBA:
        color = pdf_extract_rgb(src, pixel_count);
        alpha = pdf_extract_alpha(src, pixel_count);
        free(src);
        if (!color || !alpha) { free(color); free(alpha); return; }
        colorspace = "/DeviceRGB";
        color_size = pixel_count * 3;
        break;

    default:
        free(src);
        return;
    }

    int smask_id = 0;
    if (alpha)
    {
        smask_id = pdf_write_smask(w, bmp->width, bmp->height, alpha);
        free(alpha);
    }

    char dict[512];
    if (smask_id)
    {
        snprintf(dict, sizeof(dict),
                 "/Type /XObject /Subtype /Image /Width %d /Height %d "
                 "/ColorSpace %s /BitsPerComponent 8 /SMask %d 0 R",
                 bmp->width, bmp->height, colorspace, smask_id);
    }
    else
    {
        snprintf(dict, sizeof(dict),
                 "/Type /XObject /Subtype /Image /Width %d /Height %d "
                 "/ColorSpace %s /BitsPerComponent 8",
                 bmp->width, bmp->height, colorspace);
    }

    int img_id = pdf_write_stream_obj(w, dict, color, color_size);
    free(color);

    char name[16];
    snprintf(name, sizeof(name), "Im%d", images->count);
    imglist_push(images, name, img_id);

    /* --- موقعیت + چرخش/skew --- */

    double oy = g_pdf_page_h;

    /* سایز محلی واقعی (قبل از چرخش) -- دقیقاً همون چیزی که نسخه‌ی SVG
       استفاده می‌کند. استفاده از obj->transform.w/h اشتباه بود چون آن‌ها
       اندازه‌ی باندینگ‌باکس بعد از چرخش‌اند، نه اندازه‌ی محلی تصویر. */
    double iw, ih;
    iw = obj->data.bitmap.display_width/10000;
    ih = -obj->data.bitmap.display_height/10000;
 

    double half_w = iw / 2.0;
    double half_h = ih / 2.0;

    /* همون ماتریس چرخش/skew که نسخه‌ی SVG استفاده می‌کند */
    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double c = obj->transform.m[2];
    double d = obj->transform.m[3];

    /*
     * محور Y در PDF برخلاف SVG رو به بالاست، بنابراین ماتریس چرخش
     * باید نسبت به محور X آینه (conjugate) شود: a و d همان می‌مانند،
     * b و c علامتشان عوض می‌شود. برای حالت بدون چرخش (a=1,d=1,b=c=0)
     * این دقیقاً به فرمول‌های قبلی (بدون چرخش) کاهش پیدا می‌کند.
     */
    double A = a * iw * PT_PER_MM;
    double B = -b * iw * PT_PER_MM;
    double C = -c * ih * PT_PER_MM;
    double D = d * ih * PT_PER_MM;

    /* گوشه‌ی پایین-چپ باکس (پیش از عبور از PX/PY) */
    double ex = svg_unit(obj->transform.x) - a * half_w + c * half_h;
    double ey = oy - svg_unit(obj->transform.y) - b * half_w + d * half_h;

    buf_appendf(content, "q %.6f %.6f %.6f %.6f %.6f %.6f cm /%s Do Q\n",
                A, B, C, D, PX(ex), PY(ey), name);
}


 