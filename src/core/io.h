#ifndef CDR_IO_H
#define CDR_IO_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "cdr.h"

CDR_File *cdr_io_open(const char *path);

size_t cdr_io_file_size(CDR_File *file);

int cdr_io_write_file(CDR_File *file, const CDR_Buffer *in);

int cdr_io_write_buffer_to_path(const char *path, const CDR_Buffer *buf);

int cdr_io_read_file(CDR_File *file, CDR_Buffer *out);

int cdr_io_read_range(CDR_File *file, CDR_Buffer *out, size_t offset, size_t size);

void cdr_io_free(CDR_Buffer *file);

#endif
