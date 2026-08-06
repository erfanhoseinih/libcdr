
#include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"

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

    memset(
        &color,
        0,
        sizeof(CDR_Color));

    color.type =
        CDR_PAINT_SOLID;

    color.c = c;
    color.m = m;
    color.y = y;
    color.k = k;

    strcpy(
        color.source,
        "CMYK");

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
