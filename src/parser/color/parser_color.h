#ifndef CDR_PARSER_COLOR_H
#define CDR_PARSER_COLOR_H

#include "context/context.h"

 
int cdr_parser_color(CDR_Context *context);
 
void cdr_color_free(CDR_Context_Color_Setting *color);

#endif