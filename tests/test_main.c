#include <stdio.h>

/* tests from other files */

int test_zip_open(void);

int test_detect_format_riff(void);
int test_detect_format_zip(void);

int test_get_version_basic(void);
int test_get_version_size16(void);

int test_detect_version_riff(void);

int test_parse_empty_v27(void);

static int run_test(const char *name, int (*test_func)(void))
{
    printf("Running %s... ", name);

    int r = test_func();

    if (r == 0)
        printf("OK\n");
    else
        printf("FAIL\n");

    return r;
}

int main(void)
{
    int failed = 0;

    /* detect.c tests */

    // failed += run_test("detect_format_riff", test_detect_format_riff);
    // failed += run_test("detect_format_zip", test_detect_format_zip);

    failed += run_test("get_version_basic", test_get_version_basic);
    failed += run_test("get_version_size16", test_get_version_size16);

    // failed += run_test("detect_version_riff", test_detect_version_riff);

    /* archive tests */

    failed += run_test("zip_open", test_zip_open);
 
    // failed += run_test("parse_empty_v27", test_parse_empty_v27);

    if (failed)
    {
        printf("\nTests failed: %d\n", failed);
        return 1;
    }

    printf("\nAll tests passed\n");
    return 0;
}
