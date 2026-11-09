#include <stdlib.h>
#include <math.h>
#include "cdr.h"
#include "builder.h"
#include "builder_style.h"
#include "utils.h"
#include "context/context.h"
#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"
#include "transform.h"
#include "fill.h"
#include "outline.h"
#include "color/icc.h"
#include "profiles.h"
#include "measure.h"
/* ------------------------------------------------------------------ */
/* JSON style helpers (newer versions)                                 */
/* ------------------------------------------------------------------ */

CDR_Fill_Style cdr_get_fill_style(
    CDR_JSON *styles,
    CDR_Context_Color_Setting *color_ctx)
{
    CDR_Fill_Style result = {0};

    CDR_JSON *fill = cdr_json_get_object(styles, "fill");
    if (!fill)
        return result;

    const char *type_str = cdr_json_get_string(fill, "type");
    int type = cdr_string_to_int(type_str);

    if (type == 1)
    {
        const char *primaryColor = cdr_json_get_string(fill, "primaryColor");

        if (primaryColor)
        {
            CDR_Color color;

            if (cdr_color_from_hex(primaryColor, &color))
            {
                cdr_icc_cmyk_to_rgb(color_ctx->cmyk_icc,
                                    color.c,
                                    color.m,
                                    color.y,
                                    color.k,
                                    &color.r,
                                    &color.g,
                                    &color.b);

                result.enabled = 1;
                result.color = color;
            }
        }
    }

    return result;
}

static CDR_Outline_Style cdr_get_outline_style(
    CDR_JSON *styles,
    CDR_Context_Color_Setting *color_ctx)
{
    CDR_Outline_Style result = {0};

    CDR_JSON *outline = cdr_json_get_object(styles, "outline");
    if (!outline)
        return result;

    const char *color = cdr_json_get_string(outline, "color");
    const char *width_str = cdr_json_get_string(outline, "width");

    result.width = cdr_string_to_float(width_str);

    if (color)
    {
        CDR_Color stroke_color;

        if (cdr_color_from_hex(color, &stroke_color))
        {
            cdr_icc_cmyk_to_rgb(color_ctx->cmyk_icc,
                                stroke_color.c,
                                stroke_color.m,
                                stroke_color.y,
                                stroke_color.k,
                                &stroke_color.r,
                                &stroke_color.g,
                                &stroke_color.b);

            result.enabled = 1;
            result.color = stroke_color;
        }
    }

    return result;
}

/* ------------------------------------------------------------------ */
/* Style builder                                                       */
/* ------------------------------------------------------------------ */
static void cdr_get_style_ids(
    CDR_Context_Object *src_obj,
    CDR_ObjectType obj_type,
    int *fill_id,
    int *outline_id)
{
    *fill_id = -1;
    *outline_id = -1;

    switch (obj_type)
    {
    case CDR_OBJ_RECT:
        *fill_id = src_obj->loda.data.rect.fill_id;
        *outline_id = src_obj->loda.data.rect.outline_id;
        break;

    case CDR_OBJ_ELLIPSE:
        *fill_id = src_obj->loda.data.ellipse.fill_id;
        *outline_id = src_obj->loda.data.ellipse.outline_id;
        break;

    case CDR_OBJ_CURVE:
        *fill_id = src_obj->loda.data.curve.fill_id;
        *outline_id = src_obj->loda.data.curve.outline_id;
        break;

    case CDR_OBJ_TEXT:
        *fill_id = src_obj->loda.data.text.fill_id;
        *outline_id = src_obj->loda.data.text.outline_id;
        break;

    case CDR_OBJ_BITMAP:
        *fill_id = src_obj->loda.data.bitmap.fill_id;
        *outline_id = src_obj->loda.data.bitmap.outline_id;
        break;

    case CDR_OBJ_POLYGON:
        *fill_id = src_obj->loda.data.polygon.fill_id;
        *outline_id = src_obj->loda.data.polygon.outline_id;
        break;

    case CDR_OBJ_UNKNOWN:
    default:
        break;
    }
}

static CDR_JSON *cdr_get_object_styles(
    CDR_Context_Object *src_obj,
    CDR_ObjectType obj_type)
{
    switch (obj_type)
    {
    case CDR_OBJ_RECT:
        return src_obj->loda.data.rect.styles;

    case CDR_OBJ_ELLIPSE:
        return src_obj->loda.data.ellipse.styles;

    case CDR_OBJ_CURVE:
        return src_obj->loda.data.curve.styles;

    case CDR_OBJ_TEXT:
        return src_obj->loda.data.text.styles;

    case CDR_OBJ_BITMAP:
        return src_obj->loda.data.bitmap.styles;

    case CDR_OBJ_POLYGON:
        return src_obj->loda.data.polygon.styles;

    case CDR_OBJ_UNKNOWN:
    default:
        return NULL;
    }
}

