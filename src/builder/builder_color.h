/* builder_color.h */
#ifndef CDR_BUILDER_COLOR_H
#define CDR_BUILDER_COLOR_H

#include "context/context.h"
 
int cdr_builder_color_init(CDR_Context_Color_Setting *color);
 
void cdr_color_free(CDR_Context_Color_Setting *color);

#endif