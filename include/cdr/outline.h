
#ifndef CDR_OUTLINE_H
#define CDR_OUTLINE_H

#include <stddef.h>
#include <stdint.h>

typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_OUTLINE_NONE = 0,
    CDR_OUTLINE_SOLID,
    CDR_OUTLINE_DASHED,
    CDR_OUTLINE_DOTTED
} CDR_Outline_Type;

typedef struct CDR_Outline
{
    CDR_Outline_Type type;
    CDR_Color color;
    float width;
    float opacity;

} CDR_Outline;



void cdr_set_outline(
    CDR_Object *obj,
    const CDR_Color *color,
    float width);

void cdr_set_no_outline(CDR_Object *obj);

void cdr_set_outline_opacity(CDR_Object *obj, float opacity);

#endif /* CDR_OUTLINE_H */