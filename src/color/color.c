#include <string.h>
#include <stdio.h>
#include <strings.h>
#include <ctype.h>

#include "color/color.h"
#include "color/icc.h"
#include "context/context.h"

int cdr_hex_to_color(const char *hex, CDR_Color *out)
{
    unsigned int r, g, b;

    if (!hex || !out)
        return 0;

    if (hex[0] == '#')
        hex++;

    if (strlen(hex) != 6)
        return 0;

    if (sscanf(hex, "%02x%02x%02x", &r, &g, &b) != 3)
        return 0;

    out->type = CDR_PAINT_SOLID;
    out->r = (unsigned char)r;
    out->g = (unsigned char)g;
    out->b = (unsigned char)b;
    out->a = 255;

    return 1;
}

static int cdr_str_eq_ignore_case(const char *a, const char *b)
{
    if (!a || !b)
        return 0;

    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;

        a++;
        b++;
    }

    return *a == '\0' && *b == '\0';
}

static unsigned char cdr_clamp_u8(float v)
{
    if (v < 0.0f)
        return 0;

    if (v > 255.0f)
        return 255;

    return (unsigned char)(v + 0.5f);
}

static void cdr_gray_to_rgb(float gray,
                            unsigned char *r,
                            unsigned char *g,
                            unsigned char *b)
{
    float gn = gray / 100.0f;
    unsigned char v;

    if (gn < 0.0f)
        gn = 0.0f;
    if (gn > 1.0f)
        gn = 1.0f;

    v = cdr_clamp_u8(255.0f * (1.0f - gn));

    if (r)
        *r = v;
    if (g)
        *g = v;
    if (b)
        *b = v;
}

static CDR_Color_Mode cdr_color_mode_from_string(const char *s)
{
    if (!s)
        return CDR_COLOR_MODE_UNKNOWN;

    if (cdr_str_eq_ignore_case(s, "RGB"))
        return CDR_COLOR_MODE_RGB;

    if (strncasecmp(s, "CMYK", 4) == 0)
        return CDR_COLOR_MODE_CMYK;

    if (cdr_str_eq_ignore_case(s, "GRAY") ||
        cdr_str_eq_ignore_case(s, "GREY") ||
        cdr_str_eq_ignore_case(s, "GRAYSCALE") ||
        cdr_str_eq_ignore_case(s, "GREYSCALE"))
        return CDR_COLOR_MODE_GRAY;

    if (cdr_str_eq_ignore_case(s, "SPOT"))
        return CDR_COLOR_MODE_SPOT;

    if (cdr_str_eq_ignore_case(s, "LAB"))
        return CDR_COLOR_MODE_LAB;

    return CDR_COLOR_MODE_UNKNOWN;
}

