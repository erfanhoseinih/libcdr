#include "cdr.h"
#include "context.h"
#include "writer/writer.h"

int cdr_save(CDR *cdr, const char *path)
{
    if (!cdr || !path)
        return -1;

    if (cdr_open(cdr,path) != 0)
        return -1;

    if (cdr_write(cdr) != 0)
    {
        cdr_close(cdr);
        return -1;
    }

    cdr_close(cdr);
    return 0;
}
