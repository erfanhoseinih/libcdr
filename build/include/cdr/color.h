#ifndef CDR_COLOR_H
#define CDR_COLOR_H

#include <stdint.h>

typedef struct CDR_Color_Engine CDR_Color_Engine; 

typedef enum
{
    CDR_COLOR_MODE_UNKNOWN = -1,
    CDR_COLOR_MODE_CMYK,
    CDR_COLOR_MODE_CMY,
    CDR_COLOR_MODE_RGB,
    CDR_COLOR_MODE_HSB,
    CDR_COLOR_MODE_HLS,
    CDR_COLOR_MODE_BW,
    CDR_COLOR_MODE_GRAY,
    CDR_COLOR_MODE_LAB,
    CDR_COLOR_MODE_YIQ
} CDR_Color_Mode;
 
typedef struct CDR_Color
{
    CDR_Color_Mode mode;

    union
    {
        float v[4];

        struct { float c, m, y, k; };
        struct { float src_r, src_g, src_b; };
        struct { float h, s, br; };
        struct { float hls_h, l, hls_s; };
        struct { float L, lab_a, lab_b; };
        struct { float yiq_y, yiq_i, yiq_q; };
        struct { float gray; };
    };

    uint8_t r, g, b, a;
    float tint;
} CDR_Color;

 
CDR_Color cdr_color_none(void);
CDR_Color cdr_color_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
CDR_Color cdr_color_cmyk(float c, float m, float y, float k);
CDR_Color cdr_color_cmy(float c, float m, float y);
CDR_Color cdr_color_gray(float gray);
CDR_Color cdr_color_hsb(float h, float s, float b);
CDR_Color cdr_color_hls(float h, float l, float s);
CDR_Color cdr_color_lab(float L, float a, float b);
CDR_Color cdr_color_yiq(float y, float i, float q);

int cdr_color_from_hex(const char *hex, CDR_Color *out);  
int cdr_color_parse(const char *s, CDR_Color *out);      

 
CDR_Color cdr_color_to_mode(const CDR_Color *src, CDR_Color_Mode mode);

 
int cdr_color_is_none(const CDR_Color *c);
const char *cdr_color_mode_name(CDR_Color_Mode mode);
void cdr_color_print(const CDR_Color *c);

void cdr_color_resolve(CDR_Color *c, CDR_Color_Engine *engine);

#endif