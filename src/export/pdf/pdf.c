/*
 * cdr_export_pdf.c
 *
 * PDF exporter for libcdr, mirroring cdr_export_svg.c's geometry logic.
 *
 * DESIGN
 * ------
 * All shape functions compute coordinates in exactly the same "SVG-space"
 * (top-down, millimeter-ish units) as the existing svg_write_* functions.
 * Only the *emission* step differs: instead of writing SVG tags, we emit
 * PDF content-stream path operators (m/l/c/h) plus paint operators
 * (f/S/B/n). A single pair of helpers, PX()/PY(), converts an SVG-space
 * coordinate to PDF space (points, origin bottom-left) at the moment it's
 * written:
 *
 *      PX(x) = x * PT_PER_MM
 *      PY(y) = (page_h - y) * PT_PER_MM
 *
 * This keeps the geometry math identical to the already-tested SVG code
 * and only changes serialization, which minimizes the risk of introducing
 * new coordinate bugs.
 *
 * TEXT
 * ----
 * We reuse cdr_font_write_svg_path() unmodified. Its SVG path output
 * ("M x y", "L x y", "C x1 y1 x2 y2 x3 y3", "Z") is captured via
 * open_memstream() into a string, then translated into PDF path
 * operators through pdf_convert_svg_path_string(). This assumes the glyph
 * writer emits uppercase absolute M/L/C/Z commands separated by
 * whitespace/commas, matching the convention used elsewhere in this
 * codebase (see svg_write_curve's own fprintf formatting). If font.c
 * ever emits relative commands (m/l/c) or arcs (A), the parser below
 * will need a small extension.
 *
 * IMAGES
 * ------
 * Bitmaps are embedded as uncompressed DeviceRGB XObjects (no Filter),
 * reusing the same strip_row_padding() logic as the SVG exporter. This
 * avoids adding a zlib dependency; if output size becomes a concern,
 * add /Filter /FlateDecode and compress with zlib before writing the
 * stream.
 *
 * NOT YET HANDLED
 * ----------------
 * - fill_opacity / stroke_opacity (PDF needs an ExtGState with /ca /CA;
 *   not implemented here, colors are written fully opaque). Flagged
 *   with a TODO below — straightforward to add if you need it.
 * - obj->transform.rotation for ellipses (write_svg_transform's rotate()
 *   was applied via the "transform" SVG attribute; here you'd fold the
 *   rotation into the bezier point generation the same way the curve/
 *   polygon math already applies the full 2x2 matrix).
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <float.h>

#include "font.h"
#include "cdr.h"
#include "measure.h"

/* ---------------------------------------------------------------------
 * Globals (mirrors g_page_w/g_page_h from cdr_export_svg.c; kept local
 * to this translation unit)
 * --------------------------------------------------------------------- */

static double g_page_h, g_page_w;

#define PT_PER_MM 2.834645669291339

static inline double svg_unit(double v) { return (v / 10000); }
static inline double PX(double svg_x) { return svg_x * PT_PER_MM; }
static inline double PY(double svg_y) { return (g_page_h - svg_y) * PT_PER_MM; }

/* ---------------------------------------------------------------------
 * Growable text buffer for the page content stream
 * --------------------------------------------------------------------- */

typedef struct
{
    char *data;
    size_t size;
    size_t capacity;
} pdf_buf;

static void buf_init(pdf_buf *b)
{
    b->capacity = 4096;
    b->data = malloc(b->capacity);
    b->size = 0;
    b->data[0] = '\0';
}

static void buf_free(pdf_buf *b)
{
    free(b->data);
    b->data = NULL;
    b->size = b->capacity = 0;
}

static void buf_appendf(pdf_buf *b, const char *fmt, ...)
{
    char tmp[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < 0)
        return;

    if (b->size + (size_t)n + 1 > b->capacity)
    {
        while (b->size + (size_t)n + 1 > b->capacity)
            b->capacity *= 2;
        b->data = realloc(b->data, b->capacity);
    }
    memcpy(b->data + b->size, tmp, (size_t)n);
    b->size += (size_t)n;
    b->data[b->size] = '\0';
}

