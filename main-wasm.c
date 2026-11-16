#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cdr/cdr.h>
#include <emscripten.h>

/*
 * input  : مسیر فایل .cdr (در FS مجازی یا واقعی)
 * output : مسیر پایه‌ی خروجی. اگه با .svg یا .pdf تموم بشه، پسوند حذف می‌شه
 *          و هر دو فایل <base>.svg و <base>.pdf ساخته می‌شن.
 * return : 0 موفق، مقدار منفی = خطا
 */
EMSCRIPTEN_KEEPALIVE
int convert_cdr(const char *input, const char *output)
{
    if (!input || !output || !*input || !*output)
        return -1;

    char base[1024];
    size_t len = strlen(output);
    if (len >= sizeof(base) - 5)
        return -2;
    memcpy(base, output, len + 1);

    if (len > 4 && (strcmp(base + len - 4, ".svg") == 0 ||
                    strcmp(base + len - 4, ".pdf") == 0))
        base[len - 4] = '\0';

    char svg_path[1100], pdf_path[1100];
    snprintf(svg_path, sizeof(svg_path), "%s.svg", base);
    snprintf(pdf_path, sizeof(pdf_path), "%s.pdf", base);

    CDR *cdr = cdr_create();
    if (!cdr)
        return -3;

    int rc = 0;

    if (cdr_load(cdr, input) != 0)   /* اگه API تو برعکسه (true = موفق)، شرط رو برعکس کن */
    {
        rc = -4;
        goto done;
    }

    if (cdr_export_svg(cdr, svg_path) != 0)
        rc = -5;

    if (cdr_export_pdf(cdr, pdf_path) != 0 && rc == 0)
        rc = -6;

done:
    cdr_destroy(cdr);
    return rc;
}