#ifndef CDR_IO_H
#define CDR_IO_H

#include "cdr.h"
#include "codec.h"

 
/* open cdr context */
int cdr_open(CDR *cdr, const char *path);

/* close and free cdr context */
void cdr_close(
    CDR *cdr
);

#endif
