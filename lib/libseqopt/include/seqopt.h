#ifndef SEQOPT_H
#define SEQOPT_H

#include <stdint.h>
#include <stddef.h>

// Random number generator functions
void     seqopt_rng_seed(uint64_t *rng, uint64_t seed);
uint64_t seqopt_rng_next(uint64_t *rng);
double   seqopt_rng_uniform(uint64_t *rng);
int      seqopt_rng_range(uint64_t *rng, int min, int max);

// Function pointer contracts
typedef double   (*SeqOptFitnessFunction)(const uint8_t *nodes, size_t n_nodes, const void *data);
typedef uint8_t* (*SeqOptMethod)(uint64_t *rng, uint8_t *nodes, size_t n_nodes);
typedef uint8_t* (*SeqOptCrossover)(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes);

// SA functions
// lib/libseqopt/include/seqopt.h
uint8_t* seqopt_insert_operator(uint64_t *rng, uint8_t *nodes, size_t n_nodes);
uint8_t* seqopt_swap_operator(uint64_t *rng, uint8_t *nodes, size_t n_nodes);
uint8_t* seqopt_random_operator(uint64_t *rng, uint8_t *nodes, size_t n_nodes);



void seqopt_simulated_annealing(
    uint64_t *rng,
    uint8_t *nodes,
    size_t n_nodes,
    double initial_temp,
    double final_temp,
    double cooling_rate,
    size_t max_iterations,
    SeqOptFitnessFunction fitness_function,
    const void *fitness_data,
    SeqOptMethod method
);

// GA functions
uint8_t* seqopt_crossover_ox(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes);
uint8_t* seqopt_crossover_cx(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes);
uint8_t* seqopt_crossover_gnx(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes);
uint8_t* seqopt_crossover_pmx(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes);

void seqopt_genetic_algorithm(
    uint64_t *rng,
    uint8_t *nodes,
    size_t n_nodes,
    size_t population_size,
    double mutation_rate,
    size_t max_generations,
    SeqOptFitnessFunction fitness_function,
    const void *fitness_data,
    SeqOptCrossover crossover,
    SeqOptMethod mutation
);

#endif // SEQOPT_H 