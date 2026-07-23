#ifndef CDR_ICC_H
#define CDR_ICC_H

#include <stddef.h>
#include <lcms2.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        CDR_COLOR_MODEL_UNKNOWN = 0,
        CDR_COLOR_MODEL_RGB,
        CDR_COLOR_MODEL_CMYK,
        CDR_COLOR_MODEL_GRAYSCALE,
        CDR_COLOR_MODEL_SPOT,
        CDR_COLOR_MODEL_LAB
    } CDR_ColorModel;

    typedef struct
    {
        // char rgb_profile[64];
        // char cmyk_profile[64];
        char grayscale_profile[64];

        CDR_ColorModel document_model;

        char rendering_intent[32];

        int has_rgb_objects;
        int has_cmyk_objects;
        int has_grayscale_objects;

        cmsHPROFILE cmyk_profile;
        cmsHPROFILE rgb_profile;
        cmsHTRANSFORM transform;
        int using_icc;
    } CDR_ColorContext;

    CDR_ColorContext *cdr_icc_init(const unsigned char *icc_data, size_t icc_size);

    int cdr_icc_is_using_icc(const CDR_ColorContext *ctx);

    void cdr_icc_cmyk_to_rgb(CDR_ColorContext *ctx,
                             float c, float m, float y, float k,
                             unsigned char *r, unsigned char *g, unsigned char *b);

    void cdr_icc_destroy(CDR_ColorContext *ctx);

#ifdef __cplusplus
}
#endif

#endif /* CDR_ICC_H */