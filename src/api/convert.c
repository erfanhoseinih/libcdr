#include <stdlib.h>
#include "cdr.h"

int cdr_convert_svg(const char *cdr_file, const char *svg_file)
{
    if (!cdr_file || !svg_file)
        return -1;

    CDR *cdr = cdr_create();
    if (!cdr)
        return -1;

    if (cdr_load(cdr, cdr_file) != 0)
    {
        cdr_destroy(cdr);
        return -1;
    }

    if (cdr_export_svg(cdr, svg_file) != 0)
    {
        cdr_destroy(cdr);
        return -1;
    }

    cdr_destroy(cdr);
    return 0;
}