/* ---------------------------------------------------------------------
 * Minimal PDF object writer: sequential objects + xref + trailer
 * --------------------------------------------------------------------- */

typedef struct
{
    FILE *f;
    long *offsets; /* offsets[id] = byte offset of "id 0 obj", -1 if reserved but unwritten */
    int obj_count; /* next id to allocate == obj_count */
    int obj_capacity;
} PDF_Writer;

static PDF_Writer *pdf_writer_new(FILE *f)
{
    PDF_Writer *w = calloc(1, sizeof(PDF_Writer));
    w->f = f;
    w->obj_capacity = 64;
    w->offsets = malloc(sizeof(long) * w->obj_capacity);
    w->obj_count = 0;
    w->offsets[w->obj_count++] = 0; /* object 0 is reserved (free list head) */

    fprintf(f, "%%PDF-1.4\n%%\xE2\xE3\xCF\xD3\n");
    return w;
}

static void pdf_grow(PDF_Writer *w)
{
    if (w->obj_count >= w->obj_capacity)
    {
        w->obj_capacity *= 2;
        w->offsets = realloc(w->offsets, sizeof(long) * w->obj_capacity);
    }
}

/* Reserve an object id now, write its body later via pdf_begin_obj_with_id().
 * Useful for resolving circular references (Page <-> Pages). */
static int pdf_reserve_id(PDF_Writer *w)
{
    pdf_grow(w);
    int id = w->obj_count++;
    w->offsets[id] = -1;
    return id;
}

static void pdf_begin_obj_with_id(PDF_Writer *w, int id)
{
    w->offsets[id] = ftell(w->f);
    fprintf(w->f, "%d 0 obj\n", id);
}

/* Allocate + begin an object in one step (order-independent; ids just
 * need to exist by the time pdf_writer_finish() runs). */
static int pdf_begin_obj(PDF_Writer *w)
{
    pdf_grow(w);
    int id = w->obj_count++;
    w->offsets[id] = ftell(w->f);
    fprintf(w->f, "%d 0 obj\n", id);
    return id;
}

static void pdf_end_obj(PDF_Writer *w)
{
    fprintf(w->f, "endobj\n");
}

static int pdf_write_stream_obj(PDF_Writer *w, const char *dict_extra,
                                const unsigned char *data, size_t len)
{
    int id = pdf_begin_obj(w);
    fprintf(w->f, "<< %s /Length %zu >>\nstream\n", dict_extra ? dict_extra : "", len);
    fwrite(data, 1, len, w->f);
    fprintf(w->f, "\nendstream\n");
    pdf_end_obj(w);
    return id;
}

static void pdf_writer_finish(PDF_Writer *w, int catalog_id)
{
    long xref_offset = ftell(w->f);
    fprintf(w->f, "xref\n0 %d\n", w->obj_count);
    fprintf(w->f, "0000000000 65535 f \n");
    for (int i = 1; i < w->obj_count; i++)
        fprintf(w->f, "%010ld 00000 n \n", w->offsets[i] < 0 ? 0 : w->offsets[i]);

    fprintf(w->f,
            "trailer\n<< /Size %d /Root %d 0 R >>\nstartxref\n%ld\n%%%%EOF\n",
            w->obj_count, catalog_id, xref_offset);

    free(w->offsets);
    free(w);
}

/* ---------------------------------------------------------------------
 * Path-construction helpers (write into the content-stream buffer)
 * --------------------------------------------------------------------- */

static void pdf_moveto(pdf_buf *b, double svg_x, double svg_y)
{
    buf_appendf(b, "%.4f %.4f m\n", PX(svg_x), PY(svg_y));
}

static void pdf_lineto(pdf_buf *b, double svg_x, double svg_y)
{
    buf_appendf(b, "%.4f %.4f l\n", PX(svg_x), PY(svg_y));
}

static void pdf_curveto(pdf_buf *b,
                        double x1, double y1,
                        double x2, double y2,
                        double x3, double y3)
{
    buf_appendf(b, "%.4f %.4f %.4f %.4f %.4f %.4f c\n",
                PX(x1), PY(y1), PX(x2), PY(y2), PX(x3), PY(y3));
}