void cdr_builder_style(
    CDR_Object *object,
    CDR_Context_Object *src_obj,
    CDR_Context_Color_Setting *color_ctx,
    CDR_ObjectType obj_type,
    CDR_Context_Filt filt,
    CDR_Context_Otlt otlt,
    CDR_Version version)
{
    if (version >= CDR_VER_400)
    {
        int fill_id;
        int outline_id;

        cdr_get_style_ids(src_obj, obj_type, &fill_id, &outline_id);
        // printf("fill_id %d  outline_id %d \n", fill_id, outline_id);
        /* ---- fill ---- */
        if (fill_id != 0)
        {
            if (version > CDR_VER_600)
            {
                for (int i = 0; i < filt.filc_count; i++)
                {

                    if (filt.filc[i].fild.id != fill_id)
                        continue;
                    // printf("filt.filc[i].fild.id %d  fill_id %d\n", filt.filc[i].fild.id, fill_id);
                    CDR_Color fill_color;
                    CDR_Context_Fild fild = filt.filc[i].fild;

                    if (fild.mode == CDR_FILL_UNIFORM)
                    {
                        if (fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK ||
                            fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK255 ||
                            fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMY)
                        {
                            int has_k = (fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK || fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK255);

                            float c_pct = ((float)fild.uniform_fill.c / 255) * 100.0f;
                            float m_pct = ((float)fild.uniform_fill.m / 255) * 100.0f;
                            float y_pct = ((float)fild.uniform_fill.y / 255) * 100.0f;
                            float k_pct = has_k ? ((float)fild.uniform_fill.k / (fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK100 ? 100 : 255)) * 100.0f : 0.0f;

                            fill_color = cdr_color_cmyk(c_pct,
                                                        m_pct,
                                                        y_pct,
                                                        k_pct);
                        }
                        if (fild.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK100)
                        {
                            fill_color = cdr_color_cmyk(fild.uniform_fill.c, fild.uniform_fill.m, fild.uniform_fill.y, fild.uniform_fill.k);
                        }
                        else if (fild.uniform_fill.mode == CDR_CONTEXT_COLOR_RGB)
                        {
                            fill_color = cdr_color_rgb(fild.uniform_fill.r, fild.uniform_fill.g, fild.uniform_fill.b, 255);
                        }
                    }
                    else if (fild.mode == CDR_CONTEXT_FILL_GRADIENT)
                    {
                    }

                    if (fild.mode == CDR_FILL_UNIFORM)
                        cdr_fill_set_uniform_color(&object->fill, &fill_color);
                    else if (fild.mode == CDR_FILL_GRADIENT)
                        cdr_fill_set_uniform_color(&object->fill, &fill_color); // cdr_fill_set_gradient(&object->fill, &fill);
                    else
                        cdr_fill_clear(&object->fill);

                    break;
                }
            }
            else
            {
                for (int i = 0; i < filt.fill_count; i++)
                {

                    if (filt.fill[i].id != fill_id)
                        continue;
                    // printf("filt.fill[i].id %d  fill_id %d\n", filt.fill[i].id, fill_id);
                    CDR_Color fill_color;
                    CDR_Context_Fill fill = filt.fill[i];

                    if (fill.mode == CDR_FILL_UNIFORM)
                    {
                        if (fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK ||
                            fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK255 ||
                            fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK100 ||
                            fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMY)
                        {
                            int has_k = (fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK || fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK255);

                            float c_pct = ((float)fill.uniform_fill.c / 255) * 100.0f;
                            float m_pct = ((float)fill.uniform_fill.m / 255) * 100.0f;
                            float y_pct = ((float)fill.uniform_fill.y / 255) * 100.0f;
                            float k_pct = has_k ? ((float)fill.uniform_fill.k / (fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK100 ? 100 : 255)) * 100.0f : 0.0f;

                            fill_color = cdr_color_cmyk(c_pct,
                                                        m_pct,
                                                        y_pct,
                                                        k_pct);
                        }
                        if (fill.uniform_fill.mode == CDR_CONTEXT_COLOR_CMYK100)
                        {

                            fill_color = cdr_color_cmyk(fill.uniform_fill.c, fill.uniform_fill.m, fill.uniform_fill.y, fill.uniform_fill.k);
                        }

                        else if (fill.uniform_fill.mode == CDR_CONTEXT_COLOR_RGB)
                        {
                            fill_color = cdr_color_rgb(fill.uniform_fill.r, fill.uniform_fill.g, fill.uniform_fill.b, 255);
                        }
                    }
                    else if (fill.mode == CDR_CONTEXT_FILL_GRADIENT)
                    {
                    }

                    if (fill.mode == CDR_FILL_UNIFORM)
                        cdr_fill_set_uniform_color(&object->fill, &fill_color);
                    else if (fill.mode == CDR_FILL_GRADIENT)
                        cdr_fill_set_uniform_color(&object->fill, &fill_color); // cdr_fill_set_gradient(&object->fill, &fill);
                    else
                        cdr_fill_clear(&object->fill);

                    break;
                }
            }
        }
        else
        {
        }

        /* ---- outline ---- */
        if (outline_id != 0)
        {
            for (size_t i = 0; i < otlt.outl_count; i++)
            {
                // printf("otlt.outl[i].id %d  outline_id %d\n", otlt.outl[i].id, outline_id);

                if (otlt.outl[i].id != outline_id)
                    continue;

                const CDR_Context_Outl *outl = &otlt.outl[i];
                CDR_Color outline = cdr_color_none();

                switch (outl->mode)
                {
                case CDR_CONTEXT_COLOR_CMYK100:
                    outline = cdr_color_cmyk(outl->c, outl->m, outl->y, outl->k);
                    break;

                case CDR_CONTEXT_COLOR_CMYK:
                case CDR_CONTEXT_COLOR_CMYK255: /* 0..255 */
                    outline = cdr_color_cmyk(outl->c / 255.0f * 100.0f,
                                             outl->m / 255.0f * 100.0f,
                                             outl->y / 255.0f * 100.0f,
                                             outl->k / 255.0f * 100.0f);
                    break;

                case CDR_CONTEXT_COLOR_CMY:
                    outline = cdr_color_cmy(outl->c / 255.0f * 100.0f,
                                            outl->m / 255.0f * 100.0f,
                                            outl->y / 255.0f * 100.0f);
                    break;

                case CDR_CONTEXT_COLOR_RGB:
                    outline = cdr_color_rgb(outl->r, outl->g, outl->b, 255);
                    break;

                case CDR_CONTEXT_COLOR_GRAY:
                    outline = cdr_color_gray(outl->k / 255.0f * 100.0f);
                    break;

                default:
                    break;
                }

                int outline_width = outl->width;
                if (version < CDR_VER_600)
                {
                    outline_width = cdr_in_to_cm(outline_width) * 100;
                }

                if (!cdr_color_is_none(&outline))
                    cdr_set_outline(object, &outline, (float)outline_width);

                break;
            }
        }
        else
        {
            if (version <= CDR_VER_1300)
            {
                CDR_Color outline = cdr_color_cmyk(0, 0, 0, 100);
                cdr_set_outline(object, &outline, 762);
            }
        }
    }

    // else
    // {

    //     CDR_JSON *styles = cdr_get_object_styles(src_obj, obj_type);

    //     if (!styles)
    //         return;

    //     CDR_Fill_Style fill = cdr_get_fill_style(styles, color_ctx);

    //     // if (fill.enabled)
    //     //     cdr_set_fill(object, &fill.color);
    //     // else
    //     //     cdr_set_no_fill(object);

    //     CDR_Outline_Style outline = cdr_get_outline_style(styles, color_ctx);

    //     // if (outline.enabled)
    //     //     cdr_set_stroke(object, &outline.color, outline.width);
    // }
}

