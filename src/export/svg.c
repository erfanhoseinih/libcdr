#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>

#include "font.h"
#include "cdr.h"
#include "measure.h"
#include "image/png_write.h"

typedef struct
{
    unsigned char *data;
    size_t size;
    size_t capacity;
} memory_buffer;

double svg_x;
double svg_y;

static double g_page_h, g_page_w;

static inline double svg_unit(double v)
{
    return (v / 10000);
}

static void write_svg_style(FILE *f, CDR_Object *obj)
{
    // Fill
    if (obj->style.fill.type == CDR_PAINT_NONE)
    {
        fprintf(f, "fill=\"none\" ");
    }
    else
    {
        fprintf(f, "fill=\"rgb(%d,%d,%d)\" fill-opacity=\"%f\" ",
                obj->style.fill.r, obj->style.fill.g, obj->style.fill.b,
                obj->style.fill_opacity > 0 ? obj->style.fill_opacity : 1.0);
    }

    // Stroke
    if (obj->style.stroke.type == CDR_PAINT_NONE || obj->style.stroke_width <= 0)
    {
        fprintf(f, "stroke=\"none\" ");
    }
    else
    {
        fprintf(f, "stroke=\"rgb(%d,%d,%d)\" stroke-width=\"%f\" stroke-opacity=\"%f\" ",
                obj->style.stroke.r, obj->style.stroke.g, obj->style.stroke.b,
                (obj->style.stroke_width / 10000),
                obj->style.stroke_opacity > 0 ? obj->style.stroke_opacity : 1.0);
    }
}

static void write_svg_transform(FILE *f, CDR_Object *obj)
{
    int wrote = 0;

    // if (obj->transform.translate_x != 0 || obj->transform.translate_y != 0)
    // {
    //     fprintf(f, "translate(%f,%f)",
    //             svg_unit(obj->transform.translate_x),
    //             svg_unit(obj->transform.translate_y));
    //     wrote = 1;
    // }

    // if (obj->transform.scale_x != 1.0 || obj->transform.scale_y != 1.0)
    // {
    //     if (wrote) fprintf(f, " ");
    //     fprintf(f, "transform=\"scale(%f,%f)\" ",
    //             obj->transform.scale_x,
    //             obj->transform.scale_y);

    //     wrote = 1;
    // }

    if (obj->transform.rotation != 0)
    {
        if (wrote)
            fprintf(f, " ");
        fprintf(f, "rotate(%f)", obj->transform.rotation);
        wrote = 1;
    }

    if (wrote)
        fprintf(f, " ");
}

static void write_svg_run_style(
    FILE *f,
    const CDR_Text_Run *run)
{
    
    fprintf(
        f,
        "fill=\"rgb(%d,%d,%d)\" ",
        run->fill_color.r,
        run->fill_color.g,
        run->fill_color.b
    );


    if (run->bold)
    {
        fprintf(
            f,
            "font-weight=\"bold\" "
        );
    }


    if (run->italic)
    {
        fprintf(
            f,
            "font-style=\"italic\" "
        );
    }

}

static double svg_write_text_run(
    FILE *f,
    CDR_Object *obj,
    CDR_Text *t,
    CDR_Text_Run *run,
    FT_Library library,
    double pen_x)
{

    FT_Face face;
 
    if (!cdr_font_open(
            run,
            &library,
            &face))
        return pen_x;

    CDR_Font_GlyphCtx ctx;

    cdr_font_init_context(
        &ctx,
        f,
        run,
        t,
        &obj->transform,
        g_page_w,
        g_page_h,
        face,
        pen_x);

    fprintf(
        f,
        "<path d=\"");

    double advance =
        cdr_font_write_svg_path(
            face,
            &ctx);

    fprintf(
        f,
        "\" ");

    write_svg_run_style(
        f,
        run);

    fprintf(
        f,
        "/>\n");

    cdr_font_close(
        library,
        face);



    return pen_x + advance;
}


