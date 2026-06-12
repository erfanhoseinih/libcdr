#ifndef CDR_COLOR_H
#define CDR_COLOR_H

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        CDR_PAINT_NONE = 0,
        CDR_PAINT_SOLID,
        CDR_PAINT_LINEAR_GRADIENT,
        CDR_PAINT_RADIAL_GRADIENT,
        CDR_PAINT_PATTERN,
        CDR_PAINT_UNKNOWN
    } CDR_PaintType;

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
        char rgb_profile[64];
        char cmyk_profile[64];
        char grayscale_profile[64];

        CDR_ColorModel document_model;

        char rendering_intent[32];

        int has_rgb_objects;
        int has_cmyk_objects;
        int has_grayscale_objects;
    } CDR_ColorContext;

    typedef struct
    {
        CDR_PaintType type;

        /*
         * Converted/renderable color.
         * SVG/exporter should use these values.
         */
        unsigned char r;
        unsigned char g;
        unsigned char b;
        unsigned char a;

        /*
         * Original/source color model from CDR.
         */
        CDR_ColorModel source_model;

        /*
         * Original CMYK values, normally 0..100.
         */
        float c;
        float m;
        float y;
        float k;

        /*
         * Original RGB values, normally 0..255 or normalized depending on parser.
         */
        float src_r;
        float src_g;
        float src_b;

        /*
         * Original grayscale value, normally 0..100.
         */
        float gray;

        /*
         * Tint/shade/extra factor from Corel color string.
         * For strings like:
         * CMYK,USER,0,0,0,100,100,...
         * this is usually 100.
         */
        float tint;

        /*
         * Metadata from original color definition.
         */
        char source[16]; /* e.g. "USER" */
        char id[64];     /* GUID */
        char name[64];   /* spot/named color if available */

    } CDR_Color;

#ifdef __cplusplus
}
#endif

int cdr_hex_to_color(const char *hex, CDR_Color *out);

#endif
