#include "cdr/object.h"
#include "cdr/outline.h"

static float clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

void cdr_set_outline(CDR_Object *obj, const CDR_Color *color, float width)
{
    if (!obj || !color)
        return;

    if (width <= 0.0f)
    {
        cdr_set_no_outline(obj);
        return;
    }

    obj->outline.type = CDR_OUTLINE_SOLID;
    obj->outline.color = *color;
    obj->outline.width = width;
 
}

void cdr_set_no_outline(CDR_Object *obj)
{
    if (!obj)
        return;

    obj->outline.type = CDR_OUTLINE_NONE;
    obj->outline.color = cdr_color_none();
    obj->outline.width = 0.0f;
 
}

void cdr_set_outline_opacity(CDR_Object *obj, float opacity)
{
    if (!obj)
        return;

    obj->outline.opacity = clamp01(opacity);
}