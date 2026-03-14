

#ifndef CDR_IO_H
#define CDR_IO_H


#include "structs.h"


CDR cdr_open(char *filename);

CDR cdr_extract(CDR cdr);

void cdr_close(CDR cdr);

#endif
