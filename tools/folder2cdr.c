#include <dirent.h> // برای خواندن محتویات پوشه در لینوکس/مک
#include <sys/stat.h> // برای بررسی نوع فایل
#include <string.h>
#include "zip/zip.h"
// #include "cdr/buffer.h" // برای CDR_Buffer
#include <stdlib.h>

// تابع کمکی برای اضافه کردن یک فایل به زیپ
static int add_file_to_zip(CDR_Zip_Archive *archive, const char *file_path, const char *zip_entry_name) {
    FILE *f = fopen(file_path, "rb");
    if (!f) {
        fprintf(stderr, "Error opening file for reading: %s\n", file_path);
        return -1;
    }

    // خواندن محتوای فایل
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    CDR_Buffer buffer;
    buffer.size = file_size;
    buffer.data = malloc(file_size);
    if (!buffer.data) {
        fclose(f);
        fprintf(stderr, "Memory allocation failed for file: %s\n", file_path);
        return -1;
    }
    if (fread(buffer.data, 1, file_size, f) != file_size) {
        fclose(f);
        free(buffer.data);
        fprintf(stderr, "Error reading file content: %s\n", file_path);
        return -1;
    }
    fclose(f);

    // اضافه کردن فایل به زیپ (نیاز به تابع کمکی در کتابخانه zip شما)
    // فرض کنید تابعی دارید: int cdr_zip_add_entry(CDR_Zip_Archive *archive, const char *entry_name, const void *data, size_t size);
    int result = cdr_zip_add_entry(archive, zip_entry_name, buffer.data, buffer.size);
    free(buffer.data);
    return result;
}


int cdr_zip_create_from_folder(const char *folder_path, const char *output_cdr_path) {
    // ۱. ایجاد یک فایل CDR جدید (یا پاک کردن فایل موجود)
    // نیاز به تابعی برای شروع یک آرشیو زیپ جدید داریم
    // فرض کنید تابعی داریم: CDR_Zip_Archive* cdr_zip_create(const char* output_path);
    CDR_Zip_Archive *archive = cdr_zip_create(output_cdr_path);
    if (!archive) {
        fprintf(stderr, "Failed to create new zip archive: %s\n", output_cdr_path);
        return -1;
    }

    // ۲. پیمایش پوشه ورودی
    // این قسمت بسته به سیستم عامل (ویندوز/لینوکس) متفاوت است
    #ifdef _WIN32
        // پیاده‌سازی برای ویندوز (مثلاً با FindFirstFile/FindNextFile)
        fprintf(stderr, "Windows folder traversal not implemented yet.\n");
        cdr_zip_close(archive); // بستن آرشیو حتی در صورت خطا
        return -1;
    #else
        // پیاده‌سازی برای لینوکس/مک با dirent.h
        DIR *dir;
        struct dirent *entry;
        char full_path[1024];

        dir = opendir(folder_path);
        if (!dir) {
            perror("Error opening input folder");
            cdr_zip_close(archive);
            return -1;
        }

        while ((entry = readdir(dir)) != NULL) {
            // نادیده گرفتن پوشه‌های فعلی و قبلی '.' و '..'
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;

            // ساخت مسیر کامل فایل
            snprintf(full_path, sizeof(full_path), "%s/%s", folder_path, entry->d_name);

            // بررسی اینکه آیا مسیر یک فایل معمولی است (و نه پوشه دیگر)
            struct stat st;
            if (stat(full_path, &st) == 0 && S_ISREG(st.st_mode)) {
                // اضافه کردن فایل به زیپ
                if (add_file_to_zip(archive, full_path, entry->d_name) != 0) {
                    // خطا در اضافه کردن فایل، بسته به نیاز می‌توان ادامه داد یا متوقف شد
                    fprintf(stderr, "Warning: Failed to add %s to zip.\n", entry->d_name);
                }
            }
        }
        closedir(dir);
    #endif

    // ۳. بستن آرشیو
    if (cdr_zip_close(archive) != 0) {
        fprintf(stderr, "Failed to close zip archive properly.\n");
        // ممکن است بخواهید فایل خروجی را حذف کنید یا علامت بزنید
        return -1;
    }

    return 0;
}

// تابع کمکی برای اضافه کردن فایل (نیاز به پیاده‌سازی در zip.c)
// int cdr_zip_add_entry(CDR_Zip_Archive *archive, const char *entry_name, const void *data, size_t size) { ... }
// تابع برای شروع آرشیو جدید (نیاز به پیاده‌سازی)
// CDR_Zip_Archive* cdr_zip_create(const char* output_path) { ... }
