#include "pdf_internal.h"

double g_pdf_page_w, g_pdf_page_h;
CDR_Context_Color_Setting *g_pdf_color_profile;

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

int cdr_export_pdf(CDR *cdr, const char *filename)
{
    if (!cdr || cdr->page_count == 0)
        return -1;

    FILE *f = fopen(filename, "wb");
    if (!f)
        return -1;

    g_pdf_color_profile = cdr->context->resources.color;
    CDR_Page *page = &cdr->pages[0];
    g_pdf_page_w = svg_unit(page->width);
    g_pdf_page_h = svg_unit(page->height);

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

    int page_id = pdf_reserve_id(w);
    int pages_id = pdf_reserve_id(w);
    int catalog_id = pdf_reserve_id(w);

    double mb_w = g_pdf_page_w * PT_PER_MM;
    double mb_h = g_pdf_page_h * PT_PER_MM;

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