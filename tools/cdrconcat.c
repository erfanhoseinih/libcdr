#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zip.h"

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        printf("Usage: %s input.cdr output.bin\n", argv[0]);
        return 1;
    }

    const char *input = argv[1];
    const char *output = argv[2];

    FILE *out = fopen(output, "wb");
    if (!out)
        return 1;

    unsigned char delimiter[16];
    memset(delimiter, 0xFF, sizeof(delimiter));

    CDR_Zip * zip;

    if (cdr_zip_open(&zip, input) != 0)
        return 1;

    int count = cdr_zip_get_file_count(&zip);

    for (int i = 0; i < count; i++)
    {
        const char *name = cdr_zip_get_name(&zip, i);

        CDR_Buffer file = {0};
        if (cdr_zip_read_file(&zip, name, &file) != 0)
            continue;

        fwrite(delimiter, 1, 16, out);
        fwrite(file.data, 1, file.size, out);

        free(file.data);
    }

    fclose(out);
    cdr_zip_close(&zip);

    printf("Output: %s\n", output);

    return 0;
}
