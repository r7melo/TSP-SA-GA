#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <omp.h>
#include "tsp.h"
#include "tour.h"
#include "path.h"
#include "simulated_annealing.h"
#include "logger.h"
#include "rng.h"

#define SA_INITIAL_TEMP      1000.0
#define SA_FINAL_TEMP        0.0001
#define SA_COOLING_RATE      0.993
#define SA_MAX_ITER_PER_TEMP 500
#define NUM_CHAINS           32

int main(int argc, char *argv[]) {
    EnableLogFromArgs(argc, argv);

    // LEITURA DO ARQUIVO
    TSP *tsp = ConstructTSP();
    ReadTSP(tsp, stdin);

    PATH *chain_bests[NUM_CHAINS] = {NULL};
    int actual_threads = 0;
    double start = omp_get_wtime();

    #pragma omp parallel shared(chain_bests, actual_threads)
    {
        #pragma omp single
        actual_threads = omp_get_num_threads();

        #pragma omp for schedule(dynamic)
        for (int i = 0; i < NUM_CHAINS; i++) {
            uint64_t rng = RngSeed(i);
            PATH *path = ConstructPath(tsp);

            chain_bests[i] = SimulatedAnnealing(
                tsp,
                path,
                SA_INITIAL_TEMP,
                SA_FINAL_TEMP,
                SA_COOLING_RATE,
                SA_MAX_ITER_PER_TEMP,
                &rng
            );
        }
    }

    double elapsed = omp_get_wtime() - start;

    // Escolhe o melhor resultado entre as cadeias
    PATH *best_path = chain_bests[0];
    for (int i = 1; i < NUM_CHAINS; i++) {
        if (chain_bests[i]->total_weight < best_path->total_weight) {
            best_path = chain_bests[i];
        }
    }

    PrintAlways("Tempo paralelo (%d cadeias / %d threads / %d procs): %.4fs | Melhor custo: %d\n",
                NUM_CHAINS, actual_threads, omp_get_num_procs(), elapsed, best_path->total_weight);

    // MONTANDO O ARQUIVO
    TOUR *tour = ConstructTOUR(
        best_path->name,
        "Simulated Annealing (OpenMP)",
        "TOUR",
        best_path->dimension,
        best_path->total_weight,
        best_path->nodes_index
    );

    // ESCREVENDO O ARQUIVO FINAL
    WriteTOUR(tour, stdout);

    // LIMPANDO ENTIDADES
    DeconstructTOUR(tour);
    for (int i = 0; i < NUM_CHAINS; i++) {
        DeconstructPath(chain_bests[i]);
    }
    DeconstructTSP(tsp);

    return 0;
}