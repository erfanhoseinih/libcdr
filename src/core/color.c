

#include "string.h"
#include "stdio.h"
#include <strings.h>

#include "color.h"
#include <ctype.h>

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

static void cdr_cmyk_to_rgb(float c,
                            float m,
                            float y,
                            float k,
                            unsigned char *r,
                            unsigned char *g,
                            unsigned char *b)
{
    float cn = c / 100.0f;
    float mn = m / 100.0f;
    float yn = y / 100.0f;
    float kn = k / 100.0f;

    float rf;
    float gf;
    float bf;

    if (cn < 0.0f)
        cn = 0.0f;
    if (cn > 1.0f)
        cn = 1.0f;

    if (mn < 0.0f)
        mn = 0.0f;
    if (mn > 1.0f)
        mn = 1.0f;

    if (yn < 0.0f)
        yn = 0.0f;
    if (yn > 1.0f)
        yn = 1.0f;

    if (kn < 0.0f)
        kn = 0.0f;
    if (kn > 1.0f)
        kn = 1.0f;

    rf = 255.0f * (1.0f - cn) * (1.0f - kn);
    gf = 255.0f * (1.0f - mn) * (1.0f - kn);
    bf = 255.0f * (1.0f - yn) * (1.0f - kn);

    if (r)
        *r = cdr_clamp_u8(rf);
    if (g)
        *g = cdr_clamp_u8(gf);
    if (b)
        *b = cdr_clamp_u8(bf);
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

static CDR_ColorModel cdr_color_model_from_string(const char *s)
{
    if (!s)
        return CDR_COLOR_MODEL_UNKNOWN;

    if (cdr_str_eq_ignore_case(s, "RGB"))
        return CDR_COLOR_MODEL_RGB;

    if (strncasecmp(s, "CMYK", 4) == 0)
        return CDR_COLOR_MODEL_CMYK;

    if (cdr_str_eq_ignore_case(s, "GRAY") ||
        cdr_str_eq_ignore_case(s, "GREY") ||
        cdr_str_eq_ignore_case(s, "GRAYSCALE") ||
        cdr_str_eq_ignore_case(s, "GREYSCALE"))
        return CDR_COLOR_MODEL_GRAYSCALE;

    if (cdr_str_eq_ignore_case(s, "SPOT"))
        return CDR_COLOR_MODEL_SPOT;

    if (cdr_str_eq_ignore_case(s, "LAB"))
        return CDR_COLOR_MODEL_LAB;

    return CDR_COLOR_MODEL_UNKNOWN;
}

int cdr_parse_color_string(const char *s, CDR_Color *out)
{
    char model[16] = {0};
    char source[16] = {0};
    char id[64] = {0};

    float a = 0.0f;
    float b = 0.0f;
    float c = 0.0f;
    float d = 0.0f;
    float tint = 100.0f;

    int n;
    int is_cmyk255 = 0;
    CDR_ColorModel model_type;

    if (!s || !out)
        return 0;

    memset(out, 0, sizeof(*out));

    out->type = CDR_PAINT_NONE;
    out->source_model = CDR_COLOR_MODEL_UNKNOWN;
    out->a = 255;
    out->tint = 100.0f;

    n = sscanf(s,
               " %15[^,],%15[^,],%f,%f,%f,%f,%f,%63s",
               model,
               source,
               &a,
               &b,
               &c,
               &d,
               &tint,
               id);

    if (n < 3)
        return 0;

    if (strcmp(model, "CMYK255") == 0)
    {
        model_type = CDR_COLOR_MODEL_CMYK;
        is_cmyk255 = 1;
    }
    else
    {
        model_type = cdr_color_model_from_string(model);
    }

    out->type = CDR_PAINT_SOLID;
    out->source_model = model_type;
    out->a = 255;
    out->tint = tint;

    strncpy(out->source, source, sizeof(out->source) - 1);
    out->source[sizeof(out->source) - 1] = '\0';

    if (n >= 8)
    {
        strncpy(out->id, id, sizeof(out->id) - 1);
        out->id[sizeof(out->id) - 1] = '\0';
    }

    switch (model_type)
    {
    case CDR_COLOR_MODEL_CMYK:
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
        else
        {
            out->c = a;
            out->m = b;
            out->y = c;
            out->k = d;
        }

        cdr_cmyk_to_rgb(out->c,
                        out->m,
                        out->y,
                        out->k,
                        &out->r,
                        &out->g,
                        &out->b);

        return 1;
    }

    case CDR_COLOR_MODEL_RGB:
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

    case CDR_COLOR_MODEL_GRAYSCALE:
    {
        out->gray = a;

        cdr_gray_to_rgb(out->gray, &out->r, &out->g, &out->b);

        return 1;
    }

    default:
    {
        memset(out, 0, sizeof(*out));
        out->type = CDR_PAINT_NONE;
        out->source_model = model_type;
        return 0;
    }
    }
}
