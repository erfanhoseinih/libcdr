#include <string.h>
#include <stdarg.h>

#include "pdf_internal.h"

void buf_init(pdf_buf *b)
{
    b->capacity = 4096;
    b->data = malloc(b->capacity);
    b->size = 0;
    b->data[0] = '\0';
}

void buf_free(pdf_buf *b)
{
    free(b->data);
    b->data = NULL;
    b->size = b->capacity = 0;
}

void buf_appendf(pdf_buf *b, const char *fmt, ...)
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

PDF_Writer *pdf_writer_new(FILE *f)
{
    PDF_Writer *w = calloc(1, sizeof(PDF_Writer));
    w->f = f;
    w->obj_capacity = 64;
    w->offsets = malloc(sizeof(long) * w->obj_capacity);
    w->obj_count = 0;
    w->offsets[w->obj_count++] = 0; /* object 0: free list head */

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

int pdf_reserve_id(PDF_Writer *w)
{
    pdf_grow(w);
    int id = w->obj_count++;
    w->offsets[id] = -1;
    return id;
}

void pdf_begin_obj_with_id(PDF_Writer *w, int id)
{
    w->offsets[id] = ftell(w->f);
    fprintf(w->f, "%d 0 obj\n", id);
}

int pdf_begin_obj(PDF_Writer *w)
{
    pdf_grow(w);
    int id = w->obj_count++;
    w->offsets[id] = ftell(w->f);
    fprintf(w->f, "%d 0 obj\n", id);
    return id;
}

void pdf_end_obj(PDF_Writer *w)
{
    fprintf(w->f, "endobj\n");
}

int pdf_write_stream_obj(PDF_Writer *w, const char *dict_extra,
                          const unsigned char *data, size_t len)
{
    int id = pdf_begin_obj(w);
    fprintf(w->f, "<< %s /Length %zu >>\nstream\n", dict_extra ? dict_extra : "", len);
    fwrite(data, 1, len, w->f);
    fprintf(w->f, "\nendstream\n");
    pdf_end_obj(w);
    return id;
}

void pdf_writer_finish(PDF_Writer *w, int catalog_id)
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