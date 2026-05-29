#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "zip/zip.h"

// برای سازگاری با سیستم‌های مختلف (ویندوز/لینوکس)
#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#define MKDIR(path) mkdir(path, 0755)
#endif

static void mkdir_if_needed(const char *path)
{
    MKDIR(path);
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

    // ۱. تعریف نمونه ساختار آرشیو (به جای CDR_Zip*)
    CDR_Zip_Archive archive = {0}; 

    // ۲. استفاده از آدرس ساختار در تابع open
    if (cdr_zip_open(&archive, input) != 0)
    {
        printf("Failed to open CDR\n");
        return 1;
    }

    // ۳. استفاده از نام تابع درست طبق هدر
    int count = cdr_zip_num_entries(&archive);

    for (int i = 0; i < count; i++)
    {
        const char *name = cdr_zip_get_name(&archive, i);
        if (!name) continue;

        CDR_Buffer file = {0};
        
        // ۴. خواندن فایل با استفاده از آرشیو
        if (cdr_zip_read_file(&archive, name, &file) != 0)
            continue;

        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", outdir, name);

        FILE *f = fopen(path, "wb");
        if (f)
        {
            fwrite(file.data, 1, file.size, f);
            fclose(f);
        }

        // آزادسازی حافظه بافر (اگر در implementation شما نیاز است)
        free(file.data);
    }

    // ۵. بستن آرشیو
    cdr_zip_close(&archive);

    printf("Done\n");

    return 0;
}
