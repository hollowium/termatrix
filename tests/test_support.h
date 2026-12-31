#ifndef TERMATRIX_TEST_SUPPORT_H
#define TERMATRIX_TEST_SUPPORT_H

#include <stdio.h>

static int test_checks = 0;
static int test_failures = 0;

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        test_checks += 1;                                                                          \
        if (!(condition)) {                                                                        \
            test_failures += 1;                                                                    \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition);          \
        }                                                                                          \
    } while (0)

#define REQUIRE(condition)                                                                         \
    do {                                                                                           \
        test_checks += 1;                                                                          \
        if (!(condition)) {                                                                        \
            test_failures += 1;                                                                    \
            fprintf(stderr, "%s:%d: required check failed: %s\n", __FILE__, __LINE__, #condition); \
            return;                                                                                \
        }                                                                                          \
    } while (0)

static int test_summary(const char *name) {
    if (test_failures == 0) {
        printf("%s: ok (%d checks)\n", name, test_checks);
        return 0;
    }
    fprintf(stderr, "%s: FAILED (%d of %d checks failed)\n", name, test_failures, test_checks);
    return 1;
}

#endif
