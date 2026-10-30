#ifndef CDR_PAGE_H
#define CDR_PAGE_H

#include "layer.h"

typedef struct CDR CDR;

typedef struct CDR_Page
{
    int index;

    float width;
    float height;

    size_t layer_count;
    CDR_Layer *layers;

} CDR_Page;


CDR_Page *cdr_master_page_set(CDR *cdr, float width, float height);

CDR_Page *cdr_page_add(CDR *cdr, float width, float height);


#endif