
#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"
#include <math.h>

// static CDR_Color cdr_color_none(void)
// {
//     CDR_Color c;

//     c.type = CDR_PAINT_NONE;
//     c.r = 0;
//     c.g = 0;
//     c.b = 0;
//     c.a = 255;

//     return c;
// }

CDR_Color cdr_color_none()
{
    CDR_Color color;

    memset(
        &color,
        0,
        sizeof(CDR_Color));

    color.type = CDR_PAINT_NONE;

    return color;
}

CDR_Color cdr_color_rgb(
    unsigned char r,
    unsigned char g,
    unsigned char b,
    unsigned char a)
{
    CDR_Color color;

    memset(
        &color,
        0,
        sizeof(CDR_Color));

    color.type = CDR_PAINT_SOLID;

    color.r = r;
    color.g = g;
    color.b = b;
    color.a = a;

    strcpy(
        color.source,
        "RGB");

    color.src_r = r;
    color.src_g = g;
    color.src_b = b;

    return color;
}

CDR_Color cdr_color_cmyk(
    float c,
    float m,
    float y,
    float k)
{
    CDR_Color color;

    memset(&color, 0, sizeof(CDR_Color));

    color.type = CDR_PAINT_SOLID;

    /* CMYK: 0.0 ... 1.0 */
    color.c = cdr_clamp01(c);
    color.m = cdr_clamp01(m);
    color.y = cdr_clamp01(y);
    color.k = cdr_clamp01(k);

    /*
     * CMYK -> RGB
     *
     * C,M,Y,K = 0.0 ... 1.0
     * RGB     = 0 ... 255
     */
    float rf = 1.0f - fminf(1.0f, color.c + color.k);
    float gf = 1.0f - fminf(1.0f, color.m + color.k);
    float bf = 1.0f - fminf(1.0f, color.y + color.k);

    color.r = (unsigned char)lroundf(rf * 255.0f);
    color.g = (unsigned char)lroundf(gf * 255.0f);
    color.b = (unsigned char)lroundf(bf * 255.0f);

    color.a = 255;

    strcpy(color.source, "CMYK");

    return color;
}

CDR_Color cdr_color_gray(
    float gray)
{
    CDR_Color color;

    memset(
        &color,
        0,
        sizeof(CDR_Color));

    color.type =
        CDR_PAINT_SOLID;

    color.gray = gray;

    unsigned char v =
        (unsigned char)(gray * 2.55f);

    color.r = v;
    color.g = v;
    color.b = v;
    color.a = 255;

    strcpy(
        color.source,
        "GRAY");

    return color;
}

int cdr_color_from_hex(
    const char *hex,
    CDR_Color *color)
{
    if (!hex || !color)
        return 0;

    unsigned int r, g, b;

    if (hex[0] == '#')
    {
        hex++;
    }

    if (
        sscanf(
            hex,
            "%02X%02X%02X",
            &r,
            &g,
            &b) != 3)
    {
        return 0;
    }

    *color =
        cdr_color_rgb(
            r,
            g,
            b,
            255);

    strcpy(
        color->source,
        "HEX");

    return 1;
}

static CDR_Style cdr_style_default(void)
{
    CDR_Style style;

    style.fill = cdr_color_none();
    style.stroke = cdr_color_rgb(0, 0, 0, 255);

    style.stroke_width = 1.0f;

    style.opacity = 1.0f;
    style.fill_opacity = 1.0f;
    style.stroke_opacity = 1.0f;

    return style;
}

void cdr_set_fill(
    CDR_Object *obj,
    const CDR_Color *color)
{
    if (!obj)
        return;

    if (!color)
    {
        obj->style.fill =
            cdr_color_none();

        return;
    }

    obj->style.fill =
        *color;
}

void cdr_set_no_fill(CDR_Object *obj)
{
    if (!obj)
        return;

    obj->style.fill = cdr_color_none();
}

void cdr_set_stroke(
    CDR_Object *obj,
    const CDR_Color *color,
    float width)
{
    if (!obj)
        return;

    if (!color)
    {
        obj->style.stroke =
            cdr_color_none();

        obj->style.stroke_width = 0;

        return;
    }

    obj->style.stroke =
        *color;

    obj->style.stroke_width =
        width;
}

void cdr_set_no_stroke(CDR_Object *obj)
{
    if (!obj)
        return;

    obj->style.stroke = cdr_color_none();
    obj->style.stroke_width = 0.0f;
}

static float cdr_clamp01(float v)
{
    if (v < 0.0f)
        return 0.0f;

    if (v > 1.0f)
        return 1.0f;

    return v;
}

void cdr_set_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->style.opacity = cdr_clamp01(opacity);
}

void cdr_set_fill_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->style.fill_opacity = cdr_clamp01(opacity);
}

void cdr_set_stroke_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->style.stroke_opacity = cdr_clamp01(opacity);
}



#include <stdio.h>

void cdr_color_print(const CDR_Color *color)
{
    if (!color)
    {
        printf("\n");
        printf("========== CDR COLOR ==========\n");
        printf("NULL COLOR\n");
        printf("===============================\n");
        return;
    }

    printf("\n");
    printf("========== CDR COLOR ==========\n");

    /* Paint type */
    printf("type        : %d", color->type);

    switch (color->type)
    {
        case CDR_PAINT_NONE:
            printf(" (NONE)");
            break;

        case CDR_PAINT_SOLID:
            printf(" (SOLID)");
            break;

        case CDR_PAINT_LINEAR_GRADIENT:
            printf(" (LINEAR_GRADIENT)");
            break;

        case CDR_PAINT_RADIAL_GRADIENT:
            printf(" (RADIAL_GRADIENT)");
            break;

        case CDR_PAINT_PATTERN:
            printf(" (PATTERN)");
            break;

        case CDR_PAINT_UNKNOWN:
            printf(" (UNKNOWN)");
            break;

        default:
            printf(" (INVALID)");
            break;
    }

    printf("\n");

    /* Converted / renderable RGB */
    printf("\n-- Rendered Color --\n");

    printf("r           : %u\n",
           (unsigned)color->r);

    printf("g           : %u\n",
           (unsigned)color->g);

    printf("b           : %u\n",
           (unsigned)color->b);

    printf("a           : %u\n",
           (unsigned)color->a);

    printf("hex         : #%02X%02X%02X%02X\n",
           (unsigned)color->r,
           (unsigned)color->g,
           (unsigned)color->b,
           (unsigned)color->a);

    /* Original CMYK */
    printf("\n-- Original CMYK --\n");

    printf("c           : %.4f\n",
           color->c);

    printf("m           : %.4f\n",
           color->m);

    printf("y           : %.4f\n",
           color->y);

    printf("k           : %.4f\n",
           color->k);

    /* Original RGB */
    printf("\n-- Original RGB --\n");

    printf("src_r       : %.4f\n",
           color->src_r);

    printf("src_g       : %.4f\n",
           color->src_g);

    printf("src_b       : %.4f\n",
           color->src_b);

    /* Grayscale */
    printf("\n-- Grayscale --\n");

    printf("gray        : %.4f\n",
           color->gray);

    /* Tint */
    printf("\n-- Tint --\n");

    printf("tint        : %.4f\n",
           color->tint);

    /* Metadata */
    printf("\n-- Metadata --\n");

    printf("source      : \"%s\"\n",
           color->source);

    printf("id          : \"%s\"\n",
           color->id);

    printf("name        : \"%s\"\n",
           color->name);

    printf("===============================\n");
}