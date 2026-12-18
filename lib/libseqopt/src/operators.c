#include "seqopt.h"
#include <stdlib.h>
#include <string.h>

#define FALSE 0
#define TRUE 1

// SA functions
uint8_t* seqopt_insert_operator(uint64_t *rng, uint8_t *nodes, size_t n_nodes) {
    size_t bytes = n_nodes * sizeof(uint8_t);
    uint8_t *copy = malloc(bytes);
    if (!copy) return NULL;
    memcpy(copy, nodes, bytes);

    if (n_nodes < 2) return copy;

    size_t i = seqopt_rng_range(rng, 0, n_nodes);
    size_t j = seqopt_rng_range(rng, 0, n_nodes - 1);
    if (j >= i) j++;

    uint8_t moved = copy[i];

    if (i > j) {
        memmove(copy + j + 1, copy + j, (i - j) * sizeof(uint8_t));
    } else {
        memmove(copy + i, copy + i + 1, (j - i) * sizeof(uint8_t));
    }

    copy[j] = moved;
    return copy;
}

uint8_t* seqopt_swap_operator(uint64_t *rng, uint8_t *nodes, size_t n_nodes) {
    size_t bytes = n_nodes * sizeof(uint8_t);
    uint8_t *copy = malloc(bytes);
    if (!copy) return NULL;
    memcpy(copy, nodes, bytes);

    if (n_nodes < 2) return copy;

    size_t i = seqopt_rng_range(rng, 0, n_nodes);
    size_t j = seqopt_rng_range(rng, 0, n_nodes - 1);
    if (j >= i) j++;

    uint8_t temp = copy[i];
    copy[i] = copy[j];
    copy[j] = temp;
    return copy;
}

uint8_t* seqopt_random_operator(uint64_t *rng, uint8_t *nodes, size_t n_nodes) {
    if (seqopt_rng_range(rng, 0, 2) == 0) {
        return seqopt_insert_operator(rng, nodes, n_nodes);
    }
    return seqopt_swap_operator(rng, nodes, n_nodes);
}


// GA functions
uint8_t* seqopt_crossover_ox(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes) {
    (void)rng;

    uint8_t *child = malloc(n_nodes);
    if (!child) return NULL;
    if (n_nodes == 0) return child;

    size_t cut1 = (size_t)(0.4f * n_nodes);
    size_t cut2 = (size_t)(0.8f * n_nodes);

    uint8_t used[256] = {0};

    // pai[cut1:cut2]
    memcpy(child + cut1, p1 + cut1, cut2 - cut1);
    for (size_t i = cut1; i < cut2; i++) {
        used[p1[i]] = 1;
    }

    size_t pos = cut2;
    if (pos == n_nodes) pos = 0;

    // pai2[cut2:...]
    for (size_t i = cut2; i < n_nodes; i++) {
        uint8_t elem = p2[i];
        if (!used[elem]) {
            child[pos++] = elem;
            if (pos == n_nodes) pos = 0;
        }
    }

    // pai2[0, cut2]
    for (size_t i = 0; i < cut2; i++) {
        uint8_t elem = p2[i];
        if (!used[elem]) {
            child[pos++] = elem;
            if (pos == n_nodes) pos = 0;
        }
    }

    return child;
}


uint8_t* seqopt_crossover_cx(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes) {
    (void)rng;

    uint8_t *child = malloc(n_nodes);
    if (!child) return NULL;
    if (n_nodes == 0) return child;

    uint8_t pos_p1[256];
    uint8_t filled[256] = {0};

    for (size_t i = 0; i < n_nodes; i++) {
        pos_p1[p1[i]] = (uint8_t)i;
    }

    size_t idx = 0;
    while (!filled[idx]) {
        child[idx] = p1[idx];
        filled[idx] = 1;
        idx = pos_p1[p2[idx]];
    }

    for (size_t i = 0; i < n_nodes; i++) {
        if (!filled[i]) {
            child[i] = p2[i];
        }
    }

    return child;
}