/* ------------------------------------------------------------------ */
/* Transform builder                                                   */
/* ------------------------------------------------------------------ */

int cdr_builder_transform(
    CDR_Object *object,
    CDR_Context_Object *context_obj,
    float page_w,
    float page_h)
{
    CDR_Transform *t;

    if (!object || !context_obj)
        return 0;

    t = &object->transform;
    cdr_transform_identity(t);

    /* -------- TRFD matrix -------- */
    double a = context_obj->trfd.data.matrix_a;
    double b = -context_obj->trfd.data.matrix_b;
    double c = -context_obj->trfd.data.matrix_c;
    double d = context_obj->trfd.data.matrix_d;

    double posX = context_obj->trfd.data.translate_x;
    double posY = context_obj->trfd.data.translate_y;

    t->m[0] = a;
    t->m[1] = b;
    t->m[2] = c;
    t->m[3] = d;
    t->m[4] = posX;
    t->m[5] = posY;
    t->has_matrix = 1;

    /* -------- object origin -------- */
    double width = context_obj->obbx.xmax - context_obj->obbx.xmin;
    double height = context_obj->obbx.ymax - context_obj->obbx.ymin;

    t->w = width;
    t->h = height;

    t->origin_x = context_obj->obbx.xmin + width * 0.5;
    t->origin_y = context_obj->obbx.ymin + height * 0.5;
    t->has_origin = 1;

    t->x = (page_w * 0.5) + t->origin_x;
    t->y = (page_h * 0.5) + t->origin_y;

    /* -------- scale -------- */
    double sx = sqrt(a * a + b * b);
    double sy = sqrt(c * c + d * d);

    if (sx < 1e-9)
        sx = 0.0;
    if (sy < 1e-9)
        sy = 0.0;

    t->scale_x = sx;
    t->scale_y = sy;

    double norm_a = (sx != 0) ? (a / sx) : 1.0;
    double norm_b = (sx != 0) ? (b / sx) : 0.0;

    /* norm_c / norm_d were computed but never used; kept for parity */
    double norm_c = (sy != 0) ? (c / sy) : 0.0;
    double norm_d = (sy != 0) ? (d / sy) : 1.0;
    (void)norm_c;
    (void)norm_d;

    /* -------- rotation -------- */
    double angle_rad = atan2(norm_b, norm_a);
    double angle_deg = angle_rad * 180.0 / M_PI;

    t->rotation = angle_deg;

    return 1;
}