static void pdf_close(pdf_buf *b)
{
    buf_appendf(b, "h\n");
}

/* ---------------------------------------------------------------------
 * Style (fill/stroke) -> PDF graphics state operators
 * --------------------------------------------------------------------- */

typedef struct
{
    int has_fill;
    int has_stroke;
} PaintFlags;

/* TODO: fill_opacity / stroke_opacity are ignored here. To support them,
 * create one /ExtGState object per distinct (ca,CA) pair you encounter,
 * cache it, and emit "/GSx gs" before the paint operator. */
static PaintFlags pdf_write_style(pdf_buf *b, CDR_Object *obj)
{
    PaintFlags pf = {0, 0};

    if (obj->style.fill.type != CDR_PAINT_NONE)
    {
        buf_appendf(b, "%.4f %.4f %.4f rg\n",
                    obj->style.fill.r / 255.0,
                    obj->style.fill.g / 255.0,
                    obj->style.fill.b / 255.0);
        pf.has_fill = 1;
    }

    if (obj->style.stroke.type != CDR_PAINT_NONE && obj->style.stroke_width > 0)
    {
        buf_appendf(b, "%.4f %.4f %.4f RG\n",
                    obj->style.stroke.r / 255.0,
                    obj->style.stroke.g / 255.0,
                    obj->style.stroke.b / 255.0);
        buf_appendf(b, "%.4f w\n", (obj->style.stroke_width / 10000.0) * PT_PER_MM);
        pf.has_stroke = 1;
    }

    return pf;
}

static const char *pdf_paint_op(PaintFlags pf)
{
    if (pf.has_fill && pf.has_stroke)
        return "B";
    if (pf.has_fill)
        return "f";
    if (pf.has_stroke)
        return "S";
    return "n";
}

/* ---------------------------------------------------------------------
 * Shape writers (geometry copied 1:1 from cdr_export_svg.c)
 * --------------------------------------------------------------------- */

static void pdf_write_curve(pdf_buf *content, CDR_Object *obj)
{
    CDR_Curve *c = &obj->data.curve;

    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];
    double e = obj->transform.m[4];
    double ff = obj->transform.m[5];

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    PaintFlags pf = pdf_write_style(content, obj);

    for (int i = 0; i < c->node_count;)
    {
        if (i == 0)
        {
            double rx = a * c->nodes[0].x + cc * c->nodes[0].y + e;
            double ry = b * c->nodes[0].x + d * c->nodes[0].y + ff;
            double x = svg_unit(rx) + ox;
            double y = oy - svg_unit(ry);
            pdf_moveto(content, x, y);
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

            pdf_curveto(content,
                        svg_unit(rx1) + ox, oy - svg_unit(ry1),
                        svg_unit(rx2) + ox, oy - svg_unit(ry2),
                        svg_unit(rx3) + ox, oy - svg_unit(ry3));
            i += 3;
        }
        else
        {
            double rx = a * c->nodes[i].x + cc * c->nodes[i].y + e;
            double ry = b * c->nodes[i].x + d * c->nodes[i].y + ff;
            pdf_lineto(content, svg_unit(rx) + ox, oy - svg_unit(ry));
            i++;
        }
    }

    if (c->closed)
        pdf_close(content);

    buf_appendf(content, "%s\n", pdf_paint_op(pf));
}

