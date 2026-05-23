#include <stdio.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "read.h"

int test_parse_empty_v27(void)
{
    const char *path = "tests/data/assets/v27/1_base/empty_document/empty_v27.cdr";
    CDR *cdr;
    cdr_open(cdr, path);

    if (!cdr)
    {
        printf("failed to open file\n");
        return 1;
    }

    cdr_read(cdr);

    if (cdr->version != 2700)
    {
        printf("wrong version: %d\n", cdr->version);
        return 1;
    }

    // if (cdr->page_count != 1)
    // {
    //     printf("wrong page count: %d\n", cdr->page_count);
    //     return 1;
    // }

    cdr_close(cdr);

    return 0;
}
