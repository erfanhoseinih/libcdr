#include <stdlib.h>
#include "cdr.h"
#include "context.h"
#include "read.h"

int cdr_load(CDR *cdr, const char *path)
{
    if (!cdr || !path)
        return -1;

    if (cdr_open(cdr, path) != 0)
        return -1;

    if (cdr_read(cdr) != 0)
    {
        cdr_close(cdr);
        return -1;
    }

    return 0;
}
