#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zip/zip.h" // اصلاح مسیر اینکلود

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
    if (!out) {
        perror("Failed to open output file");
        return 1;
    }

    unsigned char delimiter[16];
    memset(delimiter, 0xFF, sizeof(delimiter));

    // ۱. استفاده از ساختار صحیح مطابق zip.h
    CDR_Zip_Archive archive = {0};

    // ۲. پاس دادن آدرس ساختار به تابع open
    if (cdr_zip_open(&archive, input) != 0) {
        fprintf(stderr, "Failed to open CDR: %s\n", input);
        fclose(out);
        return 1;
    }

    // ۳. استفاده از نام تابع صحیح (num_entries)
    int count = cdr_zip_num_entries(&archive);

    for (int i = 0; i < count; i++)
    {
        // ۴. اصلاح تمام فراخوانی‌ها برای استفاده از آدرس archive
        const char *name = cdr_zip_get_name(&archive, i);
        if (!name) continue;

        CDR_Buffer file = {0};
        if (cdr_zip_read_file(&archive, name, &file) != 0)
            continue;

        fwrite(delimiter, 1, 16, out);
        fwrite(file.data, 1, file.size, out);

        // آزاد کردن حافظه بافر اختصاص یافته توسط کتابخانه
        if (file.data) {
            free(file.data);
        }
    }

    fclose(out);
    
    // ۵. بستن آرشیو با آدرس ساختار
    cdr_zip_close(&archive);

    printf("Concatenation complete. Output: %s\n", output);

    return 0;
}
