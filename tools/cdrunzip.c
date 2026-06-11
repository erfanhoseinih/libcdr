#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "zip/zip.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <errno.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

static void mkdir_if_needed(const char *path)
{
    if (!path || !*path)
        return;
    MKDIR(path);
}

static void make_parent_dirs(const char *filepath)
{
    char tmp[1024];
    size_t len = strlen(filepath);

    if (len >= sizeof(tmp))
        return;

    strcpy(tmp, filepath);

    for (size_t i = 1; i < len; i++)
    {
        if (tmp[i] == '/' || tmp[i] == '\\')
        {
            char old = tmp[i];
            tmp[i] = '\0';
            mkdir_if_needed(tmp);
            tmp[i] = old;
        }
    }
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

    CDR_Zip_Archive archive = {0};

    if (cdr_zip_open(&archive, input) != 0)
    {
        printf("Failed to open CDR: %s\n", input);
        return 1;
    }

    int count = cdr_zip_num_entries(&archive);
    printf("Entries: %d\n", count);

    for (int i = 0; i < count; i++)
    {
        const char *name = cdr_zip_get_name(&archive, i);
        if (!name || !*name)
            continue;

        char outpath[1024];
        snprintf(outpath, sizeof(outpath), "%s/%s", outdir, name);

        size_t name_len = strlen(name);

        // اگر entry خودش directory باشد
        if (name[name_len - 1] == '/' || name[name_len - 1] == '\\')
        {
            make_parent_dirs(outpath);
            mkdir_if_needed(outpath);
            printf("dir  %s\n", outpath);
            continue;
        }

        make_parent_dirs(outpath);

        CDR_Buffer file = {0};
        if (cdr_zip_read_file(&archive, name, &file) != 0)
        {
            printf("skip %s (read failed)\n", name);
            continue;
        }

        FILE *f = fopen(outpath, "wb");
        if (!f)
        {
            printf("skip %s (cannot write %s)\n", name, outpath);
            free(file.data);
            continue;
        }

        fwrite(file.data, 1, file.size, f);
        fclose(f);

        printf("file %s (%zu bytes)\n", outpath, file.size);

        free(file.data);
    }

    cdr_zip_close(&archive);

    printf("Done\n");
    return 0;
}
