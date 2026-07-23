

#include <stdlib.h>
#include <math.h>
#include "cdr.h"
#include "utils.h"
#include "codec.h"
#include "parse.h"
#include "riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate.h"
#include "io.h"
#include "color.h"
#include "transform.h"

static int cdr_layout_object_get_bbox(const CDR_Layout_Object *o, float *x, float *y, float *w, float *h)
{
    if (!o || !x || !y || !w || !h)
        return -1;

    float x0 = o->bbox.xmin;
    float y0 = o->bbox.ymin;
    float x1 = o->bbox.xmax;
    float y1 = o->bbox.ymax;

    *x = x0;
    *y = y0;
    *w = (x1 - x0);
    *h = (y1 - y0);

    if (*w < 0)
        *w = -*w;
    if (*h < 0)
        *h = -*h;

    return 0;
}

static CDR_ObjectType cdr_map_shape_type(CDR_Layout_Shape_Type shape_type)
{
    switch (shape_type)
    {
    case CDR_LODA_RECT:
        return CDR_OBJ_RECT;

    case CDR_LODA_ELLIPSE:
        return CDR_OBJ_ELLIPSE;

    case CDR_LODA_CURVE:
        return CDR_OBJ_CURVE;
    case CDR_LODA_TEXT:
        return CDR_OBJ_TEXT;
    case CDR_LODA_BITMAP:
        return CDR_OBJ_BITMAP;
    case CDR_LODA_POLYGON:
        return CDR_OBJ_POLYGON;

    default:
        return CDR_OBJ_UNKNOWN;
    }
}

int cdr_load_document_transform(CDR_Object *object, CDR_Layout_Object *obj, float page_w, float page_h)
{
    CDR_Transform *t;

    if (!object || !obj)
        return 0;

    t = &object->transform;
    cdr_transform_identity(t);

    /* -------- TRFD matrix -------- */
    double a = obj->trfd.data.param10;
    double b = obj->trfd.data.param11;
    double c = obj->trfd.data.param13;
    double d = obj->trfd.data.param14;

    double posX = obj->trfd.data.param12;
    double posY = obj->trfd.data.param15;

    t->m[0] = a;
    t->m[1] = b;
    t->m[2] = c;
    t->m[3] = d;
    t->m[4] = posX;
    t->m[5] = posY;
    t->has_matrix = 1;

    /* -------- object origin -------- */
    double width = (obj->obbx.xmax - obj->obbx.xmin);
    double height = obj->obbx.ymax - obj->obbx.ymin;

    t->w = width;
    t->h = height;

    t->origin_x = obj->obbx.xmin + width * 0.5;
    t->origin_y = obj->obbx.ymin + height * 0.5;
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

    return 1;
}

int cdr_load_document_style(CDR_Object *object, CDR_JSON *styles, CDR_ColorContext *color_ctx)
{
    // cdr_json_print(styles);

    CDR_JSON *fill = cdr_json_get_object(styles, "fill");

    if (fill)
    {
        const char *type_str = cdr_json_get_string(fill, "type");
        int type = cdr_string_to_int(type_str);

        if (type == 0)
        {
            const char *secondaryColor = cdr_json_get_string(fill, "secondaryColor");
            if (secondaryColor)
            {

                CDR_Color color;

                if (cdr_parse_color_string(secondaryColor, &color, color_ctx))
                {
                    char fill_hex[16];

                    snprintf(fill_hex,
                             sizeof(fill_hex),
                             "#%02X%02X%02X",
                             color.r,
                             color.g,
                             color.b);

                    // cdr_object_set_fill(object, fill_hex);
                    cdr_object_set_no_fill(object);
                }
            }
        }
        else if (type == 1)
        {
            const char *primaryColor = cdr_json_get_string(fill, "primaryColor");
            if (primaryColor)
            {

                CDR_Color color;

                if (cdr_parse_color_string(primaryColor, &color, color_ctx))
                {
                    char fill_hex[16];

                    snprintf(fill_hex,
                             sizeof(fill_hex),
                             "#%02X%02X%02X",
                             color.r,
                             color.g,
                             color.b);

                    cdr_object_set_fill(object, fill_hex);
                }
            }
        }
    }

    CDR_JSON *outline = cdr_json_get_object(styles, "outline");

    if (outline)
    {

        const char *color = cdr_json_get_string(outline, "color");
        const char *width_str = cdr_json_get_string(outline, "width");
        float width = cdr_string_to_float(width_str);

        if (color)
        {

            CDR_Color stroke_color;
            // printf("outline_hex %s\n\n", color);
            if (cdr_parse_color_string(color, &stroke_color, color_ctx))
            {
                char outline_hex[16];

                snprintf(outline_hex,
                         sizeof(outline_hex),
                         "#%02X%02X%02X",
                         stroke_color.r,
                         stroke_color.g,
                         stroke_color.b);

                // printf("outline_hex %s\n", outline_hex);
                cdr_object_set_stroke(object, outline_hex, width);
            }
        }
    }
}

