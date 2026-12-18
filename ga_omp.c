#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <omp.h>
#include "tsp.h"
#include "tour.h"
#include "path.h"
#include "logger.h"
#include "genetic_algorithm.h"
#include "rng.h"

// Params
#define POPULATION_SIZE     200
#define EPOCHS              5000
#define NUM_ISLANDS         8
#define POINTS              (float[]){0.4, 0.6, 0.8}
#define NUM_POINTS          3
#define AG_CUT1             POINTS[0]
#define AG_CUT2             POINTS[NUM_POINTS - 1]

int main(int argc, char *argv[]) {
    EnableLogFromArgs(argc, argv);

    // LEITURA DO ARQUIVO
    TSP *tsp = ConstructTSP();
    ReadTSP(tsp, stdin);

    PATH *chain_bests[NUM_ISLANDS] = {NULL};
    int actual_threads = 0;
    double start = omp_get_wtime();

    #pragma omp parallel shared(chain_bests, actual_threads)
    {
        #pragma omp single
        actual_threads = omp_get_num_threads();

        #pragma omp for schedule(dynamic)
        for (int i = 0; i < NUM_ISLANDS; i++) {
            uint64_t rng = RngSeed(i);

            chain_bests[i] = GeneticAlgorithm(
                tsp,
                POPULATION_SIZE,
                EPOCHS,
                AG_CUT1,
                AG_CUT2,
                POINTS,
                NUM_POINTS,
                &rng
            );
        }
    }

    double elapsed = omp_get_wtime() - start;

    // Escolhe o melhor resultado entre as ilhas
    PATH *best_path = chain_bests[0];
    for (int i = 1; i < NUM_ISLANDS; i++) {
        if (chain_bests[i]->total_weight < best_path->total_weight) {
            best_path = chain_bests[i];
        }
    }

    PrintAlways("Tempo paralelo (%d ilhas / %d threads / %d procs): %.4fs | Melhor custo: %d\n",
                NUM_ISLANDS, actual_threads, omp_get_num_procs(), elapsed, best_path->total_weight);

    // MONTANDO O ARQUIVO
    TOUR *tour = ConstructTOUR(
        best_path->name,
        "Genetic Algorithm (OpenMP Islands)",
        "TOUR",
        best_path->dimension,
        best_path->total_weight,
        best_path->nodes_index
    );

    // ESCREVENDO O ARQUIVO FINAL
    WriteTOUR(tour, stdout);

    // LIMPANDO ENTIDADES
    DeconstructTOUR(tour);
    for (int i = 0; i < NUM_ISLANDS; i++) {
        DeconstructPath(chain_bests[i]);
    }
    DeconstructTSP(tsp);

    return 0;
}