#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "cdr.h"
#include "context/context.h"
#include "color.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "io.h"
#include "utils.h"
#include "measure.h"

CDR *cdr_create(void)
{
    CDR *cdr = calloc(1, sizeof(CDR));

    if (!cdr)
        return NULL;

    cdr->version = CDR_VER_2700;

    return cdr;
}

void cdr_destroy(CDR *cdr)
{
    if (!cdr)
        return;

    cdr_close(cdr);
    free(cdr);
}

int cdr_open(CDR *cdr, const char *path)
{
    if (!path || !cdr)
        return -1;

    cdr->file = cdr_io_open(path);
    if (!cdr->file)
    {
        free(cdr);
        return -1;
    }

    cdr->file->path = strdup(path);
    cdr->file->filename = cdr_get_filename_from_path(path);

    cdr->context = cdr_init_context();

    if (!cdr->file->path)
    {
        fclose(cdr->file->fp);
        free(cdr);
        return -1;
    }

    return 0;
}

void cdr_close(CDR *cdr)
{
    if (!cdr)
        return;

    if (cdr->pages)
    {
        for (size_t i = 0; i < cdr->page_count; i++)
        {
            CDR_Page *page = &cdr->pages[i];

            for (size_t j = 0; j < page->layer_count; j++)
            {
                free(page->layers[j].objects);
                page->layers[j].objects = NULL;
            }

            free(page->layers);
            page->layers = NULL;
        }

        free(cdr->pages);
        cdr->pages = NULL;
    }
}

static const char *color_mode_name(CDR_Color_Mode mode)
{
    switch (mode)
    {
    case CDR_COLOR_MODE_UNKNOWN:
        return "unknown";

    case CDR_COLOR_MODE_RGB:
        return "rgb";

    case CDR_COLOR_MODE_CMYK:
        return "cmyk";

    default:
        return "unknown";
    }
}

static void print_color_inline(const char *name, const CDR_Color *color)
{
    if (!color)
    {
        printf(C_GRAY "%s" C_RESET "=" C_RED "NULL" C_RESET, name);
        return;
    }

    if (color->mode == CDR_COLOR_MODE_UNKNOWN)
    {
        printf(C_GRAY "%s" C_RESET "=" C_DIM "none" C_RESET, name);
        return;
    }

 

    switch (color->mode)
    {
    case CDR_COLOR_MODE_RGB:
        printf(C_BGREEN "rgb(%d, %d, %d) #%02X%02X%02X" C_RESET,
               color->r, color->g, color->b, color->r, color->g, color->b);
        break;

    case CDR_COLOR_MODE_CMYK:
        printf(C_BGREEN "cmyk(%.1f%%, %.1f%%, %.1f%%, %.1f%%)" C_RESET
                        " " C_DIM "~#%02X%02X%02X" C_RESET,
               color->c, color->m, color->y, color->k,
               color->r, color->g, color->b);
        break;

    case CDR_COLOR_MODE_CMY:
        printf(C_BGREEN "cmy(%.1f%%, %.1f%%, %.1f%%)" C_RESET
                        " " C_DIM "~#%02X%02X%02X" C_RESET,
               color->c, color->m, color->y,
               color->r, color->g, color->b);
        break;

    case CDR_COLOR_MODE_GRAY:
    case CDR_COLOR_MODE_BW:
        printf(C_BGREEN "%s(%.1f%%)" C_RESET " " C_DIM "~#%02X%02X%02X" C_RESET,
               color_mode_name(color->mode), color->gray,
               color->r, color->g, color->b);
        break;

    default:
        printf(C_BGREEN "%s" C_RESET " " C_DIM "~#%02X%02X%02X" C_RESET,
               color_mode_name(color->mode),
               color->r, color->g, color->b);
        break;
    }

    if (color->a != 255)
        printf(" " C_YELLOW "alpha" C_RESET "=%u", color->a);

    if (color->tint != 1.0f && color->tint != 0.0f)
        printf(" " C_YELLOW "tint" C_RESET "=%.2f", color->tint);
}

