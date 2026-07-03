/*
 * folder2cdr.c
 *
 * ابزار خط فرمان برای بسته‌بندی محتویات یک پوشه (به صورت recursive) در
 * یک آرشیو زیپ، با استفاده از write API که به zip.c/zip.h (بر پایه‌ی
 * miniz) اضافه شد.
 *
 * توجه: فرمت CDR واقعی (CorelDRAW) بر پایه‌ی RIFF هست نه ZIP. این ابزار
 * صرفاً یک آرشیو ZIP معتبر می‌سازه؛ اگر خروجی قراره با CorelDRAW یا با
 * پارسر RIFF-based خودت باز بشه، این ابزار مناسب اون کار نیست.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#else
#include <dirent.h>
#endif

#include "zip/zip.h"

#ifndef _WIN32
/*
 * پیمایش recursive یک پوشه و اضافه کردن هر فایل معمولی به آرشیو.
 * base_path برای محاسبه‌ی مسیر نسبی (entry name داخل زیپ) استفاده می‌شه
 * تا ساختار پوشه‌ها داخل آرشیو حفظ بشه.
 */
static int add_folder_recursive(CDR_Zip_Archive *archive, const char *base_path,
                                 const char *current_path, int *had_error)
{
    DIR *dir = opendir(current_path);
    if (!dir)
    {
        perror("Error opening input folder");
        *had_error = 1;
        return -1;
    }

    struct dirent *entry;
    char full_path[1024];
    size_t base_len = strlen(base_path);

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        int n = snprintf(full_path, sizeof(full_path), "%s/%s", current_path, entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(full_path))
        {
            fprintf(stderr, "Path too long, skipping: %s\n", entry->d_name);
            *had_error = 1;
            continue;
        }

        /* lstat به عمد به‌جای stat: symlink ها را دنبال نمی‌کنیم تا از
         * حلقه‌ی بی‌نهایت روی symlink حلقوی جلوگیری بشه. */
        struct stat st;
        if (lstat(full_path, &st) != 0)
        {
            fprintf(stderr, "Warning: could not stat %s, skipping.\n", full_path);
            *had_error = 1;
            continue;
        }

        if (S_ISDIR(st.st_mode))
        {
            add_folder_recursive(archive, base_path, full_path, had_error);
        }
        else if (S_ISREG(st.st_mode))
        {
            /* مسیر نسبی نسبت به پوشه‌ی ریشه = نام entry داخل زیپ */
            const char *rel = full_path;
            if (base_len > 0 && strncmp(full_path, base_path, base_len) == 0)
            {
                rel = full_path + base_len;
                while (*rel == '/')
                    rel++;
            }

            if (cdr_zip_add_file(archive, rel, full_path) != 0)
            {
                fprintf(stderr, "Warning: failed to add %s to archive.\n", full_path);
                *had_error = 1;
            }
            else
            {
                printf("  + %s (%lld bytes)\n", rel, (long long)st.st_size);
            }
        }
        else
        {
            /* symlink، socket، device و غیره: نادیده گرفته می‌شن */
            fprintf(stderr, "Skipping non-regular entry: %s\n", full_path);
        }
    }

    closedir(dir);
    return 0;
}
#endif

int cdr_zip_create_from_folder(const char *folder_path, const char *output_cdr_path)
{
    if (!folder_path || !output_cdr_path)
        return -1;

    CDR_Zip_Archive archive;
    memset(&archive, 0, sizeof(archive));

    if (cdr_zip_create(&archive, output_cdr_path) != 0)
    {
        fprintf(stderr, "Failed to create archive: %s\n", output_cdr_path);
        return -1;
    }

    int had_error = 0;

    printf("Creating archive: %s\n", output_cdr_path);
    printf("Source folder:    %s\n", folder_path);

#ifdef _WIN32
    fprintf(stderr, "Windows folder traversal not implemented yet.\n");
    had_error = 1;
#else
    add_folder_recursive(&archive, folder_path, folder_path, &had_error);
#endif

    int total_entries = archive.num_entries;

    if (cdr_zip_close(&archive) != 0)
    {
        fprintf(stderr, "Failed to finalize/close archive: %s\n", output_cdr_path);
        had_error = 1;
    }

    printf("Total files added: %d\n", total_entries);

    return had_error ? -1 : 0;
}

#ifndef FOLDER2CDR_NO_MAIN
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <input_folder> <output.cdr>\n", argv[0]);
        return 1;
    }

    if (cdr_zip_create_from_folder(argv[1], argv[2]) != 0)
    {
        fprintf(stderr, "Failed to create archive: %s\n", argv[2]);
        return 1;
    }

    printf("Archive written successfully: %s\n", argv[2]);
    return 0;
}
#endif