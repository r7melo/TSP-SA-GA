#pragma once

#include <stddef.h>
#include "path.h"
#include "tsp.h"

PATH *GeneticAlgorithmGNX(
    const TSP *tsp,
    size_t pop_size,
    size_t epochs,
    float *points, 
    size_t num_points
);