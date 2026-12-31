#ifndef TERMATRIX_TEST_SUPPORT_H
#define TERMATRIX_TEST_SUPPORT_H

#include <stdio.h>

static int test_checks = 0;
static int test_failures = 0;

/* A helper function keeps the macros free of do/while (0), which MSVC flags as C4127. */
static int test_record(int condition, int required, const char *expression, const char *file,
                       int line) {
    test_checks += 1;
    if (condition == 0) {
        test_failures += 1;
        fprintf(stderr, "%s:%d: %s failed: %s\n", file, line,
                required != 0 ? "required check" : "check", expression);
    }
    return condition != 0;
}

#define CHECK(condition) test_record((condition) ? 1 : 0, 0, #condition, __FILE__, __LINE__)

#define REQUIRE(condition)                                                                         \
    if (test_record((condition) ? 1 : 0, 1, #condition, __FILE__, __LINE__) == 0) {                \
        return;                                                                                    \
    } else {                                                                                       \
        (void)0;                                                                                   \
    }

static int test_summary(const char *name) {
    if (test_failures == 0) {
        printf("%s: ok (%d checks)\n", name, test_checks);
        return 0;
    }
    fprintf(stderr, "%s: FAILED (%d of %d checks failed)\n", name, test_failures, test_checks);
    return 1;
}

#endif
