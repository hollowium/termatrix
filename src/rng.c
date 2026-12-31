#include "cmatrix/rng.h"

void cm_rng_seed(cm_rng *rng, uint64_t seed) {
    rng->state = seed;
}

uint64_t cm_rng_next(cm_rng *rng) {
    uint64_t z;

    rng->state += UINT64_C(0x9E3779B97F4A7C15);
    z = rng->state;
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

uint32_t cm_rng_range(cm_rng *rng, uint32_t bound) {
    uint64_t threshold;
    uint64_t value;

    if (bound <= 1U) {
        return 0U;
    }

    /* Reject the low tail so every result is equally likely. */
    threshold = (UINT64_C(0) - (uint64_t)bound) % (uint64_t)bound;
    do {
        value = cm_rng_next(rng);
    } while (value < threshold);
    return (uint32_t)(value % (uint64_t)bound);
}

double cm_rng_unit(cm_rng *rng) {
    return (double)(cm_rng_next(rng) >> 11) * (1.0 / 9007199254740992.0);
}
