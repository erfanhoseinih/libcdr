#ifndef CDR_COLOR_H
#define CDR_COLOR_H

#include "cdr.h"
 
typedef struct CDR_Context_Color_Setting CDR_Context_Color_Setting;



int cdr_hex_to_color(const char *hex, CDR_Color *out);

int cdr_parse_color_string(const char *s, CDR_Color *out, CDR_Context_Color_Setting *color_ctx);

#endif
