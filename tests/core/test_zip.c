#include <stdio.h>
#include "zip.h"

int test_zip_open(void)
{
    CDR_Zip_Archive zip;

    if (cdr_zip_open(&zip, "tests/data/assets/v27/1_base/empty_document/empty_v27.cdr") != 0)
    {
        printf("zip open failed\n");
        return -1;
    }

    printf("entries: %d\n", cdr_zip_num_entries(&zip));

    cdr_zip_close(&zip);

    return 0;
}