static void svg_write_text(
    FILE *f,
    CDR_Object *obj)
{
    CDR_Text *t = &obj->data.text;

    if (!t ||
        !t->runs ||
        t->run_count == 0)
        return;


    FT_Library library;


    if (!cdr_font_init(&library))
        return;


    double pen_x = 0.0;


    for(size_t i=0;i<t->run_count;i++)
    {

        CDR_Text_Run *run =
            &t->runs[i];

        printf("run %d %d %d\n",run->fill_color.r,run->fill_color.g,run->fill_color.b);
        pen_x =
            svg_write_text_run(
                f,
                obj,
                t,
                run,
                library,
                pen_x
            );
    }


    cdr_font_done(
        &library);
}


static void svg_write_curve(FILE *f, CDR_Object *obj)
{
    CDR_Curve *c = &obj->data.curve;

    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];
    double e = obj->transform.m[4];
    double ff = obj->transform.m[5];

    double ox = g_page_w / 2.0; /* نصف عرض صفحه */
    double oy = g_page_h / 2.0; /* نصف ارتفاع صفحه */

    fprintf(f, "<path d=\"");

    for (int i = 0; i < c->node_count;)
    {
        if (i == 0)
        {
            double rx = a * c->nodes[0].x + cc * c->nodes[0].y + e;
            double ry = b * c->nodes[0].x + d * c->nodes[0].y + ff;

            double x = svg_unit(rx) + ox;
            double y = oy - svg_unit(ry);

            fprintf(f, "M %.4f %.4f ", x, y);
            i++;
            continue;
        }

        if (i + 2 < c->node_count &&
            (c->nodes[i].type == CDR_NODE_HANDLE ||
             c->nodes[i].type == CDR_NODE_HANDLE_DUP))
        {
            CDR_Node *h1 = &c->nodes[i];
            CDR_Node *h2 = &c->nodes[i + 1];
            CDR_Node *e2 = &c->nodes[i + 2];

            double rx1 = a * h1->x + cc * h1->y + e, ry1 = b * h1->x + d * h1->y + ff;
            double rx2 = a * h2->x + cc * h2->y + e, ry2 = b * h2->x + d * h2->y + ff;
            double rx3 = a * e2->x + cc * e2->y + e, ry3 = b * e2->x + d * e2->y + ff;

            fprintf(f,
                    "C %.4f %.4f %.4f %.4f %.4f %.4f ",
                    svg_unit(rx1) + ox, oy - svg_unit(ry1),
                    svg_unit(rx2) + ox, oy - svg_unit(ry2),
                    svg_unit(rx3) + ox, oy - svg_unit(ry3));

            i += 3;
        }
        else
        {
            double rx = a * c->nodes[i].x + cc * c->nodes[i].y + e;
            double ry = b * c->nodes[i].x + d * c->nodes[i].y + ff;

            fprintf(f, "L %.4f %.4f ", svg_unit(rx) + ox, oy - svg_unit(ry));
            i++;
        }
    }

    if (c->closed)
        fprintf(f, "Z");

    fprintf(f, "\" ");

    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}

static void svg_write_rect(FILE *f, CDR_Object *obj)
{
    double w = svg_unit(obj->data.rect.width);
    double h = svg_unit(obj->data.rect.height);
    w = w * obj->transform.scale_x;
    h = h * obj->transform.scale_y;
    double x = svg_unit(obj->transform.x) - fabs(w / 2);
    double y = g_page_h - svg_unit(obj->transform.y) - fabs(h / 2);

    fprintf(f,
            "<rect x=\"%0.2f\" y=\"%0.2f\" width=\"%0.2f\" height=\"%0.2f\" ",
            x, y, fabs(w), fabs(h));

    if (obj->data.rect.rx > 0)
        fprintf(f, "rx=\"%f\" ry=\"%f\" ",
                svg_unit(obj->data.rect.rx),
                svg_unit(obj->data.rect.ry));

    // write_svg_transform(f, obj);
    write_svg_style(f, obj);

    fprintf(f, "/>\n");
}

static void svg_write_ellipse(FILE *f, CDR_Object *obj)
{
    double w = svg_unit(obj->data.ellipse.width) / 2;
    double h = svg_unit(obj->data.ellipse.height) / 2;
    w = w * obj->transform.scale_x;
    h = h * obj->transform.scale_y;

    double x = svg_unit(obj->transform.x);
    double y = g_page_h - svg_unit(obj->transform.y);

    fprintf(f,
            "<ellipse cx=\"%f\" cy=\"%f\" rx=\"%f\" ry=\"%f\" ",
            x, y, fabs(w), fabs(h));

    write_svg_transform(f, obj);
    write_svg_style(f, obj);
    fprintf(f, "/>\n");
}

