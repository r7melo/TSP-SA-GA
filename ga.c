#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "tsp.h"
#include "tour.h"
#include "path.h"
#include "rng.h"
#include "logger.h"
#include "genetic_algorithm.h"

// Params
#define POPULATION_SIZE     200
#define EPOCHS              1000
#define POINTS              (float[]){0.4, 0.6, 0.8}
#define NUM_POINTS          3
#define AG_CUT1             POINTS[0]
#define AG_CUT2             POINTS[NUM_POINTS - 1]


int main(int argc, char *argv[]) {
    srand(time(NULL));
    EnableLogFromArgs(argc, argv);
    uint64_t rng = RngSeed(0);

    // LEITURA DO ARQUIVO
    TSP *tsp = ConstructTSP();
    ReadTSP(tsp, stdin);

    PATH *best_path = GeneticAlgorithm(
        tsp,
        POPULATION_SIZE,
        EPOCHS,
        AG_CUT1,
        AG_CUT2,
        POINTS,
        NUM_POINTS,
        &rng
    );

    // MONTANDO O ARQUIVO
    TOUR *tour = ConstructTOUR(
        best_path->name,
        "Genetic Algorithm",
        "TOUR",
        best_path->dimension,
        best_path->total_weight,
        best_path->nodes_index
    );

    // ESCREVENDO O ARQUIVO FINAL
    WriteTOUR(tour, stdout);

    // LIMPANDO ENTIDADES
    DeconstructTOUR(tour);
    DeconstructTSP(tsp);

    return 0;
}
