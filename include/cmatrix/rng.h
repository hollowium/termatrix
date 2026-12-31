#ifndef CMATRIX_RNG_H
#define CMATRIX_RNG_H

#include <stdint.h>

/** Deterministic SplitMix64 generator. Zero-initialize, then call cm_rng_seed. */
typedef struct {
    uint64_t state;
} cm_rng;

/** Seed the generator. Every seed, including zero, is valid. */
void cm_rng_seed(cm_rng *rng, uint64_t seed);

/** Return the next 64-bit value. */
uint64_t cm_rng_next(cm_rng *rng);

/** Return an unbiased value in [0, bound). Returns 0 when bound is 0. */
uint32_t cm_rng_range(cm_rng *rng, uint32_t bound);

/** Return a double in [0.0, 1.0). */
double cm_rng_unit(cm_rng *rng);

#endif
