#ifndef TERMATRIX_RNG_H
#define TERMATRIX_RNG_H

#include <stdint.h>

/** Deterministic SplitMix64 generator. Zero-initialize, then call tm_rng_seed. */
typedef struct {
    uint64_t state;
} tm_rng;

/** Seed the generator. Every seed, including zero, is valid. */
void tm_rng_seed(tm_rng *rng, uint64_t seed);

/** Return the next 64-bit value. */
uint64_t tm_rng_next(tm_rng *rng);

/** Return an unbiased value in [0, bound). Returns 0 when bound is 0. */
uint32_t tm_rng_range(tm_rng *rng, uint32_t bound);

/** Return a double in [0.0, 1.0). */
double tm_rng_unit(tm_rng *rng);

#endif
