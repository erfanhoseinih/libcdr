
#ifndef CDR_BUILDER_BITMAP_H
#define CDR_BUILDER_BITMAP_H

#include <stdio.h>
#include <stdint.h>

#include "cdr.h"
#include "context/context.h"

 
CDR_Object *cdr_builder_bitmap(CDR_Context_Object *src_obj, CDR_Layer *dst_layer ,CDR_Context *context);

#endif