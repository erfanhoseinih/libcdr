/* font_axes.c */
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cdr/font.h"

static void cdr_font_axis_tag_decode(uint32_t tag_num, char out[5])
{
    out[0] = (char)((tag_num >> 24) & 0xFF);
    out[1] = (char)((tag_num >> 16) & 0xFF);
    out[2] = (char)((tag_num >> 8) & 0xFF);
    out[3] = (char)(tag_num & 0xFF);
    out[4] = '\0';
}

int cdr_font_axes_parse(const char *raw, CDR_Text_Axis **out_axes)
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

            /* بعد — swap شد بین min و current بر اساس مشاهده‌ی تجربی */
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