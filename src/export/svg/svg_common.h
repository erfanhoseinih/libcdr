
#ifndef CDR_SVG_COMMON_H
#define CDR_SVG_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include "context/context.h"
#include "cdr.h"

extern double g_page_w;
extern double g_page_h;

typedef struct
{
    unsigned char *data;
    size_t size;
    size_t capacity;
} memory_buffer;


double svg_unit(double v);
void write_svg_style(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting *color_profile,bool closed);
void write_svg_transform(FILE *f, CDR_Object *obj);

#endif