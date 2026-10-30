/* builder_color.h */
#ifndef CDR_BUILDER_COLOR_H
#define CDR_BUILDER_COLOR_H
#include "context/context.h"

/* از بایت‌های نگه‌داشته‌شده engine می‌سازد؛ اگر بایتی نبود fallback. 0 = موفق */
int cdr_builder_color_init(CDR_Context_Color_Setting *color);

/* engineها و بافرهای خام را آزاد می‌کند؛ از cdr_resources_free صدا زده شود */
void cdr_color_free(CDR_Context_Color_Setting *color);

#endif