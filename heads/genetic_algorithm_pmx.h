#pragma once

#include <stddef.h>
#include "path.h"
#include "tsp.h"

PATH *GeneticAlgorithmPMX(
    const TSP *tsp,
    size_t pop_size,
    size_t epochs,
    float point1,
    float point2
);