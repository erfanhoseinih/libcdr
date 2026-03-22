#ifndef CDR_IO_H
#define CDR_IO_H

#include "structs.h"

int cdr_extract(CDR *cdr);

CDR *cdr_open(const char *path);

void cdr_close(CDR *cdr);

void cdr_destroy(CDR *cdr);

#endif
