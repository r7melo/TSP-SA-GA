#include <stdlib.h>
#include <string.h>
#include "seqopt.h"
#include "logger.h"

static uint8_t* generate_random_perm(uint64_t *rng, const uint8_t *base, size_t n_nodes) {
    uint8_t *perm = malloc(n_nodes);
    if (!perm) return NULL;

    memcpy(perm, base, n_nodes);

    // Fisher-Yates
    for (size_t i = n_nodes - 1; i > 0; i--) {
        size_t r = (size_t)seqopt_rng_range(rng, 0, (int)(i + 1));
        uint8_t temp = perm[i];
        perm[i] = perm[r];
        perm[r] = temp;
    }

    return perm;
}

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
) {
    if (!rng || !nodes || !fitness_function || !crossover) return;
    if (n_nodes == 0 || population_size < 2) return;

    uint8_t **population = calloc(population_size, sizeof(uint8_t*));
    double *fitness = malloc(population_size * sizeof(double));
    if (!population || !fitness) {
        free(population);
        free(fitness);
        return;
    }

    size_t best_idx = 0;

    // População inicial (embaralha a partir de `nodes`, mantendo os valores recebidos)
    for (size_t i = 0; i < population_size; i++) {
        population[i] = generate_random_perm(rng, nodes, n_nodes);
        if (!population[i]) goto cleanup;

        fitness[i] = fitness_function(population[i], n_nodes, fitness_data);
        if (fitness[i] < fitness[best_idx]) {
            best_idx = i;
        }
    }

    for (size_t gen = 0; gen < max_generations; gen++) {
        int good_crossovers = 0;
        int swaps = 0;

        for (size_t idx = 0; idx < population_size; idx++) {
            size_t i1 = (size_t)seqopt_rng_range(rng, 0, (int)population_size);
            size_t i2 = (size_t)seqopt_rng_range(rng, 0, (int)(population_size - 1));
            if (i2 >= i1) i2++;

            uint8_t *child = crossover(rng, population[i1], population[i2], n_nodes);
            if (!child) goto cleanup;

            if (mutation) {
                double roll = (double)seqopt_rng_next(rng) / (double)UINT64_MAX;
                if (roll < mutation_rate) {
                    uint8_t *mutated = mutation(rng, child, n_nodes);
                    free(child);
                    if (!mutated) goto cleanup;
                    child = mutated;
                }
            }

            double child_fitness = fitness_function(child, n_nodes, fitness_data);

            if (fitness[i1] + fitness[i2] > child_fitness * 2.0) {
                good_crossovers++;
            }

            if (child_fitness < fitness[idx]) {
                free(population[idx]);
                population[idx] = child;
                fitness[idx] = child_fitness;
                swaps++;

                if (child_fitness < fitness[best_idx]) {
                    best_idx = idx;
                }
            } else {
                free(child);
            }
        }

        PrintLog("gen=%-5zu | cross=%3d | swaps=%3d | best=%10.4f\n", gen + 1, good_crossovers, swaps, fitness[best_idx]);
    }

    // Escreve a melhor solução encontrada de volta em `nodes`
    memcpy(nodes, population[best_idx], n_nodes);

cleanup:
    for (size_t i = 0; i < population_size; i++) {
        free(population[i]);
    }
    free(population);
    free(fitness);
}