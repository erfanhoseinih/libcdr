#include <stdio.h>
#include <cdr.h>

int main()
{
    printf("\n\n");

    CDR *cdr = cdr_open("./assets/shape-5/shape-5.cdr");

    printf("\n\n");

    cdr_print(cdr);

    cdr_destroy(cdr);

    return 0;
}
