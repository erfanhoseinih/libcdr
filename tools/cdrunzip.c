#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "zip/zip.h"

static void mkdir_if_needed(const char *path)
{
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        printf("Usage: %s input.cdr output_dir\n", argv[0]);
        return 1;
    }

    const char *input = argv[1];
    const char *outdir = argv[2];

    mkdir_if_needed(outdir);

    CDR_Zip * zip;
    if (cdr_zip_open(&zip, input) != 0)
    {
        printf("Failed to open CDR\n");
        return 1;
    }

    int count = cdr_zip_get_file_count(&zip);

    for (int i = 0; i < count; i++)
    {
        const char *name = cdr_zip_get_name(&zip, i);

        CDR_Buffer file = {0};
        if (cdr_zip_read_file(&zip, name, &file) != 0)
            continue;

        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", outdir, name);

        FILE *f = fopen(path, "wb");
        if (f)
        {
            fwrite(file.data, 1, file.size, f);
            fclose(f);
        }

        free(file.data);
    }

    cdr_zip_close(&zip);

    printf("Done\n");

    return 0;
}
