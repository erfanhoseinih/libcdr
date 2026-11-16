#ifndef CDR_TEXT_H
#define CDR_TEXT_H

#include <stddef.h>
#include <stdint.h>
#include "color.h"
 
typedef struct CDR_Layer CDR_Layer;
typedef struct CDR_Object CDR_Object;
typedef struct CDR_Font CDR_Font;
 
typedef enum
{
    CDR_TEXT_STYLE_BOLD = 1 << 0,
    CDR_TEXT_STYLE_ITALIC = 1 << 1,
    CDR_TEXT_STYLE_UNDERLINE = 1 << 2,
    CDR_TEXT_STYLE_STRIKEOUT = 1 << 3,
    CDR_TEXT_STYLE_OVERLINE = 1 << 4,
    CDR_TEXT_STYLE_WEIGHT = 1 << 5,
    CDR_TEXT_STYLE_FONT_SIZE = 1 << 6,
    CDR_TEXT_STYLE_FONT_NAME = 1 << 7,
    CDR_TEXT_STYLE_FILL_COLOR = 1 << 8,
    CDR_TEXT_STYLE_H_SHIFT = 1 << 9,
    CDR_TEXT_STYLE_V_SHIFT = 1 << 10
} CDR_Text_Style_Mask;

typedef struct
{
    unsigned int mask;
    int bold, italic, underline, strikeout, overline;
    int weight;
    float font_size;
    const char *font_name;
    CDR_Color fill_color;
    float h_shift, v_shift;
} CDR_Text_Style;

typedef struct CDR_Text_Axis
{
    uint32_t tag;
    char tag_str[5];
    int flag;
    double current_value, min_value, max_value, default_value;
} CDR_Text_Axis;

typedef struct
{
    char *text;
    size_t start_index;
    size_t length;
    char *font_name;
    float font_size;
    int bold, italic, underline, strikeout, overline;
    int weight;
    int stretch;
    float h_shift, v_shift;
    CDR_Color fill_color;
    CDR_Text_Axis *text_axes;
    size_t text_axis_count;
    CDR_Font *font;
} CDR_Text_Run;

typedef struct CDR_Text
{
    char *text;
    CDR_Text_Run *runs;
    size_t run_count;
    float x, y;
} CDR_Text;

CDR_Object *cdr_text(CDR_Layer *layer, const char *text, float x, float y);
int cdr_text_set_style_range(CDR_Text *t, size_t start, size_t length,
                             const CDR_Text_Style *style);
void cdr_text_free(CDR_Text *t);

#endif