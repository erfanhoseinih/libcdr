#ifndef CDR_COLOR_H
#define CDR_COLOR_H

#include "cdr.h"

typedef struct CDR_Context_Color_Setting CDR_Context_Color_Setting;

typedef struct {
    uint8_t r, g, b;       /* 0..255 */
} CDR_RGB;

typedef struct {
    float c, m, y, k;      /* 0..100 */
} CDR_CMYK;

typedef struct {
    float L, a, b;         /* CIELAB */
} CDR_LAB;


int cdr_hex_to_color(const char *hex, CDR_Color *out);

int cdr_parse_color_string(const char *s, CDR_Color *out );


 
/* RGB <-> CMYK */
CDR_CMYK cdr_rgb_to_cmyk(CDR_RGB rgb);
CDR_RGB  cdr_cmyk_to_rgb(CDR_CMYK cmyk);

/* RGB <-> CIELAB (sRGB, D65) */
CDR_LAB cdr_rgb_to_lab(CDR_RGB rgb);
CDR_RGB cdr_lab_to_rgb(CDR_LAB lab);

/* Conversions through RGB */
CDR_LAB  cdr_cmyk_to_lab(CDR_CMYK cmyk);
CDR_CMYK cdr_lab_to_cmyk(CDR_LAB lab);
  

#endif