// this in parser/layout_loader.c
int cdr_parse_color_string(const char *s, CDR_Color *out )
{

    char mode[16] = {0};
    char source[16] = {0};
    char id[64] = {0};

    float a = 0.0f;
    float b = 0.0f;
    float c = 0.0f;
    float d = 0.0f;
    float tint = 100.0f;

    int n;
    int is_cmyk255 = 0;
    int is_cmyk100 = 0;
    CDR_Color_Mode color_mode = CDR_COLOR_MODE_UNKNOWN;

    if (!s || !out)
        return 0;

    memset(out, 0, sizeof(*out));

    out->type = CDR_PAINT_NONE;
    out->a = 255;
    out->tint = 100.0f;

    n = sscanf(s,
               " %15[^,],%15[^,],%f,%f,%f,%f,%f,%63s",
               mode,
               source,
               &a,
               &b,
               &c,
               &d,
               &tint,
               id);

    if (n < 3)
        return 0;

    if (strcmp(mode, "CMYK255") == 0)
    {
        color_mode = CDR_COLOR_MODE_CMYK;
        is_cmyk255 = 1;
    }
    else if (strcmp(mode, "CMYK100") == 0)
    {
        color_mode = CDR_COLOR_MODE_CMYK;
        is_cmyk255 = 1;
    }
    else if (strcmp(mode, "RGB255") == 0)
    {
        color_mode = CDR_COLOR_MODE_RGB;
        is_cmyk255 = 0;
    }
    else
    {
        color_mode = cdr_color_mode_from_string(mode);
    }

    out->type = CDR_PAINT_SOLID;
    out->a = 255;
    out->tint = tint;

    strncpy(out->source, source, sizeof(out->source) - 1);
    out->source[sizeof(out->source) - 1] = '\0';

    if (n >= 8)
    {
        strncpy(out->id, id, sizeof(out->id) - 1);
        out->id[sizeof(out->id) - 1] = '\0';
    }

    switch (color_mode)
    {
    case CDR_COLOR_MODE_CMYK:
    {
        if (n < 8)
            return 0;

        if (is_cmyk255)
        {
            out->c = (a / 255.0f) * 100.0f;
            out->m = (b / 255.0f) * 100.0f;
            out->y = (c / 255.0f) * 100.0f;
            out->k = (d / 255.0f) * 100.0f;
        }
        else if (is_cmyk100)
        {
            out->c = (a) * 100.0f;
            out->m = (b) * 100.0f;
            out->y = (c) * 100.0f;
            out->k = (d) * 100.0f;
        }
        else
        {
            out->c = a;
            out->m = b;
            out->y = c;
            out->k = d;
        }

        // cdr_icc_cmyk_to_rgb(color_ctx->icc,
        //                     out->c,
        //                     out->m,
        //                     out->y,
        //                     out->k,
        //                     &out->r,
        //                     &out->g,
        //                     &out->b);

        // printf("r %d g %d b %d \n", out->r, out->g, out->b);

        return 1;
    }

    case CDR_COLOR_MODE_RGB:
    {
        if (n < 5)
            return 0;

        out->src_r = a;
        out->src_g = b;
        out->src_b = c;

        out->r = cdr_clamp_u8(a);
        out->g = cdr_clamp_u8(b);
        out->b = cdr_clamp_u8(c);

        return 1;
    }

    case CDR_COLOR_MODE_GRAY:
    {
        out->gray = a;

        cdr_gray_to_rgb(out->gray, &out->r, &out->g, &out->b);

        return 1;
    }

    default:
    {
        memset(out, 0, sizeof(*out));
        out->type = CDR_PAINT_NONE;
        return 0;
    }
    }
}




#include <math.h>

/* -------------------------------------------------------
 * Helpers
 * ------------------------------------------------------- */

static float clampf(float x, float min, float max)
{
    if (x < min) return min;
    if (x > max) return max;
    return x;
}

static uint8_t clamp_u8(float x)
{
    x = clampf(x, 0.0f, 255.0f);
    return (uint8_t)(x + 0.5f);
}

/* sRGB gamma decoding: sRGB -> linear RGB */
static float srgb_to_linear(float x)
{
    x /= 255.0f;

    if (x <= 0.04045f)
        return x / 12.92f;

    return powf((x + 0.055f) / 1.055f, 2.4f);
}

/* Linear RGB -> sRGB gamma encoding */
static float linear_to_srgb(float x)
{
    x = clampf(x, 0.0f, 1.0f);

    if (x <= 0.0031308f)
        x *= 12.92f;
    else
        x = 1.055f * powf(x, 1.0f / 2.4f) - 0.055f;

    return x * 255.0f;
}

/* CIELAB helper */
static float lab_f(float t)
{
    const float delta = 6.0f / 29.0f;
    const float delta3 = delta * delta * delta;

    if (t > delta3)
        return cbrtf(t);

    return t / (3.0f * delta * delta) + 4.0f / 29.0f;
}

static float lab_f_inverse(float t)
{
    const float delta = 6.0f / 29.0f;

    if (t > delta)
        return t * t * t;

    return 3.0f * delta * delta * (t - 4.0f / 29.0f);
}

/* -------------------------------------------------------
 * RGB -> CMYK
 * Input RGB: 0..255
 * Output CMYK: 0..100
 * ------------------------------------------------------- */

CDR_CMYK cdr_rgb_to_cmyk(CDR_RGB rgb)
{
    CDR_CMYK out;

    float r = rgb.r / 255.0f;
    float g = rgb.g / 255.0f;
    float b = rgb.b / 255.0f;

    float k = 1.0f - fmaxf(r, fmaxf(g, b));

    if (k >= 1.0f - 1e-7f) {
        out.c = 0.0f;
        out.m = 0.0f;
        out.y = 0.0f;
        out.k = 100.0f;
        return out;
    }

    float denominator = 1.0f - k;

    out.c = (1.0f - r - k) / denominator * 100.0f;
    out.m = (1.0f - g - k) / denominator * 100.0f;
    out.y = (1.0f - b - k) / denominator * 100.0f;
    out.k = k * 100.0f;

    out.c = clampf(out.c, 0.0f, 100.0f);
    out.m = clampf(out.m, 0.0f, 100.0f);
    out.y = clampf(out.y, 0.0f, 100.0f);
    out.k = clampf(out.k, 0.0f, 100.0f);

    return out;
}