static void print_transform(const CDR_Transform *t, int indent)
{
    if (!t)
        return;

    print_indent(indent);

    printf(C_BBLUE "TRANSFORM" C_RESET " ");

    printf(C_CYAN "pos" C_RESET "=(" C_BGREEN "%.3f" C_RESET ", " C_BGREEN "%.3f" C_RESET ") ",
           t->x / 100000, t->y / 100000);

    printf(C_CYAN "size" C_RESET "=(" C_BGREEN "%.3f" C_RESET " x " C_BGREEN "%.3f" C_RESET ") ",
           t->w / 100000, t->h / 100000);

    printf(C_CYAN "scale" C_RESET "=(" C_YELLOW "%.3f" C_RESET ", " C_YELLOW "%.3f" C_RESET ") ",
           t->scale_x, t->scale_y);

    printf(C_CYAN "rot" C_RESET "=" C_BYELLOW "%.3f" C_RESET " ",
           t->rotation);

    printf(C_CYAN "skew" C_RESET "=(" C_YELLOW "%.3f" C_RESET ", " C_YELLOW "%.3f" C_RESET ") ",
           t->skew_x, t->skew_y);

    printf(C_CYAN "origin" C_RESET "=(" C_GRAY "%.3f" C_RESET ", " C_GRAY "%.3f" C_RESET ") ",
           t->origin_x, t->origin_y);

    // printf(C_GRAY "flags" C_RESET "=[matrix:%d decomposed:%d origin:%d identity:%d flip_x:%d flip_y:%d] ",
    //        t->has_matrix,
    //        t->has_decomposed,
    //        t->has_origin,
    //        t->is_identity,
    //        t->is_flipped_x,
    //        t->is_flipped_y);

    printf(C_CYAN "matrix" C_RESET "=(" C_GRAY "%.3f %.3f %.3f %.3f %.3f %.3f" C_RESET ")",
           t->m[0],
           t->m[1],
           t->m[2],
           t->m[3],
           t->m[4],
           t->m[5]);

    printf("\n");
}

static const char *fill_type_name(CDR_Fill_Type t)
{
    switch (t)
    {
    case CDR_FILL_NONE:
        return "none";
    case CDR_FILL_UNIFORM:
        return "uniform";
    case CDR_FILL_GRADIENT:
        return "gradient";
    default:
        return "unknown";
    }
}

static const char *gradient_kind_name(CDR_Gradient_Kind k)
{
    switch (k)
    {
    case CDR_GRAD_KIND_LINEAR:
        return "linear";
    case CDR_GRAD_KIND_ELLIPTICAL:
        return "elliptical";
    case CDR_GRAD_KIND_CONICAL:
        return "conical";
    case CDR_GRAD_KIND_RECTANGULAR:
        return "rectangular";
    default:
        return "none";
    }
}

static const char *gradient_spread_name(CDR_Gradient_Spread s)
{
    switch (s)
    {
    case CDR_GRAD_SPREAD_PAD:
        return "pad";
    case CDR_GRAD_SPREAD_MIRROR:
        return "mirror";
    case CDR_GRAD_SPREAD_REPEAT:
        return "repeat";
    case CDR_GRAD_SPREAD_REVERSE:
        return "reverse";
    default:
        return "?";
    }
}

static const char *uniform_mode_name(CDR_Fill_Uniform_Mode m)
{
    switch (m)
    {
    case CDR_Fill_UNIFORM_COLOR:
        return "color";
    case CDR_Fill_UNIFORM_PALETTE:
        return "palette";
    case CDR_Fill_UNIFORM_SPOT:
        return "spot";
    default:
        return "unknown";
    }
}

static const char *outline_type_name(CDR_Outline_Type t)
{
    switch (t)
    {
    case CDR_OUTLINE_NONE:
        return "none";
    case CDR_OUTLINE_SOLID:
        return "solid";
    case CDR_OUTLINE_DASHED:
        return "dashed";
    case CDR_OUTLINE_DOTTED:
        return "dotted";
    default:
        return "?";
    }
}