uint8_t* seqopt_crossover_pmx(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes) {
    (void)rng;

    uint8_t *child = malloc(n_nodes);
    if (!child) return NULL;
    if (n_nodes == 0) return child;

    size_t cut1 = (size_t)(0.4f * n_nodes);
    size_t cut2 = (size_t)(0.8f * n_nodes);

    uint8_t used[256] = {0};
    uint8_t mapping[256];

    for (size_t i = 0; i < n_nodes; i++) {
        mapping[p1[i]] = p2[i];
    }

    memcpy(child + cut1, p1 + cut1, cut2 - cut1);
    for (size_t i = cut1; i < cut2; i++) {
        used[p1[i]] = 1;
    }

    for (size_t i = 0; i < n_nodes; i++) {
        if (cut1 <= i && i < cut2) continue;

        uint8_t gene = p2[i];
        while (used[gene]) {
            gene = mapping[gene];
        }

        child[i] = gene;
    }

    return child;
}


static void gnx_fill_segment(
    uint8_t *child,
    uint8_t *filled,
    const uint8_t *p1,
    const uint8_t *p2,
    const size_t *cuts,
    const uint8_t *parent_segments,
    size_t num_segments,
    uint8_t *present
) {
    for (size_t seg = 0; seg < num_segments; seg++) {
        size_t start = cuts[seg];
        size_t end = cuts[seg + 1];
        const uint8_t *parent = (parent_segments[seg] == 0) ? p1 : p2;

        for (size_t i = start; i < end; i++) {
            if (filled[i]) continue;

            uint8_t gene = parent[i];
            if (!present[gene]) {
                child[i] = gene;
                filled[i] = 1;
                present[gene] = 1;
            }
        }
    }
}

uint8_t* seqopt_crossover_gnx(uint64_t *rng, const uint8_t *p1, const uint8_t *p2, size_t n_nodes) {
    static const float points[] = {0.25f, 0.50f, 0.75f};
    const size_t num_points = sizeof(points) / sizeof(points[0]);
    const size_t num_segments = num_points + 1;

    uint8_t *child = malloc(n_nodes);
    if (!child) return NULL;
    if (n_nodes == 0) return child;

    size_t cuts[num_points + 2];
    cuts[0] = 0;
    cuts[num_points + 1] = n_nodes;
    for (size_t i = 1; i <= num_points; i++) {
        cuts[i] = (size_t)(points[i - 1] * n_nodes);
    }

    uint8_t parent_step1[num_segments];
    uint8_t parent_step2[num_segments];
    for (size_t i = 0; i < num_segments; i++) {
        uint8_t r = (uint8_t)seqopt_rng_range(rng, 0, 2);
        parent_step1[i] = r;
        parent_step2[i] = (uint8_t)(1 - r);
    }

    uint8_t filled[256] = {0};
    uint8_t present[256] = {0};

    // Fase 1: transferência direta dos segmentos sorteados
    gnx_fill_segment(child, filled, p1, p2, cuts, parent_step1, num_segments, present);

    // Fase 2: segmentos alternativos nas lacunas
    gnx_fill_segment(child, filled, p1, p2, cuts, parent_step2, num_segments, present);

    // Fase 3: reparo aleatório das lacunas restantes
    uint8_t to_fill[256];
    size_t fill_count = 0;
    for (size_t gene = 0; gene < n_nodes; gene++) {
        if (!present[gene]) {
            to_fill[fill_count++] = (uint8_t)gene;
        }
    }

    if (fill_count > 0) {
        for (size_t i = fill_count - 1; i > 0; i--) {
            size_t r = (size_t)seqopt_rng_range(rng, 0, (int)(i + 1));
            uint8_t temp = to_fill[i];
            to_fill[i] = to_fill[r];
            to_fill[r] = temp;
        }

        size_t idx_fill = 0;
        for (size_t i = 0; i < n_nodes; i++) {
            if (!filled[i]) {
                child[i] = to_fill[idx_fill++];
            }
        }
    }

    return child;
}
