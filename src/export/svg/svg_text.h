

#ifndef CDR_SVG_TEXT_H
#define CDR_SVG_TEXT_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include "context/context.h"
#include "cdr.h"

void svg_write_text(FILE *f, CDR_Object *obj, CDR_Context_Color_Setting * color_profile,CDR_Version version);

#endif