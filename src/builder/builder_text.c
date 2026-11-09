
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cdr/font.h"

#include "builder.h"
#include "builder_common.h"
#include "builder_style.h"

static void cdr_font_axis_tag_decode(uint32_t tag_num, char out[5])
{
    out[0] = (char)((tag_num >> 24) & 0xFF);
    out[1] = (char)((tag_num >> 16) & 0xFF);
    out[2] = (char)((tag_num >> 8) & 0xFF);
    out[3] = (char)(tag_num & 0xFF);
    out[4] = '\0';
}

int cdr_font_axes_decode(const char *raw, CDR_Text_Axis **out_axes)
{
    if (!raw || !out_axes)
        return -1;

    *out_axes = NULL;

    CDR_Text_Axis *axes = calloc(CDR_FONT_AXIS_MAX_HINT, sizeof(CDR_Text_Axis));
    if (!axes)
        return -1;

    int count = 0;
    const char *p = raw;
    int expect_tag_only = 1;

    while (*p && count < CDR_FONT_AXIS_MAX_HINT)
    {
        if (*p != '<')
        {
            free(axes);
            return -1;
        }
        p++;

        char len_buf[16];
        int li = 0;
        while (*p && *p != '>' && li < (int)sizeof(len_buf) - 1)
            len_buf[li++] = *p++;
        len_buf[li] = '\0';

        if (*p != '>')
        {
            free(axes);
            return -1;
        }
        p++;

        int len = atoi(len_buf);
        if (len <= 0)
        {
            free(axes);
            return -1;
        }

        char *token = malloc((size_t)len + 1);
        if (!token)
        {
            free(axes);
            return -1;
        }
        memcpy(token, p, (size_t)len);
        token[len] = '\0';
        p += len;

        if (!expect_tag_only)
        {
            CDR_Text_Axis *axis = &axes[count];

            char *cursor = token;
            uint32_t tag_num = (uint32_t)strtoul(cursor, &cursor, 10);
            axis->tag = tag_num;
            cdr_font_axis_tag_decode(tag_num, axis->tag_str);

            double values[6];
            int vcount = 0;
            while (*cursor && vcount < 6)
            {
                while (*cursor == ' ')
                    cursor++;
                if (!*cursor)
                    break;
                char *end;
                double val = strtod(cursor, &end);
                if (end == cursor)
                    break;
                values[vcount++] = val;
                cursor = end;
            }

            if (vcount >= 5)
            {
                axis->flag = (int)values[0];
                axis->current_value = values[1];
                axis->default_value = values[2];
                axis->max_value = values[3];
                axis->min_value = values[4];
            }

            count++;
        }

        free(token);
        expect_tag_only = !expect_tag_only;
    }

    *out_axes = axes;
    return count;
}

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
    CDR_Text_Style style = {0};

    // cdr_json_print(tl->styles);

    if (tt->styles)
    {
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
            font_axis_count = cdr_font_axes_decode(font_axes_raw, &font_axes);

            if (font_axis_count < 0)
            {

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
                text->runs[0].stretch = ax->current_value;
                break;

            default:
                break;
            }
        }

        // printf("font_axes  %s\n", font_axes_raw);

        CDR_Fill_Style fill =
            cdr_get_fill_style(
                tl->styles,
                context->resources.color);

        if (fill.enabled)
        {
            // cdr_set_fill(text_obj, &fill.color);
        }
        else
        {
            // cdr_set_no_fill(text_obj);
        }

        style.fill_color = fill.color;

        text->runs[0].fill_color = fill.color;
        // printf("run %d %d %d\n", style.fill_color.r, style.fill_color.g, style.fill_color.b);
        const char *font_size = cdr_json_get_string(latin, "size");

        if (font_size)
        {
            style.mask |= CDR_TEXT_STYLE_FONT_SIZE;

            style.font_size = cdr_string_to_int(font_size) / 3527.7778 / 4;
        }

        const char *font_name =
            cdr_json_get_string(latin, "font");

        if (font_name)
        {
            style.mask |= CDR_TEXT_STYLE_FONT_NAME;

            style.font_name = font_name;
        }

        int bold =
            cdr_json_get_bool(latin, "bold");

        if (bold)
        {
            style.mask |= CDR_TEXT_STYLE_BOLD;
            style.bold = bold;
        }

        int italic =
            cdr_json_get_bool(latin, "italic");

        if (italic)
        {
            style.mask |= CDR_TEXT_STYLE_ITALIC;
            style.italic = italic;
        }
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