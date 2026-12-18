#ifndef RNG_H
#define RNG_H

#include <stdint.h>
#include <time.h>

#define RNG_SEED_MIX 0x9E3779B97F4A7C15ULL

static inline uint64_t RngSeed(int tid) {
    uint64_t seed = (uint64_t)time(NULL) ^ (RNG_SEED_MIX * (uint64_t)(tid + 1));
    return seed ? seed : RNG_SEED_MIX; // garante que nunca comece em 0
}

static inline uint64_t RngNext(uint64_t *state) {
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *state = x;
    return x;
}

static inline int RngInt(uint64_t *state, int max) {
    return (int)(RngNext(state) % (uint64_t)max);
}

static inline double RngDouble(uint64_t *state) {
    return (double)RngNext(state) / (double)UINT64_MAX;
}

#endif