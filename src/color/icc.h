#ifndef CDR_ICC_H
#define CDR_ICC_H

#include <stddef.h>
#include <lcms2.h>

#include "color.h"

typedef struct CDR_Color_Engine
{
    char grayscale_profile[64];

    CDR_Color_Mode color_mode;

    char rendering_intent[32];

    int has_rgb_objects;
    int has_cmyk_objects;
    int has_grayscale_objects;

    cmsHPROFILE cmyk_profile;
    cmsHPROFILE rgb_profile;
    cmsHTRANSFORM transform;
    int using_icc;
} CDR_Color_Engine;

CDR_Color_Engine *cdr_icc_init(const unsigned char *icc_data, size_t icc_size);

int cdr_icc_is_using_icc(const CDR_Color_Engine *engine);

void cdr_icc_cmyk_to_rgb(CDR_Color_Engine *engine,
                         float c, float m, float y, float k,
                         uint8_t *r, uint8_t *g, uint8_t *b);

void cdr_icc_destroy(CDR_Color_Engine *engine);

void cdr_icc_cmyk_to_cmyk(
    CDR_Color_Engine *engine,
    float c, float m, float y, float k,
    float *out_c, float *out_m,
    float *out_y, float *out_k);

CDR_Color_Engine * cdr_icc_init_from_file(const char *path);


CDR_Color_Engine *cdr_icc_init_default(void);

#endif /* CDR_ICC_H */