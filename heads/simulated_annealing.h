#pragma once

#include "path.h"
#include <stdint.h>

PATH *InsertOperator(const PATH *path, uint64_t *rng);
PATH *SwapOperator(const PATH *path, uint64_t *rng);
PATH *RandomOperator(const PATH *path, uint64_t *rng);
PATH *SimulatedAnnealing(
    TSP *tsp, 
    const PATH *initial_path, 
    double initial_temp, 
    double final_temp, 
    double cooling_rate, 
    int max_iter_per_temp,
    uint64_t *rng
);