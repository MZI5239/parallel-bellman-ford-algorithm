#ifndef GRAPHGEN_H
#define GRAPHGEN_H

#include "csr.h"

int graphgen_er_csr(int n_vertices, double p, unsigned int seed, CsrGraph *g);
int graphgen_dense_csr(int n_vertices, unsigned int seed, CsrGraph *g);

#endif
