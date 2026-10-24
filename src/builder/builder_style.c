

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
#include "style.h"
#include "color/icc.h"

CDR_Fill_Style cdr_get_fill_style(
    CDR_JSON *styles,
    CDR_Context_Color_Setting *color_ctx)
{
    CDR_Fill_Style result = {0};

    CDR_JSON *fill =
        cdr_json_get_object(styles, "fill");

    if (!fill)
        return result;

    const char *type_str =
        cdr_json_get_string(fill, "type");

    int type =
        cdr_string_to_int(type_str);

    if (type == 1)
    {
        const char *primaryColor =
            cdr_json_get_string(
                fill,
                "primaryColor");

        if (primaryColor)
        {
            CDR_Color color;

            if (cdr_parse_color_string(
                    primaryColor,
                    &color))
            {

                cdr_icc_cmyk_to_rgb(color_ctx->icc,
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

    CDR_JSON *outline =
        cdr_json_get_object(
            styles,
            "outline");

    if (!outline)
        return result;

    const char *color =
        cdr_json_get_string(
            outline,
            "color");

    const char *width_str =
        cdr_json_get_string(
            outline,
            "width");

    result.width =
        cdr_string_to_float(width_str);

    if (color)
    {
        CDR_Color stroke_color;

        if (cdr_parse_color_string(
                color,
                &stroke_color))
        {

            cdr_icc_cmyk_to_rgb(color_ctx->icc,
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

void cdr_builder_style(
    CDR_Object *object,
    CDR_Context_Object *src_obj,
    CDR_Context_Color_Setting *color_ctx,
    CDR_ObjectType obj_type,
    CDR_Context_Filt filt,
    CDR_Context_Otlt otlt,
    CDR_Version version)
{

    if (version <= CDR_VER_1500 && version >= CDR_VER_500)
    {
        int fill_id;
        int outline_id;
        switch (obj_type)
        {
        case CDR_OBJ_RECT:
            fill_id = src_obj->loda.data.rect.fill_id;
            outline_id = src_obj->loda.data.rect.outline_id;
            break;

        case CDR_OBJ_ELLIPSE:
            fill_id = src_obj->loda.data.ellipse.fill_id;
            outline_id = src_obj->loda.data.ellipse.outline_id;
            break;

        case CDR_OBJ_CURVE:
            fill_id = src_obj->loda.data.curve.fill_id;
            outline_id = src_obj->loda.data.curve.outline_id;
            break;

        case CDR_OBJ_TEXT:
            fill_id = src_obj->loda.data.text.fill_id;
            outline_id = src_obj->loda.data.text.outline_id;
            break;

        case CDR_OBJ_BITMAP:
            fill_id = src_obj->loda.data.bitmap.fill_id;
            outline_id = src_obj->loda.data.bitmap.outline_id;
            break;

        case CDR_OBJ_POLYGON:
            fill_id = src_obj->loda.data.polygon.fill_id;
            outline_id = src_obj->loda.data.polygon.outline_id;
            break;

        case CDR_OBJ_UNKNOWN:
        default:
            break;
        }

        if (version > CDR_VER_600)
        {
            for (int i = 0; i < filt.filc_count; i++)
            {
                if (filt.filc[i].fild.id == fill_id)
                {

                    CDR_Context_Fild fild = filt.filc[i].fild;

                    float c_pct = ((float)fild.c)  ;
                    float m_pct = ((float)fild.m) ;
                    float y_pct = ((float)fild.y) ;
                    float k_pct = ((float)fild.k) ;

                    CDR_Color fill = cdr_color_cmyk(c_pct / 100.0f, m_pct / 100.0f, y_pct / 100.0f, k_pct / 100.0f);

                    cdr_icc_cmyk_to_rgb(color_ctx->icc,
                                        c_pct, m_pct, y_pct, k_pct,
                                        &fill.r,
                                        &fill.g,
                                        &fill.b);


            //           CDR_ColorEngine *swop_icc =
            // cdr_icc_init_from_file("tests/icc/USWebCoatedSWOP.icc");

            //         cdr_icc_cmyk_to_rgb(swop_icc,
            //                             c_pct, m_pct, y_pct, k_pct,
            //                             &fill.r,
            //                             &fill.g,
            //                             &fill.b);

                    if (fild.mode == 1)
                    {
                        cdr_set_fill(object, &fill);
                    }
                    else
                    {
                        cdr_set_no_fill(object);
                    }

                    break;
                }
            }
        }
        else
        {
            for (int i = 0; i < filt.fill_count; i++)
            {
                if (filt.fill[i].id == fill_id)
                {

                    CDR_Context_Fill fill = filt.fill[i];

                    float c_pct = ((float)fill.c) * 100.0f / 255.0f;
                    float m_pct = ((float)fill.m) * 100.0f / 255.0f;
                    float y_pct = ((float)fill.y) * 100.0f / 255.0f;
                    float k_pct = ((float)fill.k) * 100.0f / 255.0f;

                    CDR_Color color = cdr_color_cmyk(c_pct / 100.0f, m_pct / 100.0f, y_pct / 100.0f, k_pct / 100.0f);

                    cdr_icc_cmyk_to_rgb(color_ctx->icc,
                                        c_pct, m_pct, y_pct, k_pct,
                                        &color.r,
                                        &color.g,
                                        &color.b);

                    cdr_set_fill(object, &color);

                    break;
                }
            }
        }

        for (int i = 0; i < otlt.outl_count; i++)
        {
            if (otlt.outl[i].id == outline_id)
            {

                CDR_Context_Outl outl = otlt.outl[i];

                float c_pct = (float)outl.c;
                float m_pct = (float)outl.m;
                float y_pct = (float)outl.y;
                float k_pct = (float)outl.k;

                CDR_Color outline = cdr_color_cmyk(c_pct / 100.0f, m_pct / 100.0f, y_pct / 100.0f, k_pct / 100.0f);

                cdr_icc_cmyk_to_rgb(color_ctx->icc,
                                    c_pct, m_pct, y_pct, k_pct,
                                    &outline.r, &outline.g, &outline.b);

                cdr_set_stroke(object, &outline, outl.width);

                break;
            }
        }
    }
    else
    {

        CDR_JSON *styles = NULL;

        switch (obj_type)
        {
        case CDR_OBJ_RECT:
            styles = src_obj->loda.data.rect.styles;
            break;

        case CDR_OBJ_ELLIPSE:
            styles = src_obj->loda.data.ellipse.styles;
            break;

        case CDR_OBJ_CURVE:
            styles = src_obj->loda.data.curve.styles;
            break;

        case CDR_OBJ_TEXT:
            styles = src_obj->loda.data.text.styles;
            break;

        case CDR_OBJ_BITMAP:
            styles = src_obj->loda.data.bitmap.styles;
            break;

        case CDR_OBJ_POLYGON:
            styles = src_obj->loda.data.polygon.styles;
            break;

        case CDR_OBJ_UNKNOWN:
        default:
            break;
        }

        if (!styles)
            return;

        CDR_Fill_Style fill = cdr_get_fill_style(styles, color_ctx);

        if (fill.enabled)
            cdr_set_fill(object, &fill.color);
        else
            cdr_set_no_fill(object);

        CDR_Outline_Style outline = cdr_get_outline_style(styles, color_ctx);

        if (outline.enabled)
            cdr_set_stroke(object, &outline.color, outline.width);
    }
}

int cdr_builder_transform(CDR_Object *object, CDR_Context_Object *context_obj, float page_w, float page_h)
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
    double width = (context_obj->obbx.xmax - context_obj->obbx.xmin);
    double height = context_obj->obbx.ymax - context_obj->obbx.ymin;

    // printf(" %f  %f  %f  %f  \n ", context_obj->obbx.xmin, context_obj->obbx.xmax,
    //        context_obj->obbx.ymin, context_obj->obbx.ymax);

    // printf(" %f  %f   \n ", context_obj->obbx.xmax - context_obj->obbx.xmin,
    //        context_obj->obbx.ymin - context_obj->obbx.ymax);

    t->w = width;
    t->h = height;

    t->origin_x = context_obj->obbx.xmin + width * 0.5;
    t->origin_y = context_obj->obbx.ymin + height * 0.5;
    t->has_origin = 1;

    t->x = (page_w * 0.5) + (t->origin_x);
    t->y = (page_h * 0.5) + (t->origin_y);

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
    double norm_c = (sy != 0) ? (c / sy) : 0.0;
    double norm_d = (sy != 0) ? (d / sy) : 1.0;

    // -----------------------------------------
    // 2) Rotation
    // -----------------------------------------
    double angle_rad = atan2(norm_b, norm_a);
    double angle_deg = angle_rad * 180.0 / M_PI;
    t->rotation = angle_deg;

    ////////////////////

    // t->m[4] = (page_w * 0.5) + (context_obj->obbx.xmin) ;
    // t->m[5] = (page_h * 0.5) - (context_obj->obbx.ymin)  ;

    return 1;
}