#ifndef CDR_PDF_INTERNAL_H
#define CDR_PDF_INTERNAL_H

#include <stdio.h>
#include <stdlib.h>

#include "cdr.h"
#include "font.h"

/* ---------------------------------------------------------------------
 * صفحه و واحدها (مشترک بین همه‌ی فایل‌های pdf_*.c)
 * --------------------------------------------------------------------- */

extern double g_pdf_page_w, g_pdf_page_h;

#define PT_PER_MM 2.834645669291339

/*
 * TODO: این باید هماهنگ با نسخه‌ی درست‌شده‌ی svg_unit (/100000، نه /10000)
 * باشه که قبلاً برای rect/bitmap/font اصلاح کردیم. الان عمداً همون
 * /10000 قدیمی نگه داشته شده تا این تقسیم‌بندی هیچ رفتاری رو عوض نکنه؛
 * وقتی اصلاحش کردی، این خط تنها جاییه که باید عوض بشه.
 */
static inline double svg_unit(double v) { return (v / 10000.0); }
static inline double PX(double svg_x) { return svg_x * PT_PER_MM; }
static inline double PY(double svg_y) { return (g_pdf_page_h - svg_y) * PT_PER_MM; }

/* ---------------------------------------------------------------------
 * بافر رشد‌پذیر برای content stream صفحه
 * --------------------------------------------------------------------- */

typedef struct
{
    char *data;
    size_t size;
    size_t capacity;
} pdf_buf;

void buf_init(pdf_buf *b);
void buf_free(pdf_buf *b);
void buf_appendf(pdf_buf *b, const char *fmt, ...);

/* ---------------------------------------------------------------------
 * نویسنده‌ی سطح‌پایین PDF: object id ها، xref، trailer
 * --------------------------------------------------------------------- */

typedef struct
{
    FILE *f;
    long *offsets;
    int obj_count;
    int obj_capacity;
} PDF_Writer;

PDF_Writer *pdf_writer_new(FILE *f);
int pdf_reserve_id(PDF_Writer *w);
void pdf_begin_obj_with_id(PDF_Writer *w, int id);
int pdf_begin_obj(PDF_Writer *w);
void pdf_end_obj(PDF_Writer *w);
int pdf_write_stream_obj(PDF_Writer *w, const char *dict_extra,
                          const unsigned char *data, size_t len);
void pdf_writer_finish(PDF_Writer *w, int catalog_id);

/* ---------------------------------------------------------------------
 * عملگرهای path + استایل (fill/stroke) + paint operator
 * --------------------------------------------------------------------- */

void pdf_moveto(pdf_buf *b, double svg_x, double svg_y);
void pdf_lineto(pdf_buf *b, double svg_x, double svg_y);
void pdf_curveto(pdf_buf *b, double x1, double y1, double x2, double y2, double x3, double y3);
void pdf_close(pdf_buf *b);

typedef struct
{
    int has_fill;
    int has_stroke;
} PaintFlags;

/* TODO: fill_opacity/stroke_opacity نادیده گرفته می‌شن (نیازمند ExtGState). */
PaintFlags pdf_write_style(pdf_buf *b, CDR_Object *obj);
const char *pdf_paint_op(PaintFlags pf);

/* ---------------------------------------------------------------------
 * اشکال
 * --------------------------------------------------------------------- */

void pdf_write_curve(pdf_buf *content, CDR_Object *obj);
void pdf_write_rect(pdf_buf *content, CDR_Object *obj);
void pdf_write_ellipse(pdf_buf *content, CDR_Object *obj);
void pdf_write_polygon(pdf_buf *content, CDR_Object *obj);

/* ---------------------------------------------------------------------
 * متن
 * --------------------------------------------------------------------- */

void pdf_write_text(pdf_buf *content, CDR_Object *obj);

/* ---------------------------------------------------------------------
 * تصاویر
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

void imglist_init(ImgResList *l);
void imglist_push(ImgResList *l, const char *name, int obj_id);

void pdf_write_image(PDF_Writer *w, pdf_buf *content, CDR_Object *obj, ImgResList *images);

#endif /* CDR_PDF_INTERNAL_H */