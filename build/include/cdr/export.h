#ifndef CDR_EXPORT_H
#define CDR_EXPORT_H

#include <stddef.h>
#include <stdint.h>

typedef struct CDR CDR;

 
int cdr_export_svg(CDR *cdr, const char *filename);

int cdr_export_pdf(CDR *cdr, const char *filename);

 
// int cdr_export_svg_buffer(const CDR *cdr, size_t page, uint8_t **out, size_t *size);
// int cdr_export_pdf_buffer(const CDR *cdr, uint8_t **out, size_t *size);

// void cdr_buffer_release(void *buf);

#endif