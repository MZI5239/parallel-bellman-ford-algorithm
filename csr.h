#ifndef CSR_H
#define CSR_H

typedef struct {
    int n_vertices;
    int n_edges;
    int *row_ptr;
    int *col_idx;
    int *weights;
} CsrGraph;

int csr_build_transpose(const CsrGraph *g, CsrGraph *gt);
void csr_free(CsrGraph *g);

#endif
