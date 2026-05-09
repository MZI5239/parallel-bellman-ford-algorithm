#include <stdlib.h>
#include <string.h>

#include "csr.h"

int csr_build_transpose(const CsrGraph *g, CsrGraph *gt)
{
    int *t_row_ptr = NULL;
    int *t_col_idx = NULL;
    int *t_weights = NULL;
    int *cursor = NULL;
    int n = g->n_vertices;
    int e;

    t_row_ptr = calloc((size_t)n + 1, sizeof(int));
    t_col_idx = malloc((size_t)g->n_edges * sizeof(int));
    t_weights = malloc((size_t)g->n_edges * sizeof(int));
    if (!t_row_ptr || !t_col_idx || !t_weights) {
        free(t_row_ptr);
        free(t_col_idx);
        free(t_weights);
        return -1;
    }

    for (int u = 0; u < n; u++) {
        for (e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            int v = g->col_idx[e];
            t_row_ptr[v + 1]++;
        }
    }

    for (int i = 0; i < n; i++) {
        t_row_ptr[i + 1] += t_row_ptr[i];
    }

    cursor = calloc((size_t)n, sizeof(int));
    if (!cursor) {
        free(t_row_ptr);
        free(t_col_idx);
        free(t_weights);
        return -1;
    }

    for (int u = 0; u < n; u++) {
        for (e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            int v = g->col_idx[e];
            int pos = t_row_ptr[v] + cursor[v]++;
            t_col_idx[pos] = u;
            t_weights[pos] = g->weights[e];
        }
    }

    free(cursor);

    gt->n_vertices = g->n_vertices;
    gt->n_edges = g->n_edges;
    gt->row_ptr = t_row_ptr;
    gt->col_idx = t_col_idx;
    gt->weights = t_weights;

    return 0;
}

void csr_free(CsrGraph *g)
{
    if (!g) {
        return;
    }
    free(g->row_ptr);
    free(g->col_idx);
    free(g->weights);
    g->row_ptr = NULL;
    g->col_idx = NULL;
    g->weights = NULL;
    g->n_vertices = 0;
    g->n_edges = 0;
}
