#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "tsp.h"
#include "tour.h"
#include "lib/libseqopt/include/seqopt.h"
#include <math.h>
#include "logger.h"

#define SA_INITIAL_TEMP      1000.0
#define SA_FINAL_TEMP        0.0001
#define SA_COOLING_RATE      0.993
#define SA_MAX_ITER_PER_TEMP 500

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
    //seqopt_rng_seed(&rng, 42);
    seqopt_rng_seed(&rng, (uint64_t)time(NULL));

    // LEITURA DO ARQUIVO
    TSP *tsp = ConstructTSP();
    ReadTSP(tsp, stdin);

    size_t n_nodes = tsp->dimension + 1;
    uint8_t *nodes = malloc(n_nodes * sizeof(uint8_t));
    double *data = malloc(2 * n_nodes * sizeof(double));
    
    for (size_t i=1; i < n_nodes; i++) {
        nodes[i] = (uint8_t) i;
        data[i] = tsp->nodes[i].x;
        data[n_nodes + i] = tsp->nodes[i].y;
    }

    int *tour_nodes = malloc(n_nodes * sizeof(int));
    for (size_t i = 0; i < n_nodes-1; i++) {
        tour_nodes[i] = (int)nodes[i+1];
    }

    seqopt_simulated_annealing(
        &rng,
        nodes,
        n_nodes,
        SA_INITIAL_TEMP,
        SA_FINAL_TEMP,
        SA_COOLING_RATE,
        SA_MAX_ITER_PER_TEMP,
        calcule_fitness,
        data,
        seqopt_random_operator
    );

    // MONTANDO O ARQUIVO
    TOUR *tour = ConstructTOUR(
        tsp->name,
        "Simulated Annealing",
        "TOUR",
        tsp->dimension,
        calcule_fitness(nodes, n_nodes , data),
        tour_nodes
    );

    // ESCREVENDO O ARQUIVO FINAL
    WriteTOUR(tour, stdout);

    // LIMPANDO ENTIDADES
    DeconstructTOUR(tour);
    DeconstructTSP(tsp);
    free(nodes);
    free(data);

    return 0;
}
