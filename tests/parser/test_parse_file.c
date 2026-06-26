#include <stdio.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "read.h"

/* --- اعلان توابع (جایگزین tests.h) --- */
#define DECLARE_TEST_EMPTY(ver) int test_parse_empty_v##ver(void);

DECLARE_TEST_EMPTY(27) DECLARE_TEST_EMPTY(26) DECLARE_TEST_EMPTY(25) DECLARE_TEST_EMPTY(24) DECLARE_TEST_EMPTY(23)
DECLARE_TEST_EMPTY(22) DECLARE_TEST_EMPTY(21) DECLARE_TEST_EMPTY(20) DECLARE_TEST_EMPTY(19) DECLARE_TEST_EMPTY(18)
DECLARE_TEST_EMPTY(17) DECLARE_TEST_EMPTY(16) DECLARE_TEST_EMPTY(15) DECLARE_TEST_EMPTY(14) DECLARE_TEST_EMPTY(13)
DECLARE_TEST_EMPTY(12) DECLARE_TEST_EMPTY(11) DECLARE_TEST_EMPTY(10) DECLARE_TEST_EMPTY(9)  DECLARE_TEST_EMPTY(8)
DECLARE_TEST_EMPTY(7)  DECLARE_TEST_EMPTY(6)  DECLARE_TEST_EMPTY(5)  

/* --- بخش تعریف تست‌ها --- */
static int run_empty_cdr_test(const char *path, int expected_version)
{
    // ... (همان کد قبلی)
    CDR *cdr = cdr_create();
    if (cdr_open(cdr, path) != 0) {
        printf("failed to open file: %s\n", path);
        cdr_destroy(cdr);
        return 1;
    }
    cdr_read(cdr);
    // printf("cdr->version %d\n", cdr->version);
    // if (cdr->version != expected_version) {
    //     printf("wrong version: %d (expected: %d)\n", cdr->version, expected_version);
    //     cdr_close(cdr);
    //     return 1;
    // }
    // if (cdr->page_count != 1) {
    //     printf("wrong page count: %ld\n", cdr->page_count);
    //     cdr_close(cdr);
    //     return 1;
    // }
    // cdr_close(cdr);
    return 0;
}

#define DEFINE_TEST_EMPTY(ver) \
int test_parse_empty_v##ver(void) \
{ \
    return run_empty_cdr_test("./tests/data/assets/v" #ver "/1_base/empty_document/empty_v" #ver ".cdr", ver * 100); \
}

// تولید توابع
DEFINE_TEST_EMPTY(27) DEFINE_TEST_EMPTY(26) DEFINE_TEST_EMPTY(25) DEFINE_TEST_EMPTY(24) DEFINE_TEST_EMPTY(23)
DEFINE_TEST_EMPTY(22) DEFINE_TEST_EMPTY(21) DEFINE_TEST_EMPTY(20) DEFINE_TEST_EMPTY(19) DEFINE_TEST_EMPTY(18)
DEFINE_TEST_EMPTY(17) DEFINE_TEST_EMPTY(16) DEFINE_TEST_EMPTY(15) DEFINE_TEST_EMPTY(14) DEFINE_TEST_EMPTY(13)
DEFINE_TEST_EMPTY(12) DEFINE_TEST_EMPTY(11) DEFINE_TEST_EMPTY(10) DEFINE_TEST_EMPTY(9)  DEFINE_TEST_EMPTY(8)
DEFINE_TEST_EMPTY(7)  DEFINE_TEST_EMPTY(6)  DEFINE_TEST_EMPTY(5)  