static void svg_write_polygon(FILE *f, CDR_Object *obj)
{
    CDR_Polygon *p = &obj->data.polygon;

    // printf("p->param1 %f p->param2 %f p->param3 %d p->param4 %d\n", p->param1, p->param2, p->param3, p->param4);

    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    if (p->sides_count <= 0 || p->node_count <= 0)
    {
        fprintf(stderr, "svg_write_polygon: sides_count/node_count نامعتبر\n");
        return;
    }

    double step = (2.0 * M_PI) / p->sides_count;

    size_t total_points = (size_t)p->sides_count * (size_t)p->node_count;
    CDR_Node *points = malloc(total_points * sizeof(CDR_Node));
    if (!points)
    {
        fprintf(stderr, "svg_write_polygon: malloc شکست خورد\n");
        return;
    }

    size_t point_count = 0;
    double xmin = DBL_MAX, xmax = -DBL_MAX;
    double ymin = DBL_MAX, ymax = -DBL_MAX;

    for (int i = p->sides_count; i > 0; i--)
    {
        double angle = i * step;
        double s = sin(angle);
        double c = cos(angle);

        for (int j = 0; j < p->node_count; j++)
        {
            CDR_Node *n = &p->nodes[j];

            double lx = n->x * c - n->y * s;
            double ly = n->x * s + n->y * c;

            if (lx < xmin)
                xmin = lx;
            if (lx > xmax)
                xmax = lx;
            if (ly < ymin)
                ymin = ly;
            if (ly > ymax)
                ymax = ly;

            points[point_count].x = lx;
            points[point_count].y = ly;
            point_count++;
        }
    }

    double src_w = xmax - xmin;
    double src_h = ymax - ymin;
    if (src_w == 0)
        src_w = 1;
    if (src_h == 0)
        src_h = 1;

    double sx = p->param1;
    double sy = p->param2;

    // printf("sx %f sy %f\n", sx, sy);

    double cx = (xmin + xmax) * 0.5;
    double cy = (ymin + ymax) * 0.5;

    double origin_x = obj->transform.origin_x;
    double origin_y = obj->transform.origin_y;

    fprintf(f, "<polygon ");
    write_svg_style(f, obj);
    fprintf(f, "points=\"");

    for (size_t i = 0; i < point_count; i++)
    {
        double lx = (points[i].x - cx) * sx;
        double ly = (points[i].y - cy) * sy;

        double rx = a * lx + cc * ly + origin_x;
        double ry = b * lx + d * ly + origin_y;

        double fx = svg_unit(rx) + ox;
        double fy = oy - svg_unit(ry);

        fprintf(f, "%.4f,%.4f ", fx, fy);
    }

    fprintf(f, "\" />\n");

    free(points);
}

/*   svg image   */

static char *base64_encode(const unsigned char *data, size_t input_length, size_t *output_length)
{
    static const char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    *output_length = 4 * ((input_length + 2) / 3);
    char *encoded = malloc(*output_length + 1);
    if (!encoded)
        return NULL;

    size_t j = 0;
    size_t i;

    /* Process 3-byte chunks */
    for (i = 0; i + 2 < input_length; i += 3)
    {
        unsigned int triple = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2];

        encoded[j++] = table[(triple >> 18) & 0x3F];
        encoded[j++] = table[(triple >> 12) & 0x3F];
        encoded[j++] = table[(triple >> 6) & 0x3F];
        encoded[j++] = table[triple & 0x3F];
    }

    /* Handle remaining bytes */
    size_t remaining = input_length - i;

    if (remaining == 1)
    {
        unsigned int triple = data[i] << 16;
        encoded[j++] = table[(triple >> 18) & 0x3F];
        encoded[j++] = table[(triple >> 12) & 0x3F];
        encoded[j++] = '=';
        encoded[j++] = '=';
    }
    else if (remaining == 2)
    {
        unsigned int triple = (data[i] << 16) | (data[i + 1] << 8);
        encoded[j++] = table[(triple >> 18) & 0x3F];
        encoded[j++] = table[(triple >> 12) & 0x3F];
        encoded[j++] = table[(triple >> 6) & 0x3F];
        encoded[j++] = '=';
    }

    encoded[j] = '\0';
    return encoded;
}

