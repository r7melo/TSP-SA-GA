#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "tsp.h"
#include "tour.h"
#include "lib/libseqopt/include/seqopt.h"
#include "logger.h"

#define GA_POPULATION_SIZE 100
#define GA_MUTATION_RATE   0.10
#define GA_MAX_GENERATIONS 1000

double calcule_fitness(const uint8_t *nodes, size_t n_nodes, const void *fitness_data) {
    const double *data = (const double *)fitness_data;
    double fitness = 0.0;

    for (size_t i = 0; i < n_nodes; i++) {
        size_t n1 = nodes[i];
        size_t n2 = nodes[(i + 1) % n_nodes];
        double dx = data[n1] - data[n2];
        double dy = data[n_nodes + n1] - data[n_nodes + n2];
        fitness += sqrt(dx * dx + dy * dy);
    }

    return fitness;
}

int main(int argc, char *argv[]) {
    EnableLogFromArgs(argc, argv);
    uint64_t rng;
    // seqopt_rng_seed(&rng, 42);
    seqopt_rng_seed(&rng, (uint64_t)time(NULL));

    // LEITURA DO ARQUIVO
    TSP *tsp = ConstructTSP();
    ReadTSP(tsp, stdin);

    size_t n_nodes = (size_t)tsp->dimension;
    uint8_t *nodes = malloc(n_nodes * sizeof(uint8_t));
    double *data = malloc(2 * n_nodes * sizeof(double));
    int *tour_nodes = malloc(n_nodes * sizeof(int));

    for (size_t i = 0; i < n_nodes; i++) {
        nodes[i] = (uint8_t)i;
        data[i] = tsp->nodes[i + 1].x;
        data[n_nodes + i] = tsp->nodes[i + 1].y;
    }

    // EXECUÇÃO DO ALGORITMO GENÉTICO
    seqopt_genetic_algorithm(
        &rng,
        nodes,
        n_nodes,
        GA_POPULATION_SIZE,
        GA_MUTATION_RATE,
        GA_MAX_GENERATIONS,
        calcule_fitness,
        data,
        seqopt_crossover_ox,
        seqopt_random_operator
    );

    // CONVERSÃO PARA 1-INDEXADO (FORMATO .tour)
    for (size_t i = 0; i < n_nodes; i++) {
        tour_nodes[i] = (int)nodes[i] + 1;
    }

    // MONTANDO O ARQUIVO
    TOUR *tour = ConstructTOUR(
        tsp->name,
        "Genetic Algorithm",
        "TOUR",
        tsp->dimension,
        calcule_fitness(nodes, n_nodes, data),
        tour_nodes
    );

    // ESCREVENDO O ARQUIVO FINAL
    WriteTOUR(tour, stdout);

    // LIMPANDO ENTIDADES
    DeconstructTOUR(tour);
    DeconstructTSP(tsp);
    free(tour_nodes);
    free(nodes);
    free(data);

    return 0;
}