static void print_fill(const CDR_Fill *fill, int indent)
{
    if (!fill)
        return;

    print_indent(indent);

    printf(C_BBLUE "FILL" C_RESET " " C_CYAN "type" C_RESET "=" C_YELLOW "%s" C_RESET, fill_type_name(fill->type));
    printf(" " C_CYAN "opacity" C_RESET "=" C_YELLOW "%.3f" C_RESET " ",
           fill->opacity);

    if (fill->type == CDR_FILL_UNIFORM)
    {
        const CDR_Fill_Uniform *u = fill->uniform;

        print_color_inline("color", &u->color);

        if (u->source[0])
            printf(" " C_CYAN "source" C_RESET "=" C_YELLOW "%s" C_RESET, u->source);
        if (u->id[0])
            printf(" " C_CYAN "id" C_RESET "=" C_YELLOW "%s" C_RESET, u->id);
        if (u->name[0])
            printf(" " C_CYAN "name" C_RESET "=" C_YELLOW "%s" C_RESET, u->name);
        printf("\n");
    }
    else if (fill->type == CDR_FILL_GRADIENT && fill->gradient)
    {
        const CDR_Fill_Gradient *g = fill->gradient;

        print_indent(indent + 1);
        printf(C_CYAN "kind" C_RESET "=" C_YELLOW "%s" C_RESET
                      " " C_CYAN "angle" C_RESET "=" C_YELLOW "%.3f" C_RESET
                      " " C_CYAN "midpoint" C_RESET "=" C_YELLOW "%.3f" C_RESET
                      " " C_CYAN "spread" C_RESET "=" C_YELLOW "%s" C_RESET
                      " " C_CYAN "stops" C_RESET "=" C_YELLOW "%zu" C_RESET "\n",
               gradient_kind_name(g->kind), g->angle, g->midpoint,
               gradient_spread_name(g->spread), g->count);

        for (size_t i = 0; i < g->count; i++)
        {
            print_indent(indent + 2);
            printf(C_CYAN "stop %zu" C_RESET " " C_CYAN "offset" C_RESET "=" C_YELLOW "%.3f" C_RESET " ", i, g->stops[i].offset);
            print_color_inline("color", &g->stops[i].color);
            printf("\n");
        }
    }
}

static void print_outline(const CDR_Outline *outline, int indent)
{
    if (!outline)
        return;

    print_indent(indent);
    printf(C_BBLUE "OUTLINE" C_RESET " " C_CYAN "type" C_RESET "=" C_YELLOW "%s" C_RESET,
           outline_type_name(outline->type));

    printf(" ");
    print_color_inline("color", &outline->color); /* آدرس رنگ by-value */

    printf(" " C_CYAN "width" C_RESET "=" C_YELLOW "%.3f" C_RESET
           " " C_CYAN "opacity" C_RESET "=" C_YELLOW "%.3f" C_RESET "\n",
           outline->width, outline->opacity);
}

static const char *cdr_node_type_name(CDR_Node_Type type)
{
    switch (type)
    {
    case CDR_NODE_NONE:
        return "NONE";

    case CDR_NODE_START:
        return "START";

    case CDR_NODE_START_CLOSE_FLAG:
        return "START_CLOSE_FLAG";

    case CDR_NODE_START_CLOSE_DIRECT:
        return "START_CLOSE_DIRECT";

    case CDR_NODE_START_CLOSE_DUPLICATE:
        return "START_CLOSE_DUPLICATE";

    case CDR_NODE_START_CLOSE_CUSP:
        return "START_CLOSE_CUSP";

    case CDR_NODE_LINE:
        return "LINE";

    case CDR_NODE_SMOOTH:
        return "SMOOTH";

    case CDR_NODE_CUSP_DIRECT:
        return "CUSP_DIRECT";

    case CDR_NODE_BEZIER_ANCHOR:
        return "BEZIER_ANCHOR";

    case CDR_NODE_END_CLOSE_DIRECT:
        return "END_CLOSE_DIRECT";

    case CDR_NODE_END_CLOSE_DUPLICATE:
        return "END_CLOSE_DUPLICATE";

    case CDR_NODE_END_CLOSE_ANCHOR:
        return "END_CLOSE_ANCHOR";

    case CDR_NODE_ANCHOR_WITH_HANDLE:
        return "ANCHOR_WITH_HANDLE";

    case CDR_NODE_ANCHOR_WITH_HANDLE_DUP:
        return "ANCHOR_WITH_HANDLE_DUP";

    case CDR_NODE_CUSP_WITH_HANDLE:
        return "CUSP_WITH_HANDLE";

    case CDR_NODE_END_CLOSE_CUSP:
        return "END_CLOSE_CUSP";

    case CDR_NODE_BEZIER_SEGMENT:
        return "BEZIER_SEGMENT";

    case CDR_NODE_HANDLE:
        return "HANDLE";

    case CDR_NODE_HANDLE_DUP:
        return "HANDLE_DUP";

    default:
        return "UNKNOWN";
    }
}