static void buffer_write(void *context, const void *data, size_t size)
{
    memory_buffer *buf = (memory_buffer *)context;

    if (buf->size + size > buf->capacity)
    {
        buf->capacity = (buf->size + size) * 2;
        buf->data = realloc(buf->data, buf->capacity);
    }

    memcpy(buf->data + buf->size, data, size);
    buf->size += size;
}

/* داده RGB24 با row-padding رو به RGB24 بدون padding تبدیل می‌کنه */
static unsigned char *strip_row_padding(const unsigned char *pixels,
                                        const unsigned char *alphas,
                                        int width,
                                        int height,
                                        CDR_Bitmap_Channel channel)
{
    int channels;

    switch (channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        channels = 1;
        break;

    case CDR_BITMAP_CHANNEL_GRAYA:
        channels = 2;
        break;

    case CDR_BITMAP_CHANNEL_RGB:
        channels = 3;
        break;

    case CDR_BITMAP_CHANNEL_RGBA:
        channels = 4;
        break;

    default:
        return NULL;
    }

    int color_channels = (channel == CDR_BITMAP_CHANNEL_GRAY || channel == CDR_BITMAP_CHANNEL_GRAYA) ? 1 : 3;
    int src_stride = (width * color_channels + 3) & ~3;

    // int src_stride = ((width * (channels > 2 ? channels - (alphas ? 1 : 0) : 1)) + 3) & ~3;
    int alpha_stride = (alphas != NULL) ? ((width + 3) & ~3) : 0;
    int dst_stride = width * channels;

    unsigned char *dst = malloc((size_t)dst_stride * height);
    if (!dst)
        return NULL;

    for (int y = 0; y < height; y++)
    {
        const unsigned char *src_row =
            pixels + (size_t)(height - 1 - y) * src_stride;

        const unsigned char *alpha_row =
            alphas ? alphas + (size_t)(height - 1 - y) * alpha_stride : NULL;

        unsigned char *dst_row =
            dst + (size_t)y * dst_stride;

        for (int x = 0; x < width; x++)
        {
            switch (channel)
            {
            case CDR_BITMAP_CHANNEL_GRAY:
            {
                dst_row[x] = src_row[x];
                break;
            }

            case CDR_BITMAP_CHANNEL_GRAYA:
            {
                dst_row[x * 2 + 0] = src_row[x];
                dst_row[x * 2 + 1] = alpha_row ? alpha_row[x] : 255;
                break;
            }

            case CDR_BITMAP_CHANNEL_RGB:
            {
                const unsigned char *s = src_row + x * 3;

                dst_row[x * 3 + 0] = s[2]; // B -> R
                dst_row[x * 3 + 1] = s[1]; // G
                dst_row[x * 3 + 2] = s[0]; // R -> B
                break;
            }

            case CDR_BITMAP_CHANNEL_RGBA:
            {
                const unsigned char *s;
                unsigned char a;
                if (alphas)
                {
                    s = src_row + x * 3;
                    a = alpha_row[x];
                }
                else
                {
                    s = src_row + x * 4;
                    a = s[3];
                }
                dst_row[x * 4 + 0] = s[2];
                dst_row[x * 4 + 1] = s[1];
                dst_row[x * 4 + 2] = s[0];
                dst_row[x * 4 + 3] = a;
                break;
            }

            default:
                free(dst);
                return NULL;
            }
        }
    }

    return dst;
}

static int cdr_bitmap_channel_count(CDR_Bitmap_Channel channel)
{
    switch (channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        return 1;
    case CDR_BITMAP_CHANNEL_GRAYA:
        return 2;
    case CDR_BITMAP_CHANNEL_RGB:
        return 3;
    case CDR_BITMAP_CHANNEL_RGBA:
        return 4;
    default:
        return 0;
    }
}
static unsigned char *bitmap_to_png(const unsigned char *pixels,
                                    int width,
                                    int height,
                                    CDR_Bitmap_Channel channel,
                                    size_t *out_size)
{
    int channels = cdr_bitmap_channel_count(channel);

    if (channels == 0)
    {
        *out_size = 0;
        return NULL;
    }

    memory_buffer buf = {0};

    buf.capacity = (size_t)width * height * channels + 1024;
    buf.data = malloc(buf.capacity);

    if (!buf.data)
    {
        *out_size = 0;
        return NULL;
    }

    if (!cdr_png_write_to_func(buffer_write,
                               &buf,
                               width,
                               height,
                               channels,
                               pixels,
                               width * channels))
    {
        free(buf.data);
        *out_size = 0;
        return NULL;
    }

    *out_size = buf.size;
    return buf.data;
}

