
#include "builder.h"
#include "builder_common.h"
#include "builder_style.h"

CDR_Object *cdr_builder_text(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);

    CDR_Context_Loda_Text *tl = &src_obj->loda.data.text;
    CDR_Context_Txsm *tt = &src_obj->txsm;

    CDR_Object *text_obj = cdr_text(
        dst_layer,
        src_obj->txsm.text,
        0,
        0);

    if (!text_obj)
        return NULL;

    CDR_Text *text = &text_obj->data.text;

    // cdr_json_print(tl->styles);

    CDR_JSON *character_tl =
        cdr_json_get_object(tl->styles, "character");

    CDR_JSON *fill_tl =
        cdr_json_get_object(character_tl, "fill");

    CDR_JSON *character =
        cdr_json_get_object(tt->styles[0], "character");

    CDR_JSON *latin =
        cdr_json_get_object(character, "latin");

    const char *font_axes_raw =
        cdr_json_get_string(latin, "font_axes");

    CDR_Text_Axis *font_axes = NULL;
    int font_axis_count = 0;

    if (font_axes_raw)
    {
        font_axis_count = cdr_font_axes_parse(font_axes_raw, &font_axes);

        if (font_axis_count < 0)
        {
            /* پارس شکست خورد، ادامه بده بدون axes */
            font_axes = NULL;
            font_axis_count = 0;
        }
    }

    text->runs[0].text_axes = font_axes;
    text->runs[0].text_axis_count = (size_t)font_axis_count;

    for (int i = 0; i < font_axis_count; i++)
    {
        CDR_Text_Axis *ax = &font_axes[i];

        switch (ax->tag)
        {
        case 0x77676874u: /* 0x77676874 */
            text->runs[0].weight = (int)ax->current_value;
            break;

        case 0x77647468u: /* 0x77647468 */
            text->runs[0].stretch = ax->current_value; /* یا width_percent بسته به تعریف struct */
            break;

        default:
            break;
        }
    }

    // printf("font_axes  %s\n", font_axes_raw);

    CDR_Text_Style style = {0};

    CDR_Fill_Style fill =
        cdr_get_fill_style(
            tl->styles,
            context->color);

    if (fill.enabled)
    {
        cdr_set_fill(text_obj, &fill.color);
    }
    else
    {
        cdr_set_no_fill(text_obj);
    }

    style.fill_color = fill.color;

    text->runs[0].fill_color = fill.color;
    // printf("run %d %d %d\n", style.fill_color.r, style.fill_color.g, style.fill_color.b);
    const char *font_size = cdr_json_get_string(latin, "size");

    if (font_size)
    {
        style.mask |= CDR_STYLE_FONT_SIZE;

        style.font_size = cdr_string_to_int(font_size) / 3527.7778 / 4;
    }

    const char *font_name =
        cdr_json_get_string(latin, "font");

    if (font_name)
    {
        style.mask |= CDR_STYLE_FONT_NAME;

        style.font_name = font_name;
    }

    int bold =
        cdr_json_get_bool(latin, "bold");

    if (bold)
    {
        style.mask |= CDR_STYLE_BOLD;
        style.bold = bold;
    }

    int italic =
        cdr_json_get_bool(latin, "italic");

    if (italic)
    {
        style.mask |= CDR_STYLE_ITALIC;
        style.italic = italic;
    }

    cdr_text_set_style_range(
        text,
        0,
        strlen(text->text),
        &style);

    if (!text_obj)
        return NULL;

    return text_obj;
}