static const char *cdr_bitmap_channel_name(CDR_Bitmap_Channel channel)
{
    switch (channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        return "GRAY";
    case CDR_BITMAP_CHANNEL_GRAYA:
        return "GRAYA";
    case CDR_BITMAP_CHANNEL_RGB:
        return "RGB";
    case CDR_BITMAP_CHANNEL_RGBA:
        return "RGBA";
    case CDR_BITMAP_CHANNEL_CMYK:
        return "CMYK";
    case CDR_BITMAP_CHANNEL_CMYKA:
        return "CMYKA";
    case CDR_BITMAP_CHANNEL_LAB:
        return "LAB";
    case CDR_BITMAP_CHANNEL_LABA:
        return "LABA";
    case CDR_BITMAP_CHANNEL_INDEXED:
        return "INDEXED";
    default:
        return "UNKNOWN";
    }
}

void cdr_read_bitmap_pixels(CDR_Bitmap bitmap)
{
    uint8_t *pixel_data = bitmap.pixels;
    uint32_t width = bitmap.width;
    uint32_t height = bitmap.height;

    printf("Reading %dx%d image:\n", width, height);
    uint32_t row_size = ((width * 3 + 3) / 4) * 4;

    for (uint32_t y = 0; y < height; y++)
    {
        uint8_t *row = pixel_data + (y * row_size);

        for (uint32_t x = 0; x < width; x++)
        {
            uint8_t r = row[x * 3 + 2];
            uint8_t g = row[x * 3 + 1];
            uint8_t b = row[x * 3 + 0];

            printf("  (%d,%d) = RGB(%d, %d, %d)\n", x, y, r, g, b);
        }
    }
}

static const char *rect_corner_name(CDR_Rect_Corner_Type t)
{
    switch (t)
    {
    case CDR_RECT_CORNER_ROUNDED:
        return "rounded";
    case CDR_RECT_CORNER_SCALLOPED:
        return "scalloped";
    case CDR_RECT_CORNER_CHAMFERED:
        return "chamfered";
    default:
        return "?";
    }
}

