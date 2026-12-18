#include "seqopt.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "logger.h"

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
) {

    size_t bytes = n_nodes * sizeof(uint8_t);
    uint8_t *current  = malloc(bytes);
    uint8_t *best     = malloc(bytes);
    uint8_t *neighbor = malloc(bytes);
    if (!current || !best || !neighbor) {
        free(current);
        free(best);
        free(neighbor);
        return;
    }

    memcpy(current, nodes, bytes);
    memcpy(best, nodes, bytes);

    double current_cost = fitness_function(current, n_nodes, fitness_data);
    double best_cost = current_cost;
    double temp = initial_temp;
    int step = 0;

    while (temp > final_temp) {
        for (size_t iter = 0; iter < max_iterations; iter++) {
            neighbor = method(rng, current, n_nodes);

            double neighbor_cost = fitness_function(neighbor, n_nodes, fitness_data);
            double delta = neighbor_cost - current_cost;

            // Critério de Metropolis
            if (delta < 0.0 || seqopt_rng_uniform(rng) < exp(-delta / temp)) {
                memcpy(current, neighbor, bytes);
                current_cost = neighbor_cost;

                if (current_cost < best_cost) {
                    memcpy(best, current, bytes);
                    best_cost = current_cost;
                }
            }
        }

        PrintAlways("%d\ttemp=%.6f current_cost=%.4f best_cost=%.4f\n", ++step, temp, current_cost, best_cost);

        temp *= cooling_rate;
    }

    memcpy(nodes, best, bytes);

    free(current);
    free(best);
    free(neighbor);
}