static void svg_write_image(FILE *f, CDR_Object *obj)
{
    CDR_Bitmap *bmp = &obj->data.bitmap;

    if (!bmp || !bmp->pixels || bmp->width <= 0 || bmp->height <= 0)
        return;

    int channels = cdr_bitmap_channel_count(bmp->channel);

    if (channels == 0)
        return;

    unsigned char *pixels = strip_row_padding(
        bmp->pixels,
        bmp->alphas,
        bmp->width,
        bmp->height,
        bmp->channel);

    if (!pixels)
        return;

    size_t png_size;

    unsigned char *png_data = bitmap_to_png(
        pixels,
        bmp->width,
        bmp->height,
        bmp->channel,
        &png_size);

    free(pixels);

    if (!png_data)
        return;

    size_t b64_len;
    char *b64 = base64_encode(png_data, png_size, &b64_len);
    free(png_data);

    if (!b64)
        return;

    double oy = g_page_h;
    double w = svg_unit(obj->transform.w);
    double h = svg_unit(obj->transform.h);
    double x = svg_unit(obj->transform.x) - w / 2.0;
    double y = oy - svg_unit(obj->transform.y) + h / 2.0;

    fprintf(f,
            "  <image x=\"%.4f\" y=\"%.4f\" "
            "width=\"%.4f\" height=\"%.4f\" "
            "href=\"data:image/png;base64,%s\" />\n",
            x, y, w, h, b64);

    free(b64);
}

static void svg_write_object(FILE *f, CDR_Object *obj)
{
    switch (obj->type)
    {
    case CDR_OBJ_RECT:
        svg_write_rect(f, obj);
        break;
    case CDR_OBJ_ELLIPSE:
        svg_write_ellipse(f, obj);
        break;
    case CDR_OBJ_CURVE:
        svg_write_curve(f, obj);
        break;
    case CDR_OBJ_POLYGON:
        svg_write_polygon(f, obj);
        break;
    case CDR_OBJ_TEXT:
        svg_write_text(f, obj);
        break;
    case CDR_OBJ_BITMAP:
        svg_write_image(f, obj);
        break;
    case CDR_OBJ_COMMON_SHAPE:
        svg_write_curve(f, obj);
        break;
    default:
        break;
    }
}

int cdr_export_svg(CDR *cdr, const char *filename)
{
    if (!cdr || cdr->page_count == 0)
        return -1;

    FILE *f = fopen(filename, "w");
    if (!f)
        return -1;

    CDR_Page *page = &cdr->pages[0];

    double page_w = svg_unit(page->width);
    double page_h = svg_unit(page->height);
    g_page_h = page_h;
    g_page_w = page_w;

    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(f,
            "<svg xmlns=\"http://www.w3.org/2000/svg\" "
            "width=\"%.1fmm\" height=\"%.1fmm\" "
            "viewBox=\"0 0 %.6f %.6f\">\n",
            page_w,
            page_h,
            page_w,
            page_h);

    fprintf(f, "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n");

    // fprintf(f, "<g transform=\"scale(1,-1) translate(0,-%.6f)\">\n", page_h);

    for (size_t i = page->layer_count; i-- > 0;)
    {
        CDR_Layer *layer = &page->layers[i];

        if (!layer->visible)
            continue;

        fprintf(f, "<g id=\"layer_%zu\" name=\"%s\" opacity=\"%s\">\n",
                i,
                layer->name ? layer->name : "Layer",
                layer->locked ? "0.5" : "1.0");

        for (size_t j = layer->object_count; j-- > 0;)
        {
            svg_write_object(f, &layer->objects[j]);
        }

        fprintf(f, "</g>\n");
    }

    // fprintf(f, "</g>\n");
    fprintf(f, "</svg>\n");

    fclose(f);
    return 0;
}