static void pdf_write_rect(pdf_buf *content, CDR_Object *obj)
{
    double w = svg_unit(obj->data.rect.width) * obj->transform.scale_x;
    double h = svg_unit(obj->data.rect.height) * obj->transform.scale_y;
    double x = svg_unit(obj->transform.x) - fabs(w / 2);
    double y = g_page_h - svg_unit(obj->transform.y) - fabs(h / 2);
    w = fabs(w);
    h = fabs(h);

    double rx = obj->data.rect.rx > 0 ? svg_unit(obj->data.rect.rx) : 0;
    double ry = obj->data.rect.ry > 0 ? svg_unit(obj->data.rect.ry) : 0;
    if (rx > w / 2)
        rx = w / 2;
    if (ry > h / 2)
        ry = h / 2;

    PaintFlags pf = pdf_write_style(content, obj);

    if (rx <= 0 || ry <= 0)
    {
        /* Plain rectangle */
        pdf_moveto(content, x, y);
        pdf_lineto(content, x + w, y);
        pdf_lineto(content, x + w, y + h);
        pdf_lineto(content, x, y + h);
        pdf_close(content);
    }
    else
    {
        /* Rounded rectangle via 4 quarter-circle beziers (kappa) */
        const double k = 0.5522847498;
        pdf_moveto(content, x + rx, y);
        pdf_lineto(content, x + w - rx, y);
        pdf_curveto(content, x + w - rx + k * rx, y, x + w, y + ry - k * ry, x + w, y + ry);
        pdf_lineto(content, x + w, y + h - ry);
        pdf_curveto(content, x + w, y + h - ry + k * ry, x + w - rx + k * rx, y + h, x + w - rx, y + h);
        pdf_lineto(content, x + rx, y + h);
        pdf_curveto(content, x + rx - k * rx, y + h, x, y + h - ry + k * ry, x, y + h - ry);
        pdf_lineto(content, x, y + ry);
        pdf_curveto(content, x, y + ry - k * ry, x + rx - k * rx, y, x + rx, y);
        pdf_close(content);
    }

    buf_appendf(content, "%s\n", pdf_paint_op(pf));
}

static void pdf_write_ellipse(pdf_buf *content, CDR_Object *obj)
{
    double w = svg_unit(obj->data.ellipse.width) / 2 * obj->transform.scale_x;
    double h = svg_unit(obj->data.ellipse.height) / 2 * obj->transform.scale_y;
    w = fabs(w);
    h = fabs(h);

    double cx = svg_unit(obj->transform.x);
    double cy = g_page_h - svg_unit(obj->transform.y);

    const double k = 0.5522847498;

    PaintFlags pf = pdf_write_style(content, obj);

    pdf_moveto(content, cx + w, cy);
    pdf_curveto(content, cx + w, cy - k * h, cx + k * w, cy - h, cx, cy - h);
    pdf_curveto(content, cx - k * w, cy - h, cx - w, cy - k * h, cx - w, cy);
    pdf_curveto(content, cx - w, cy + k * h, cx - k * w, cy + h, cx, cy + h);
    pdf_curveto(content, cx + k * w, cy + h, cx + w, cy + k * h, cx + w, cy);
    pdf_close(content);

    buf_appendf(content, "%s\n", pdf_paint_op(pf));
}

