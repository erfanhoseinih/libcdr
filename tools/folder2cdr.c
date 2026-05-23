#include <stdio.h>
#include "zip/zip.h"

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        printf("Usage: %s input_folder output.cdr\n", argv[0]);
        return 1;
    }

    const char *folder = argv[1];
    const char *output = argv[2];

    if (cdr_zip_create_from_folder(folder, output) != 0)
    {
        printf("Failed to create CDR\n");
        return 1;
    }

    printf("Created: %s\n", output);

    return 0;
}
