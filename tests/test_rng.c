#include "termatrix/rng.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "test_support.h"

static void test_known_sequence(void) {
    tm_rng rng;

    tm_rng_seed(&rng, UINT64_C(0));
    CHECK(tm_rng_next(&rng) == UINT64_C(0xE220A8397B1DCDAF));
    CHECK(tm_rng_next(&rng) == UINT64_C(0x6E789E6AA1B965F4));
    CHECK(tm_rng_next(&rng) == UINT64_C(0x06C45D188009454F));
    CHECK(tm_rng_next(&rng) == UINT64_C(0xF88BB8A8724C81EC));
}

static void test_repeatability(void) {
    tm_rng first;
    tm_rng second;
    tm_rng third;
    int index;

    tm_rng_seed(&first, UINT64_C(123456789));
    tm_rng_seed(&second, UINT64_C(123456789));
    tm_rng_seed(&third, UINT64_C(987654321));
    for (index = 0; index < 100; index += 1) {
        CHECK(tm_rng_next(&first) == tm_rng_next(&second));
    }
    CHECK(tm_rng_next(&first) != tm_rng_next(&third));
}

static void test_range(void) {
    static const uint32_t bounds[] = {2U, 3U, 10U, 100U, 256U, 1000U, UINT32_MAX};
    size_t bound_index;
    tm_rng rng;

    tm_rng_seed(&rng, UINT64_C(7));
    CHECK(tm_rng_range(&rng, 0U) == 0U);
    CHECK(tm_rng_range(&rng, 1U) == 0U);
    for (bound_index = 0U; bound_index < sizeof(bounds) / sizeof(bounds[0]); bound_index += 1U) {
        uint32_t bound = bounds[bound_index];
        uint32_t maximum = 0U;
        int index;

        for (index = 0; index < 2000; index += 1) {
            uint32_t value = tm_rng_range(&rng, bound);

            CHECK(value < bound);
            if (value > maximum) {
                maximum = value;
            }
        }
        CHECK(maximum > 0U);
    }
}

static void test_range_covers_small_bounds(void) {
    tm_rng rng;
    bool seen_two[2] = {false, false};
    bool seen_ten[10] = {false};
    int index;

    tm_rng_seed(&rng, UINT64_C(99));
    for (index = 0; index < 200; index += 1) {
        seen_two[tm_rng_range(&rng, 2U)] = true;
    }
    CHECK(seen_two[0]);
    CHECK(seen_two[1]);
    for (index = 0; index < 1000; index += 1) {
        seen_ten[tm_rng_range(&rng, 10U)] = true;
    }
    for (index = 0; index < 10; index += 1) {
        CHECK(seen_ten[index]);
    }
}

static void test_unit_interval(void) {
    tm_rng rng;
    double sum = 0.0;
    int index;

    tm_rng_seed(&rng, UINT64_C(2026));
    for (index = 0; index < 10000; index += 1) {
        double value = tm_rng_unit(&rng);

        CHECK(value >= 0.0);
        CHECK(value < 1.0);
        sum += value;
    }
    CHECK(sum > 4500.0);
    CHECK(sum < 5500.0);
}

int main(void) {
    test_known_sequence();
    test_repeatability();
    test_range();
    test_range_covers_small_bounds();
    test_unit_interval();
    return test_summary("rng");
}