static void pdf_write_polygon(pdf_buf *content, CDR_Object *obj)
{
    CDR_Polygon *p = &obj->data.polygon;

    double a = obj->transform.m[0];
    double b = obj->transform.m[1];
    double cc = obj->transform.m[2];
    double d = obj->transform.m[3];

    double ox = g_page_w / 2.0;
    double oy = g_page_h / 2.0;

    if (p->sides_count <= 0 || p->node_count <= 0)
    {
        fprintf(stderr, "pdf_write_polygon: invalid sides_count/node_count\n");
        return;
    }

    double step = (2.0 * M_PI) / p->sides_count;
    size_t total_points = (size_t)p->sides_count * (size_t)p->node_count;
    CDR_Node *points = malloc(total_points * sizeof(CDR_Node));
    if (!points)
    {
        fprintf(stderr, "pdf_write_polygon: malloc failed\n");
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

    double sx = p->param1;
    double sy = p->param2;
    double cx = (xmin + xmax) * 0.5;
    double cy = (ymin + ymax) * 0.5;

    double origin_x = obj->transform.origin_x;
    double origin_y = obj->transform.origin_y;

    PaintFlags pf = pdf_write_style(content, obj);

    for (size_t i = 0; i < point_count; i++)
    {
        double lx = (points[i].x - cx) * sx;
        double ly = (points[i].y - cy) * sy;

        double rx = a * lx + cc * ly + origin_x;
        double ry = b * lx + d * ly + origin_y;

        double fx = svg_unit(rx) + ox;
        double fy = oy - svg_unit(ry);

        if (i == 0)
            pdf_moveto(content, fx, fy);
        else
            pdf_lineto(content, fx, fy);
    }

    pdf_close(content);
    buf_appendf(content, "%s\n", pdf_paint_op(pf));

    free(points);
}

/* ---------------------------------------------------------------------
 * Text: reuse cdr_font_write_svg_path() unmodified, capture its SVG
 * path string in memory, translate to PDF operators.
 * --------------------------------------------------------------------- */

/* ---------------------------------------------------------------------
 * Text: reuse cdr_font_write_svg_path() unmodified, capture its SVG
 * path string in memory, translate to PDF operators.
 * --------------------------------------------------------------------- */

/* Elevate a quadratic bezier (current point cx0,cy0 -> control qx,qy ->
 * end ex,ey) to the cubic control points PDF's "c" operator needs:
 *   C1 = P0 + 2/3*(Q - P0)
 *   C2 = P1 + 2/3*(Q - P1)
 */
static void pdf_quad_to_cubic(pdf_buf *out,
                              double cx0, double cy0,
                              double qx, double qy,
                              double ex, double ey)
{
    double c1x = cx0 + (2.0 / 3.0) * (qx - cx0);
    double c1y = cy0 + (2.0 / 3.0) * (qy - cy0);
    double c2x = ex + (2.0 / 3.0) * (qx - ex);
    double c2y = ey + (2.0 / 3.0) * (qy - ey);
    pdf_curveto(out, c1x, c1y, c2x, c2y, ex, ey);
}

static void pdf_convert_svg_path_string(pdf_buf *out, const char *svgpath)
{
    if (!svgpath)
        return;

    const char *p = svgpath;
    char cmd = 0;
    double nums[6];

    /* Track current point (needed to elevate quadratic -> cubic) and the
     * current subpath's start point (needed if a glyph ever relies on Z
     * to reset position, though M always sets an absolute point anyway). */
    double curx = 0, cury = 0;
    double startx = 0, starty = 0;

    while (*p)
    {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
            p++;
        if (!*p)
            break;

        if (isalpha((unsigned char)*p))
        {
            cmd = *p;
            p++;
            continue;
        }

        int n = 0;
        switch (cmd)
        {
        case 'M':
        case 'L':
            n = 2;
            break;
        case 'Q':
            n = 4;
            break;
        case 'C':
            n = 6;
            break;
        default:
            n = 0;
            break;
        }

        if (n == 0)
        {
            /* Unknown/close command with no operands (e.g. 'Z'); just
             * consume one token to avoid an infinite loop. */
            if (cmd == 'Z' || cmd == 'z')
            {
                pdf_close(out);
                curx = startx;
                cury = starty;
            }
            p++;
            continue;
        }

        for (int i = 0; i < n; i++)
        {
            char *end;
            nums[i] = strtod(p, &end);
            if (end == p)
            {
                n = 0;
                break;
            } /* malformed, bail on this command */
            p = end;
            while (*p == ' ' || *p == ',')
                p++;
        }
        if (n == 0)
        {
            p++;
            continue;
        }

        switch (cmd)
        {
        case 'M':
            pdf_moveto(out, nums[0], nums[1]);
            curx = startx = nums[0];
            cury = starty = nums[1];
            break;
        case 'L':
            pdf_lineto(out, nums[0], nums[1]);
            curx = nums[0];
            cury = nums[1];
            break;
        case 'Q':
            pdf_quad_to_cubic(out, curx, cury, nums[0], nums[1], nums[2], nums[3]);
            curx = nums[2];
            cury = nums[3];
            break;
        case 'C':
            pdf_curveto(out, nums[0], nums[1], nums[2], nums[3], nums[4], nums[5]);
            curx = nums[4];
            cury = nums[5];
            break;
        }
    }
}

static double pdf_write_text_run(
    pdf_buf *content,
    CDR_Object *obj,
    CDR_Text *t,
    CDR_Text_Run *run,
    double pen_x)
{
   CDR_Font_Library library;
    CDR_Font_Face face;

    if (!cdr_font_open(run, &library, &face))
        return pen_x;

    char *path_str = NULL;
    size_t path_len = 0;
    FILE *memf = open_memstream(&path_str, &path_len);

    if (!memf)
    {
        cdr_font_close(library, face);
        return pen_x;
    }

    CDR_Font_GlyphCtx ctx;
    cdr_font_init_context(&ctx, memf, run, t, &obj->transform, g_page_w, g_page_h, face, pen_x);

    double advance = cdr_font_write_svg_path(face, &ctx);

    fclose(memf);

    PaintFlags pf = pdf_write_style(content, obj);
    pdf_convert_svg_path_string(content, path_str);
    buf_appendf(content, "%s\n", pdf_paint_op(pf));

    free(path_str);
    cdr_font_close(library, face);

    return pen_x + advance;
}

static void pdf_write_text(pdf_buf *content, CDR_Object *obj)
{
    CDR_Text *t = &obj->data.text;

    if (!t || !t->runs || t->run_count == 0)
        return;

    double pen_x = 0.0;

    for (size_t i = 0; i < t->run_count; i++)
    {
        CDR_Text_Run *run = &t->runs[i];
        pen_x = pdf_write_text_run(content, obj, t, run, pen_x);
    }
}
/* ---------------------------------------------------------------------
 * Images: same strip_row_padding() logic as the SVG exporter, embedded
 * as an uncompressed DeviceRGB XObject.
 * --------------------------------------------------------------------- */

typedef struct
{
    char name[16];
    int obj_id;
} ImgRes;

typedef struct
{
    ImgRes *items;
    int count;
    int capacity;
} ImgResList;

static void imglist_init(ImgResList *l)
{
    l->capacity = 8;
    l->items = malloc(sizeof(ImgRes) * l->capacity);
    l->count = 0;
}

static void imglist_push(ImgResList *l, const char *name, int obj_id)
{
    if (l->count >= l->capacity)
    {
        l->capacity *= 2;
        l->items = realloc(l->items, sizeof(ImgRes) * l->capacity);
    }
    strncpy(l->items[l->count].name, name, sizeof(l->items[0].name) - 1);
    l->items[l->count].name[sizeof(l->items[0].name) - 1] = '\0';
    l->items[l->count].obj_id = obj_id;
    l->count++;
}

/* Same padding-strip + BGR->RGB + row-flip logic as cdr_export_svg.c */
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
            pixels + (size_t)y * src_stride;

        const unsigned char *alpha_row =
            alphas ? alphas + (size_t)y * alpha_stride : NULL;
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
                const unsigned char *s = src_row + x * 3;

                dst_row[x * 4 + 0] = s[2]; // B -> R
                dst_row[x * 4 + 1] = s[1]; // G
                dst_row[x * 4 + 2] = s[0]; // R -> B
                dst_row[x * 4 + 3] = alpha_row ? alpha_row[x] : 255;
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


static unsigned char *pdf_extract_rgb(const unsigned char *rgba,
                                      size_t pixels)
{
    unsigned char *rgb = malloc(pixels * 3);

    if (!rgb)
        return NULL;

    for (size_t i = 0; i < pixels; i++)
    {
        rgb[i * 3 + 0] = rgba[i * 4 + 0];
        rgb[i * 3 + 1] = rgba[i * 4 + 1];
        rgb[i * 3 + 2] = rgba[i * 4 + 2];
    }

    return rgb;
}

static unsigned char *pdf_extract_alpha(const unsigned char *rgba,
                                        size_t pixels)
{
    unsigned char *alpha = malloc(pixels);

    if (!alpha)
        return NULL;

    for (size_t i = 0; i < pixels; i++)
        alpha[i] = rgba[i * 4 + 3];

    return alpha;
}

static unsigned char *pdf_extract_gray(const unsigned char *graya,
                                       size_t pixels)
{
    unsigned char *gray = malloc(pixels);

    if (!gray)
        return NULL;

    for (size_t i = 0; i < pixels; i++)
        gray[i] = graya[i * 2];

    return gray;
}

static unsigned char *pdf_extract_gray_alpha(const unsigned char *graya,
                                             size_t pixels)
{
    unsigned char *alpha = malloc(pixels);

    if (!alpha)
        return NULL;

    for (size_t i = 0; i < pixels; i++)
        alpha[i] = graya[i * 2 + 1];

    return alpha;
}

static int pdf_write_smask(PDF_Writer *w,
                           int width,
                           int height,
                           const unsigned char *alpha)
{
    char dict[256];

    snprintf(dict,
             sizeof(dict),
             "/Type /XObject "
             "/Subtype /Image "
             "/Width %d "
             "/Height %d "
             "/ColorSpace /DeviceGray "
             "/BitsPerComponent 8",
             width,
             height);

    return pdf_write_stream_obj(
        w,
        dict,
        alpha,
        (size_t)width * height);
}
static void pdf_write_image(PDF_Writer *w,
                            pdf_buf *content,
                            CDR_Object *obj,
                            ImgResList *images)
{
    CDR_Bitmap *bmp = &obj->data.bitmap;

    if (!bmp || !bmp->pixels)
        return;

    unsigned char *src = strip_row_padding(
        bmp->pixels,
        bmp->alphas,
        bmp->width,
        bmp->height,
        bmp->channel);

    if (!src)
        return;

    size_t pixel_count = (size_t)bmp->width * bmp->height;

    unsigned char *color = NULL;
    unsigned char *alpha = NULL;

    const char *colorspace = NULL;
    size_t color_size = 0;

    switch (bmp->channel)
    {
    case CDR_BITMAP_CHANNEL_GRAY:
        color = src;
        colorspace = "/DeviceGray";
        color_size = pixel_count;
        break;

    case CDR_BITMAP_CHANNEL_GRAYA:
        color = pdf_extract_gray(src, pixel_count);
        alpha = pdf_extract_gray_alpha(src, pixel_count);
        free(src);

        if (!color || !alpha)
        {
            free(color);
            free(alpha);
            return;
        }

        colorspace = "/DeviceGray";
        color_size = pixel_count;
        break;

    case CDR_BITMAP_CHANNEL_RGB:
        color = src;
        colorspace = "/DeviceRGB";
        color_size = pixel_count * 3;
        break;

    case CDR_BITMAP_CHANNEL_RGBA:
        color = pdf_extract_rgb(src, pixel_count);
        alpha = pdf_extract_alpha(src, pixel_count);
        free(src);

        if (!color || !alpha)
        {
            free(color);
            free(alpha);
            return;
        }

        colorspace = "/DeviceRGB";
        color_size = pixel_count * 3;
        break;

    default:
        free(src);
        return;
    }

    //--------------------------------------------------
    // create SMask
    //--------------------------------------------------

    int smask_id = 0;

    if (alpha)
    {
        smask_id = pdf_write_smask(
            w,
            bmp->width,
            bmp->height,
            alpha);

        free(alpha);
    }

    //--------------------------------------------------
    // Image dictionary
    //--------------------------------------------------

    char dict[512];

    if (smask_id)
    {
        snprintf(dict,
                 sizeof(dict),
                 "/Type /XObject "
                 "/Subtype /Image "
                 "/Width %d "
                 "/Height %d "
                 "/ColorSpace %s "
                 "/BitsPerComponent 8 "
                 "/SMask %d 0 R",
                 bmp->width,
                 bmp->height,
                 colorspace,
                 smask_id);
    }
    else
    {
        snprintf(dict,
                 sizeof(dict),
                 "/Type /XObject "
                 "/Subtype /Image "
                 "/Width %d "
                 "/Height %d "
                 "/ColorSpace %s "
                 "/BitsPerComponent 8",
                 bmp->width,
                 bmp->height,
                 colorspace);
    }

    int img_id = pdf_write_stream_obj(
        w,
        dict,
        color,
        color_size);

    free(color);

    //--------------------------------------------------
    // Resource
    //--------------------------------------------------

    char name[16];

    snprintf(name,
             sizeof(name),
             "Im%d",
             images->count);

    imglist_push(images,
                 name,
                 img_id);

    //--------------------------------------------------
    // Position
    //--------------------------------------------------

    double oy = g_page_h;

    double iw = svg_unit(obj->transform.w);
    double ih = svg_unit(obj->transform.h);

    double x = svg_unit(obj->transform.x) - iw / 2.0;
    double y = oy - svg_unit(obj->transform.y) + ih / 2.0;

    buf_appendf(content,
                "q %.4f 0 0 %.4f %.4f %.4f cm /%s Do Q\n",
                iw * PT_PER_MM,
                ih * PT_PER_MM,
                PX(x),
                PY(y),
                name);
}
/* ---------------------------------------------------------------------
 * Dispatcher
 * --------------------------------------------------------------------- */

static void pdf_write_object(PDF_Writer *w, pdf_buf *content, CDR_Object *obj, ImgResList *images)
{
    switch (obj->type)
    {
    case CDR_OBJ_RECT:
        pdf_write_rect(content, obj);
        break;
    case CDR_OBJ_ELLIPSE:
        pdf_write_ellipse(content, obj);
        break;
    case CDR_OBJ_CURVE:
        pdf_write_curve(content, obj);
        break;
    case CDR_OBJ_POLYGON:
        pdf_write_polygon(content, obj);
        break;
    case CDR_OBJ_TEXT:
        pdf_write_text(content, obj);
        break;
    case CDR_OBJ_BITMAP:
        pdf_write_image(w, content, obj, images);
        break;
    case CDR_OBJ_COMMON_SHAPE:
        pdf_write_curve(content, obj);
        break;
    default:
        break;
    }
}

/* ---------------------------------------------------------------------
 * Entry point
 * --------------------------------------------------------------------- */

int cdr_export_pdf(CDR *cdr, const char *filename)
{
    if (!cdr || cdr->page_count == 0)
        return -1;

    FILE *f = fopen(filename, "wb");
    if (!f)
        return -1;

    CDR_Page *page = &cdr->pages[0];
    g_page_w = svg_unit(page->width);
    g_page_h = svg_unit(page->height);

    PDF_Writer *w = pdf_writer_new(f);

    pdf_buf content;
    buf_init(&content);

    ImgResList images;
    imglist_init(&images);

    for (size_t i = page->layer_count; i-- > 0;)
    {
        CDR_Layer *layer = &page->layers[i];
        if (!layer->visible)
            continue;

        for (size_t j = layer->object_count; j-- > 0;)
            pdf_write_object(w, &content, &layer->objects[j], &images);
    }

    int content_id = pdf_write_stream_obj(w, NULL, (unsigned char *)content.data, content.size);
    buf_free(&content);

    /* Resources dictionary listing every embedded image XObject */
    pdf_buf res;
    buf_init(&res);
    buf_appendf(&res, "/ProcSet [/PDF /ImageC] ");
    if (images.count > 0)
    {
        buf_appendf(&res, "/XObject << ");
        for (int i = 0; i < images.count; i++)
            buf_appendf(&res, "/%s %d 0 R ", images.items[i].name, images.items[i].obj_id);
        buf_appendf(&res, ">>");
    }
    int res_id = pdf_begin_obj(w);
    fprintf(f, "<< %s >>\n", res.data);
    pdf_end_obj(w);
    buf_free(&res);
    free(images.items);

    /* Page / Pages / Catalog need each other's ids, so reserve first */
    int page_id = pdf_reserve_id(w);
    int pages_id = pdf_reserve_id(w);
    int catalog_id = pdf_reserve_id(w);

    double mb_w = g_page_w * PT_PER_MM;
    double mb_h = g_page_h * PT_PER_MM;

    pdf_begin_obj_with_id(w, page_id);
    fprintf(f,
            "<< /Type /Page /Parent %d 0 R /MediaBox [0 0 %.4f %.4f] "
            "/Resources %d 0 R /Contents %d 0 R >>\n",
            pages_id, mb_w, mb_h, res_id, content_id);
    pdf_end_obj(w);

    pdf_begin_obj_with_id(w, pages_id);
    fprintf(f, "<< /Type /Pages /Kids [%d 0 R] /Count 1 >>\n", page_id);
    pdf_end_obj(w);

    pdf_begin_obj_with_id(w, catalog_id);
    fprintf(f, "<< /Type /Catalog /Pages %d 0 R >>\n", pages_id);
    pdf_end_obj(w);

    pdf_writer_finish(w, catalog_id);
    fclose(f);
    return 0;
}