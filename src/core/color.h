#ifndef CDR_COLOR_H
#define CDR_COLOR_H

#include "cdr.h"

int cdr_hex_to_color(const char *hex, CDR_Color *out);

int cdr_parse_color_string(const char *s, CDR_Color *out, CDR_ColorContext *color_ctx);

#endif
