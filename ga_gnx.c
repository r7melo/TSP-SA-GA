#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "tsp.h"
#include "tour.h"
#include "path.h"
#include "logger.h"
#include "genetic_algorithm_gnx.h"

#define POPULATION_SIZE     200
#define EPOCHS              3000
#define POINTS              (float[]){0.4, 0.6, 0.8}
#define NUM_POINTS          3


int main(int argc, char *argv[]) {
    srand(time(NULL));
    EnableLogFromArgs(argc, argv);

    // LEITURA DO ARQUIVO
    TSP *tsp = ConstructTSP();
    ReadTSP(tsp, stdin);

    PATH *best_path = GeneticAlgorithmGNX(
        tsp,
        POPULATION_SIZE,
        EPOCHS,
        POINTS,
        NUM_POINTS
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
