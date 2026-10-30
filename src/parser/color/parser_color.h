#ifndef CDR_PARSER_COLOR_H
#define CDR_PARSER_COLOR_H

#include "context/context.h"

/*
 * پروفایل ICC (CMYK) را از ZIP می‌خواند و در context->resources.color می‌گذارد.
 * بازگشت: 0 = موفق (یا پروفایل اختیاری نبود و fallback گذاشته شد)، <0 = خطای واقعی
 */
int cdr_parser_color(CDR_Context *context);

/* آزادسازی engineها؛ از cdr_resources_free صدا زده شود */
void cdr_color_free(CDR_Context_Color_Setting *color);

#endif