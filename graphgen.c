#include <stdlib.h>
#include <string.h>

#include "graphgen.h"

#define MAX_WEIGHT 1000000

int graphgen_er_csr(int n_vertices, double p, unsigned int seed, CsrGraph *g)
{
    int *row_ptr = NULL;
    int *col_idx = NULL;
    int *weights = NULL;
    int *counts = NULL;

    if (!g || n_vertices <= 0 || p < 0.0 || p > 1.0) {
        return -1;
    }

    row_ptr = calloc((size_t)n_vertices + 1, sizeof(int));
    counts = calloc((size_t)n_vertices, sizeof(int));
    if (!row_ptr || !counts) {
        free(row_ptr);
        free(counts);
        return -1;
    }

    srand(seed);
    for (int u = 0; u < n_vertices; u++) {
        for (int v = 0; v < n_vertices; v++) {
            if (u == v) {
                continue;
            }
            if ((double)rand() / RAND_MAX < p) {
                counts[u]++;
                (void)rand();
            }
        }
    }

    row_ptr[0] = 0;
    for (int u = 0; u < n_vertices; u++) {
        row_ptr[u + 1] = row_ptr[u] + counts[u];
    }

    int n_edges = row_ptr[n_vertices];
    col_idx = malloc((size_t)n_edges * sizeof(int));
    weights = malloc((size_t)n_edges * sizeof(int));
    if (!col_idx || !weights) {
        free(row_ptr);
        free(col_idx);
        free(weights);
        free(counts);
        return -1;
    }

    srand(seed);
    memset(counts, 0, (size_t)n_vertices * sizeof(int));
    for (int u = 0; u < n_vertices; u++) {
        for (int v = 0; v < n_vertices; v++) {
            if (u == v) {
                continue;
            }
            if ((double)rand() / RAND_MAX < p) {
                int pos = row_ptr[u] + counts[u]++;
                col_idx[pos] = v;
                weights[pos] = rand() % MAX_WEIGHT + 1;
            }
        }
    }

    free(counts);

    g->n_vertices = n_vertices;
    g->n_edges = n_edges;
    g->row_ptr = row_ptr;
    g->col_idx = col_idx;
    g->weights = weights;

    return 0;
}

int graphgen_dense_csr(int n_vertices, unsigned int seed, CsrGraph *g)
{
    int *row_ptr = NULL;
    int *col_idx = NULL;
    int *weights = NULL;

    if (!g || n_vertices <= 0) {
        return -1;
    }

    row_ptr = malloc(((size_t)n_vertices + 1) * sizeof(int));
    if (!row_ptr) {
        return -1;
    }

    row_ptr[0] = 0;
    for (int u = 0; u < n_vertices; u++) {
        row_ptr[u + 1] = row_ptr[u] + n_vertices;
    }

    int n_edges = row_ptr[n_vertices];
    col_idx = malloc((size_t)n_edges * sizeof(int));
    weights = malloc((size_t)n_edges * sizeof(int));
    if (!col_idx || !weights) {
        free(row_ptr);
        free(col_idx);
        free(weights);
        return -1;
    }

    srand(seed);
    for (int u = 0; u < n_vertices; u++) {
        int base = row_ptr[u];
        for (int v = 0; v < n_vertices; v++) {
            int idx = base + v;
            col_idx[idx] = v;
            weights[idx] = rand() % MAX_WEIGHT + 1;
        }
    }

    g->n_vertices = n_vertices;
    g->n_edges = n_edges;
    g->row_ptr = row_ptr;
    g->col_idx = col_idx;
    g->weights = weights;

    return 0;
}
