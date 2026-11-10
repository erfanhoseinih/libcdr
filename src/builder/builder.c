

#include <stdlib.h>
#include <math.h>
#include "cdr.h"

#include "utils.h"
#include "context/context.h"
#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"
#include "transform.h"

#include "builder.h"
#include "builder_common.h"
#include "builder_common_shape.h"
#include "builder_bitmap.h"
#include "builder_curve.h"
#include "builder_ellipse.h"
#include "builder_polygon.h"
#include "builder_rect.h"
#include "builder_style.h"
#include "builder_text.h"
#include "builder_color.h"

int cdr_builder(CDR *cdr)
{
    if (!cdr || !cdr->context || !cdr->context->root)
        return -1;

    CDR_Context *context = cdr->context;
    CDR_Context_Root *root = context->root;
    CDR_Context_Color_Setting *color = context->resources.color;

    if (cdr_builder_color_init(color) != 0)
    {
        printf("icc profile color not found!\n");
    }

    for (size_t p = 0; p < root->page_count; p++)
    {
        CDR_Context_Page *src_page = root->pages[p];

        float page_w = root->doc.mcfg.width;
        float page_h = root->doc.mcfg.height;

        CDR_Page *dst_page;
        if (p == 0) /* master page */
            dst_page = cdr_master_page_set(cdr, page_w, page_h);
        else
            dst_page = cdr_page_add(cdr, page_w, page_h);

        if (!dst_page)
            return -1;

        for (size_t l = 0; l < src_page->layer_count; l++)
        {
            CDR_Context_Layer *src_layer = src_page->layers[l];

            const char *layer_name = NULL;
            CDR_Layer *dst_layer = cdr_layer_add(dst_page, layer_name ? layer_name : "Layer");

            dst_layer->visible = src_layer->flags.visible;
            dst_layer->locked = src_layer->flags.locked;
            if (!dst_layer)
                return -1;

            for (size_t o = 0; o < src_layer->object_count; o++)
            {
                CDR_Context_Object *src_obj = src_layer->objects[o];

                CDR_ObjectType obj_type = cdr_builder_map_shape_type(src_obj->loda.shape_type);

                CDR_Object *dst_obj = NULL;

                switch (obj_type)
                {
                case CDR_OBJ_RECT:
                    dst_obj = cdr_builder_rect(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_ELLIPSE:
                    dst_obj = cdr_builder_ellipse(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_CURVE:
                    dst_obj = cdr_builder_curve(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_TEXT:
                    dst_obj = cdr_builder_text(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_BITMAP:
                    dst_obj = cdr_builder_bitmap(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_POLYGON:
                    dst_obj = cdr_builder_polygon(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_COMMON_SHAPE:
                    dst_obj = cdr_builder_common_shape(src_obj, dst_layer, context);
                    break;
                case CDR_OBJ_UNKNOWN:
                default:
                    break;
                }

                if (!dst_obj)
                    continue;

                cdr_builder_style(dst_obj,
                                  src_obj,
                                  context->resources.color,
                                  obj_type,
                                  root->doc.filt,
                                  root->doc.otlt,
                                  context->version);
                cdr_builder_transform(dst_obj, src_obj, page_w, page_h);
            }
        }
    }

    return 0;
}