static void print_object(CDR_Object *obj, int indent)
{
    if (!obj)
        return;

    print_indent(indent);

    switch (obj->type)
    {
    case CDR_OBJ_RECT:
    {
        const CDR_Rect *r = &obj->data.rect;

        double w = fabs(cdr_internal_to_cm(r->width));
        double h = fabs(cdr_internal_to_cm(r->height));

        printf(C_SHAPE "RECT" C_RESET
                       " w=" C_YELLOW "%.2f cm" C_RESET
                       " h=" C_YELLOW "%.2f cm" C_RESET
                       " corner=" C_YELLOW "%s" C_RESET
                       " radius(tl,tr,br,bl)=" C_YELLOW "%.2f %.2f %.2f %.2f cm" C_RESET "\n",
               w, h,
               rect_corner_name(r->corner),
               cdr_internal_to_cm(r->tl),
               cdr_internal_to_cm(r->tr),
               cdr_internal_to_cm(r->br),
               cdr_internal_to_cm(r->bl));
    }
    break;

    case CDR_OBJ_ELLIPSE:
        printf(C_SHAPE "ELLIPSE" C_RESET
                       " width=" C_YELLOW "%d" C_RESET
                       " height=" C_YELLOW "%d" C_RESET
                       " start_angle=%d end_angle=%d\n",
               obj->data.ellipse.width,
               obj->data.ellipse.height,
               obj->data.ellipse.start_angle,
               obj->data.ellipse.end_angle);
        break;

    case CDR_OBJ_TEXT:
    {
        printf(C_SHAPE "TEXT" C_RESET " " C_WHITE "\"%s\"" C_RESET
                       " x=" C_YELLOW "%.2f" C_RESET
                       " y=" C_YELLOW "%.2f" C_RESET
                       " runs=" C_YELLOW "%zu" C_RESET "\n",
               obj->data.text.text ? obj->data.text.text : "",
               obj->data.text.x,
               obj->data.text.y,
               obj->data.text.run_count);

        for (size_t i = 0; i < obj->data.text.run_count; i++)
        {
            CDR_Text_Run *r = &obj->data.text.runs[i];

            printf("    run[%zu] " C_WHITE "\"%.*s\"" C_RESET
                   " start=" C_YELLOW "%zu" C_RESET
                   " len=" C_YELLOW "%zu" C_RESET
                   " font=" C_GREEN "\"%s\"" C_RESET
                   " size=" C_YELLOW "%.2f" C_RESET
                   " bold=%d italic=%d underline=%d strikeout=%d overline=%d weight=%d stretch=%d\n",
                   i,
                   (int)r->length, r->text ? r->text : "",
                   r->start_index,
                   r->length,
                   r->font_name ? r->font_name : "",
                   r->font_size,
                   r->bold,
                   r->italic,
                   r->underline,
                   r->strikeout,
                   r->overline,
                   r->weight,
                   r->stretch);

            if (r->text_axis_count > 0 && r->text_axes)
            {
                printf("        axes=" C_YELLOW "%zu" C_RESET "\n", r->text_axis_count);

                for (size_t a = 0; a < r->text_axis_count; a++)
                {
                    CDR_Text_Axis *ax = &r->text_axes[a];

                    printf("          [%zu] tag=" C_GREEN "\"%s\"" C_RESET
                           " (0x%08X)"
                           " flag=%d"
                           " min=" C_YELLOW "%.2f" C_RESET
                           " default=" C_YELLOW "%.2f" C_RESET
                           " max=" C_YELLOW "%.2f" C_RESET
                           " current=" C_YELLOW "%.2f" C_RESET "\n",
                           a,
                           ax->tag_str,
                           ax->tag,
                           ax->flag,
                           ax->min_value,
                           ax->default_value,
                           ax->max_value,
                           ax->current_value);
                }
            }
        }
        break;
    }

    case CDR_OBJ_BITMAP:
        printf(C_SHAPE "BITMAP" C_RESET
                       " size=" C_YELLOW "%zu" C_RESET
                       " x=%.2f y=%.2f pixel_width=%d pixel_height=%d display_width=%d display_height=%d"
                       " channel="
                       "%s" C_RESET "\n",
               obj->data.bitmap.pixel_count + obj->data.bitmap.alpha_count,
               obj->data.bitmap.x,
               obj->data.bitmap.y,
               obj->data.bitmap.width,
               obj->data.bitmap.height,
               obj->data.bitmap.display_width,
               obj->data.bitmap.display_height,
               cdr_bitmap_channel_name(obj->data.bitmap.channel));

        // for (size_t j = 0; j < obj->data.bitmap.size; j++)
        // {
        //     printf("%02X ", obj->data.bitmap.data[j]);
        //     if ((j + 1) % 16 == 0)
        //         printf("\n");
        // }

        // cdr_read_bitmap_pixels(obj->data.bitmap);

        break;

    case CDR_OBJ_CURVE:
        printf(C_SHAPE "CURVE" C_RESET
                       " nodes=" C_YELLOW "%zu" C_RESET
                       " segments=" C_YELLOW "%zu" C_RESET
                       " closed=%d\n",
               obj->data.curve.node_count,
               obj->data.curve.segment_count,
               obj->data.curve.closed);

        for (size_t i = 0; i < obj->data.curve.node_count; i++)
        {
            const CDR_Node *node = &obj->data.curve.nodes[i];

            print_indent(indent + 2);
            printf(C_GRAY "NODE[%zu]" C_RESET
                          " x=" C_YELLOW "%.2f" C_RESET
                          " y=" C_YELLOW "%.2f" C_RESET
                          " type=%s"
                          " type_hex=" C_MAGENTA "0x%X" C_RESET "\n",
                   i,
                   node->x,
                   node->y,
                   cdr_node_type_name(node->type),
                   node->type);
        }

        for (size_t i = 0; i < obj->data.curve.segment_count; i++)
        {
            const CDR_Segment *segment = &obj->data.curve.segments[i];

            print_indent(indent + 2);
            printf(C_GRAY "SEGMENT[%zu]" C_RESET
                          " start=%d end=%d\n",
                   i,
                   segment->start_node,
                   segment->end_node);
        }

        break;

    case CDR_OBJ_POLYGON:
        printf(C_SHAPE "POLYGON" C_RESET
                       " sides_count=" C_YELLOW "%d" C_RESET
                       " sharpness=" C_YELLOW "%d" C_RESET "\n",
               obj->data.polygon.sides_count,
               obj->data.polygon.sharpness);

        for (size_t i = 0; i < obj->data.polygon.node_count; i++)
        {
            const CDR_Node *node = &obj->data.polygon.nodes[i];

            print_indent(indent + 2);
            printf(C_GRAY "NODE[%zu]" C_RESET
                          " x=" C_YELLOW "%.2f" C_RESET
                          " y=" C_YELLOW "%.2f" C_RESET
                          " type=%d type_hex=" C_MAGENTA "0x%X" C_RESET "\n",
                   i,
                   node->x,
                   node->y,
                   node->type,
                   node->type);
        }

        break;

    case CDR_OBJ_TABLE:
        printf(C_SHAPE "TABLE" C_RESET
                       " cx=" C_YELLOW "%.2f" C_RESET "\n",
               obj->data.table.num);

        break;

    default:
        printf(C_BRED "UNKNOWN OBJECT" C_RESET
                      " type=" C_RED "%d" C_RESET "\n",
               obj->type);
        break;
    }

    print_fill(&obj->fill, indent + 1);
    print_outline(&obj->outline, indent + 1);
    print_transform(&obj->transform, indent + 1);
}

