#include "seqopt.h"

#define SPLITMIX64_INCREMENT 0x9E3779B97F4A7C15ULL
#define SPLITMIX64_MUL1      0xBF58476D1CE4E5B9ULL
#define SPLITMIX64_MUL2      0x94D049BB133111EBULL
#define SPLITMIX64_SHIFT1    30
#define SPLITMIX64_SHIFT2    27
#define SPLITMIX64_SHIFT3    31
#define RNG_UNIFORM_SHIFT    11
#define RNG_UNIFORM_SCALE    (1.0 / 9007199254740992.0)

void seqopt_rng_seed(uint64_t *rng, uint64_t seed) {
    *rng = seed;
}

uint64_t seqopt_rng_next(uint64_t *rng) {
    uint64_t z = (*rng += SPLITMIX64_INCREMENT);
    z = (z ^ (z >> SPLITMIX64_SHIFT1)) * SPLITMIX64_MUL1;
    z = (z ^ (z >> SPLITMIX64_SHIFT2)) * SPLITMIX64_MUL2;
    return z ^ (z >> SPLITMIX64_SHIFT3);
}

double seqopt_rng_uniform(uint64_t *rng) {
    return (double)(seqopt_rng_next(rng) >> RNG_UNIFORM_SHIFT) * RNG_UNIFORM_SCALE;
}

int seqopt_rng_range(uint64_t *rng, int min, int max) {
    if (max <= min) return min;
    uint64_t span = (uint64_t)((int64_t)max - (int64_t)min);
    return min + (int)(seqopt_rng_next(rng) % span);
}