CDR_Bitmap_Channel cdr_get_bitmap_channel(const CDR_Codec_Bitmap *b)
{
    if (!b || b->width <= 0 || b->height <= 0)
        return CDR_BITMAP_CHANNEL_UNKNOWN;

    size_t channels = b->pixel_count / ((size_t)b->width * b->height);

    /* Corel stores alpha as a separate RI block */
    if (b->has_alpha)
        channels++;

    switch (channels)
    {
    case 1:
        return CDR_BITMAP_CHANNEL_GRAY;
    case 2:
        return CDR_BITMAP_CHANNEL_GRAYA;
    case 3:
        return CDR_BITMAP_CHANNEL_RGB;
    case 4:
        return CDR_BITMAP_CHANNEL_RGBA;
    case 5:
        return CDR_BITMAP_CHANNEL_CMYK;
    case 6:
        return CDR_BITMAP_CHANNEL_CMYKA;
    case 7:
        return CDR_BITMAP_CHANNEL_LAB;
    case 8:
        return CDR_BITMAP_CHANNEL_LABA;
    case 9:
        return CDR_BITMAP_CHANNEL_INDEXED;
    default:
        return CDR_BITMAP_CHANNEL_UNKNOWN;
    }
}

int cdr_load_document(CDR *cdr)
{
    if (!cdr || !cdr->codec || !cdr->codec->layout)
        return -1;

    CDR_Codec *codec = cdr->codec;
    CDR_Layout_Root *layout = codec->layout;

    for (size_t p = 0; p < layout->page_count; p++)
    {
        CDR_Layout_Page *src_page = layout->pages[p];

        float page_w = layout->doc.mcfg.width;
        float page_h = layout->doc.mcfg.height;

        CDR_Page *dst_page;
        if (p == 0) /* master page */
            dst_page = cdr_master_page_set(cdr, page_w, page_h);
        else
            dst_page = cdr_page_add(cdr, page_w, page_h);

        if (!dst_page)
            return -1;

        for (size_t l = 0; l < src_page->layer_count; l++)
        {
            CDR_Layout_Layer *src_layer = src_page->layers[l];

            const char *layer_name = NULL;
            CDR_Layer *dst_layer = cdr_layer_add(dst_page, layer_name ? layer_name : "Layer");

            dst_layer->visible = src_layer->flags.visible;
            dst_layer->locked = src_layer->flags.locked;
            if (!dst_layer)
                return -1;

            for (size_t o = 0; o < src_layer->object_count; o++)
            {
                CDR_Layout_Object *src_obj = src_layer->objects[o];

                CDR_ObjectType obj_type = cdr_map_shape_type(src_obj->loda.shape_type);

                float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
                int has_bbox = (cdr_layout_object_get_bbox(src_obj, &x, &y, &w, &h) == 0);

                switch (obj_type)
                {
                case CDR_OBJ_RECT:

                    CDR_Layout_Loda_Rect *rl = &src_obj->loda.data.rect;

                    CDR_Object *rect = cdr_rect(dst_layer, x, y,
                                                rl->geometry.width,
                                                rl->geometry.height);

                    if (!rect)
                        return -1;

                    cdr_load_document_style(rect, rl->styles, codec->color_ctx);
                    cdr_load_document_transform(rect, src_obj, page_w, page_h);

                    break;

                case CDR_OBJ_ELLIPSE:

                    CDR_Layout_Loda_Ellipse *el = &src_obj->loda.data.ellipse;
                    CDR_Object *ellipse = cdr_ellipse(dst_layer, el->geometry.width, el->geometry.height, el->geometry.start_angle, el->geometry.end_angle);
                    if (!ellipse)
                        return -1;

                    cdr_load_document_style(ellipse, el->styles, codec->color_ctx);
                    cdr_load_document_transform(ellipse, src_obj, page_w, page_h);

                    break;

                case CDR_OBJ_CURVE:

                    CDR_Layout_Loda_Curve *cl = &src_obj->loda.data.curve;
                    CDR_Object *curve = cdr_curve(dst_layer);

                    if (!curve)
                        return -1;

                    cdr_load_document_style(curve, cl->styles, codec->color_ctx);
                    cdr_load_document_transform(curve, src_obj, page_w, page_h);

                    if (cl->geometry.points)
                    {
                        for (uint32_t i = 0; i < cl->geometry.point_count; i++)
                        {
                            cdr_curve_add_node(curve, cl->geometry.points[i].x, cl->geometry.points[i].y, cl->geometry.points[i].type);
                        }
                    }

                    break;

                case CDR_OBJ_TEXT:

                    CDR_Layout_Loda_Text *tl = &src_obj->loda.data.text;
                    CDR_Layout_Txsm *tt = &src_obj->txsm;
                    CDR_Object *text = cdr_text(dst_layer, src_obj->txsm.text, 0, 0);
                    if (!text)
                        return -1;

                    CDR_JSON *character = cdr_json_get_object(tt->styles[0], "character");
                    CDR_JSON *latin = cdr_json_get_object(character, "latin");
                    const char *font_size = cdr_json_get_string(latin, "size");
                    char *font_name = cdr_json_get_string(latin, "font");

                    // printf("%d\n", cdr_string_to_int(font_size));

                    if (font_size)
                    {
                        text->data.text.font_size = cdr_string_to_int(font_size) / 3527.7778 / 4;
                    }

                    if (font_name)
                    {
                        text->data.text.font_name = font_name;
                    }

                    cdr_load_document_style(text, tl->styles, codec->color_ctx);
                    cdr_load_document_transform(text, src_obj, page_w, page_h);

                    break;

                case CDR_OBJ_BITMAP:
                    CDR_Layout_Loda_Bitmap *bl = &src_obj->loda.data.bitmap;
                    CDR_Codec_Bitmap *codec_bitmap;
                    cdr_codec_bitmap_get_by_id(codec, bl->geometry.id, &codec_bitmap);
                    CDR_Bitmap_Channel channel = cdr_get_bitmap_channel(codec_bitmap);
                    CDR_Object *bitmap = cdr_bitmap(
                        dst_layer,
                        codec_bitmap->pixels,
                        codec_bitmap->pixel_count,
                        codec_bitmap->alphas,
                        codec_bitmap->alpha_count,
                        0,
                        0,
                        bl->geometry.width,
                        bl->geometry.height,
                        channel);
                    cdr_load_document_style(bitmap, bl->styles, codec->color_ctx);
                    cdr_load_document_transform(bitmap, src_obj, page_w, page_h);

                    break;

                case CDR_OBJ_POLYGON:
                    CDR_Layout_Loda_Polygon *pl = &src_obj->loda.data.polygon;

                    CDR_Object *polygon = cdr_polygon(dst_layer, pl->setting.sides_count, pl->setting.sharpness);
                    polygon->data.polygon.param1 = pl->setting.param4;
                    polygon->data.polygon.param2 = pl->setting.param5;
                    polygon->data.polygon.param3 = pl->setting.param6;
                    polygon->data.polygon.param4 = pl->setting.param7;
                    if (!polygon)
                        return -1;

                    if (pl->geometry.points)
                    {
                        for (uint32_t i = 0; i < pl->geometry.point_count; i++)
                        {
                            cdr_polygon_add_node(polygon, pl->geometry.points[i].x, pl->geometry.points[i].y, pl->geometry.points[i].type);
                        }
                    }

                    cdr_load_document_style(polygon, pl->styles, codec->color_ctx);
                    cdr_load_document_transform(polygon, src_obj, page_w, page_h);
                    break;

                case CDR_OBJ_UNKNOWN:
                default:

                    break;
                }
            }
        }
    }

    return 0;
}