CDR_Color_Mode cdr_color_mode_from_raw(int raw)
{
    switch (raw)
    {
    case 0x00:
        return CDR_COLOR_MODE_CMYK;
    case 0x02:
        return CDR_COLOR_MODE_CMY;
    case 0x03:
        return CDR_COLOR_MODE_RGB;
    case 0x04:
        return CDR_COLOR_MODE_HSB;
    case 0x05:
        return CDR_COLOR_MODE_HLS;
    case 0x06:
        return CDR_COLOR_MODE_BW;
    case 0x07:
        return CDR_COLOR_MODE_GRAY;
    case 0x09:
        return CDR_COLOR_MODE_LAB;
    case 0x0C:
        return CDR_COLOR_MODE_YIQ;
    default:
        return CDR_COLOR_MODE_UNKNOWN;
    }
}

void cdr_print(CDR *cdr)
{
    if (!cdr)
    {
        printf(C_BRED "CDR: NULL" C_RESET "\n");
        return;
    }

    printf("\n");
    printf(C_BCYAN "╔══════════════════════════════════════╗\n" C_RESET);
    printf(C_BCYAN "║            CDR Document              ║\n" C_RESET);
    printf(C_BCYAN "╚══════════════════════════════════════╝\n" C_RESET);

    printf(C_CYAN "filename" C_RESET ": " C_WHITE "%s" C_RESET "\n", cdr->file->filename);
    printf(C_CYAN "Path" C_RESET ": " C_GRAY "%s" C_RESET "\n", cdr->file->path);
    printf(C_CYAN "Version" C_RESET ": " C_YELLOW "%d" C_RESET "\n", cdr->version);
    printf(C_CYAN "Pages" C_RESET ": " C_YELLOW "%zu" C_RESET "\n", cdr->page_count);

    printf("\n");

    for (size_t i = 0; i < cdr->page_count; i++)
    {
        CDR_Page *page = &cdr->pages[i];

        print_indent(1);

        printf(C_BBLUE "Page %zu" C_RESET
                       " (" C_YELLOW "%.2f" C_RESET
                       " x " C_YELLOW "%.2f" C_RESET ")\n",
               i,
               page->width,
               page->height);

        for (size_t j = 0; j < page->layer_count; j++)
        {
            CDR_Layer *layer = &page->layers[j];

            print_indent(2);

            printf(C_BMAG "Layer %zu" C_RESET
                          " " C_WHITE "\"%s\"" C_RESET
                          " visible=%s%d%s"
                          " locked=%s%d%s\n",
                   j,
                   layer->name ? layer->name : "",
                   layer->visible ? C_BGREEN : C_BRED,
                   layer->visible,
                   C_RESET,
                   layer->locked ? C_BRED : C_BGREEN,
                   layer->locked,
                   C_RESET);

            for (size_t k = 0; k < layer->object_count; k++)
            {
                print_object(&layer->objects[k], 3);
            }
        }

        printf("\n");
    }
}