/* -------------------------------------------------------
 * CMYK -> RGB
 * Input CMYK: 0..100
 * Output RGB: 0..255
 * ------------------------------------------------------- */

CDR_RGB cdr_cmyk_to_rgb(CDR_CMYK cmyk)
{
    CDR_RGB out;

    float c = clampf(cmyk.c, 0.0f, 100.0f) / 100.0f;
    float m = clampf(cmyk.m, 0.0f, 100.0f) / 100.0f;
    float y = clampf(cmyk.y, 0.0f, 100.0f) / 100.0f;
    float k = clampf(cmyk.k, 0.0f, 100.0f) / 100.0f;

    out.r = clamp_u8(255.0f * (1.0f - c) * (1.0f - k));
    out.g = clamp_u8(255.0f * (1.0f - m) * (1.0f - k));
    out.b = clamp_u8(255.0f * (1.0f - y) * (1.0f - k));

    return out;
}

/* -------------------------------------------------------
 * RGB -> CIELAB
 * Reference white: D65
 * Color space: sRGB
 * ------------------------------------------------------- */

CDR_LAB cdr_rgb_to_lab(CDR_RGB rgb)
{
    CDR_LAB out;

    float r = srgb_to_linear(rgb.r);
    float g = srgb_to_linear(rgb.g);
    float b = srgb_to_linear(rgb.b);

    /* Linear sRGB -> XYZ, D65 */
    float x = 0.4124564f * r
            + 0.3575761f * g
            + 0.1804375f * b;

    float y = 0.2126729f * r
            + 0.7151522f * g
            + 0.0721750f * b;

    float z = 0.0193339f * r
            + 0.1191920f * g
            + 0.9503041f * b;

    /* Normalize by D65 reference white */
    x /= 0.95047f;
    y /= 1.00000f;
    z /= 1.08883f;

    float fx = lab_f(x);
    float fy = lab_f(y);
    float fz = lab_f(z);

    out.L = 116.0f * fy - 16.0f;
    out.a = 500.0f * (fx - fy);
    out.b = 200.0f * (fy - fz);

    return out;
}

/* -------------------------------------------------------
 * CIELAB -> RGB
 * Assumes CIELAB uses D65 reference white
 * ------------------------------------------------------- */

CDR_RGB cdr_lab_to_rgb(CDR_LAB lab)
{
    CDR_RGB out;

    float fy = (lab.L + 16.0f) / 116.0f;
    float fx = fy + lab.a / 500.0f;
    float fz = fy - lab.b / 200.0f;

    float x = 0.95047f * lab_f_inverse(fx);
    float y = 1.00000f * lab_f_inverse(fy);
    float z = 1.08883f * lab_f_inverse(fz);

    /* XYZ D65 -> linear sRGB */
    float r =  3.2404542f * x
             - 1.5371385f * y
             - 0.4985314f * z;

    float g = -0.9692660f * x
             + 1.8760108f * y
             + 0.0415560f * z;

    float b =  0.0556434f * x
             - 0.2040259f * y
             + 1.0572252f * z;

    out.r = clamp_u8(linear_to_srgb(r));
    out.g = clamp_u8(linear_to_srgb(g));
    out.b = clamp_u8(linear_to_srgb(b));

    return out;
}

/* -------------------------------------------------------
 * CMYK -> CIELAB
 * Uses approximate CMYK -> RGB -> Lab conversion
 * ------------------------------------------------------- */

CDR_LAB cdr_cmyk_to_lab(CDR_CMYK cmyk)
{
    return cdr_rgb_to_lab(cdr_cmyk_to_rgb(cmyk));
}

/* -------------------------------------------------------
 * CIELAB -> CMYK
 * Uses approximate Lab -> RGB -> CMYK conversion
 * ------------------------------------------------------- */

CDR_CMYK cdr_lab_to_cmyk(CDR_LAB lab)
{
    return cdr_rgb_to_cmyk(cdr_lab_to_rgb(lab));
}
