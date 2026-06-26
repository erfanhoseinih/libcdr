#include <stdio.h>
#include <string.h>

/* اعلان دستی تست‌ها برای کامپایلر */
#define DECLARE_TEST_EMPTY(ver) int test_parse_empty_v##ver(void);

DECLARE_TEST_EMPTY(27) DECLARE_TEST_EMPTY(26) DECLARE_TEST_EMPTY(25) DECLARE_TEST_EMPTY(24) DECLARE_TEST_EMPTY(23)
DECLARE_TEST_EMPTY(22) DECLARE_TEST_EMPTY(21) DECLARE_TEST_EMPTY(20) DECLARE_TEST_EMPTY(19) DECLARE_TEST_EMPTY(18)
DECLARE_TEST_EMPTY(17) DECLARE_TEST_EMPTY(16) DECLARE_TEST_EMPTY(15) DECLARE_TEST_EMPTY(14) DECLARE_TEST_EMPTY(13)
DECLARE_TEST_EMPTY(12) DECLARE_TEST_EMPTY(11) DECLARE_TEST_EMPTY(10) DECLARE_TEST_EMPTY(9)  DECLARE_TEST_EMPTY(8)
DECLARE_TEST_EMPTY(7)  DECLARE_TEST_EMPTY(6)  DECLARE_TEST_EMPTY(5)

/* اعلان توابع خارجی (از سایر فایل‌ها) */
int test_zip_open(void);
int test_get_version_basic(void);
int test_get_version_size16(void);

/* قرارداد شما: 0 یعنی OK، غیرصفر یعنی FAIL */
static int run_test(const char *name, int (*test_func)(void), int verbose)
{
    int r = test_func();

    if (r == 0) {
        if (verbose) {
            printf("[OK]   %s\n", name);
        }
    } else {
        /* فقط خطاها همیشه چاپ شوند */
        printf("[FAIL] %s (rc=%d)\n", name, r);
    }

    return r;
}

#define RUN_TEST(name, fn) \
    do { total++; if (run_test((name), (fn), verbose) != 0) failed++; } while (0)

#define RUN_TEST_EMPTY(ver) \
    RUN_TEST("parse_empty_v" #ver, test_parse_empty_v##ver)

int main(int argc, char **argv)
{
    int verbose = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        }
    }

    int failed = 0;
    int total  = 0;

    RUN_TEST("get_version_basic",   test_get_version_basic);
    RUN_TEST("get_version_size16",  test_get_version_size16);
    RUN_TEST("zip_open",            test_zip_open);

    RUN_TEST_EMPTY(27); RUN_TEST_EMPTY(26); RUN_TEST_EMPTY(25); RUN_TEST_EMPTY(24); RUN_TEST_EMPTY(23);
    RUN_TEST_EMPTY(22); RUN_TEST_EMPTY(21); RUN_TEST_EMPTY(20); RUN_TEST_EMPTY(19); RUN_TEST_EMPTY(18);
    RUN_TEST_EMPTY(17); RUN_TEST_EMPTY(16); RUN_TEST_EMPTY(15); RUN_TEST_EMPTY(14); RUN_TEST_EMPTY(13);
    RUN_TEST_EMPTY(12); RUN_TEST_EMPTY(11); RUN_TEST_EMPTY(10); RUN_TEST_EMPTY(9);  RUN_TEST_EMPTY(8);
    RUN_TEST_EMPTY(7);  RUN_TEST_EMPTY(6);  RUN_TEST_EMPTY(5);

    if (failed) {
        printf("\n%d/%d tests failed\n", failed, total);
        return 1;
    }

    printf("\nAll tests passed (%d/%d)\n", total, total);
    return 0;
}
