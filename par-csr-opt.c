#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <time.h>

#include "csr.h"
#include "graphgen.h"

#define BILLION 1000000000L
#define INF INT_MAX
#define SEED 42

#ifdef __APPLE__

#ifndef PTHREAD_BARRIER_H_
#define PTHREAD_BARRIER_H_

#include <pthread.h>
#include <errno.h>

typedef int pthread_barrierattr_t;
typedef struct
{
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int count;
    int tripCount;
} pthread_barrier_t;

int pthread_barrier_init(pthread_barrier_t *barrier, const pthread_barrierattr_t *attr, unsigned int count)
{
    if(count == 0)
    {
        errno = EINVAL;
        return -1;
    }
    if(pthread_mutex_init(&barrier->mutex, 0) < 0)
    {
        return -1;
    }
    if(pthread_cond_init(&barrier->cond, 0) < 0)
    {
        pthread_mutex_destroy(&barrier->mutex);
        return -1;
    }
    barrier->tripCount = count;
    barrier->count = 0;

    return 0;
}

int pthread_barrier_destroy(pthread_barrier_t *barrier)
{
    pthread_cond_destroy(&barrier->cond);
    pthread_mutex_destroy(&barrier->mutex);
    return 0;
}

int pthread_barrier_wait(pthread_barrier_t *barrier)
{
    pthread_mutex_lock(&barrier->mutex);
    ++(barrier->count);
    if(barrier->count >= barrier->tripCount)
    {
        barrier->count = 0;
        pthread_cond_broadcast(&barrier->cond);
        pthread_mutex_unlock(&barrier->mutex);
        return 1;
    }
    else
    {
        pthread_cond_wait(&barrier->cond, &(barrier->mutex));
        pthread_mutex_unlock(&barrier->mutex);
        return 0;
    }
}

#endif // PTHREAD_BARRIER_H_
#endif // __APPLE__

static int NUM_THREADS;
static int N_V;

static CsrGraph g;
static CsrGraph gt;

static int *d;
static int *d_local;
static int *mask;
static int *mask1;

static int flag;
static int stop;
static pthread_barrier_t bar;

typedef struct {
    int tid;
} ThreadArg;

static void *worker(void *arg)
{
    ThreadArg *targ = (ThreadArg *)arg;
    int t = targ->tid;
    int first = (t * N_V) / NUM_THREADS;
    int last = ((t + 1) * N_V) / NUM_THREADS;

    for (int k = 0; k < N_V; k++) {
        for (int i = first; i < last; i++) {
            int start = gt.row_ptr[i];
            int end = gt.row_ptr[i + 1];
            for (int e = start; e < end; e++) {
                int j = gt.col_idx[e];
                if (!mask[j]) {
                    continue;
                }
                if (d[j] != INF) {
                    int candidate = d[j] + gt.weights[e];
                    if (candidate < d_local[i]) {
                        d_local[i] = candidate;
                        mask1[i] = 1;
                    }
                }
            }
        }

        pthread_barrier_wait(&bar);

        for (int i = first; i < last; i++) {
            if (d_local[i] != d[i]) {
                d[i] = d_local[i];
                __atomic_store_n(&flag, 1, __ATOMIC_RELAXED);
            }
        }

        pthread_barrier_wait(&bar);

        for (int i = first; i < last; i++) {
            mask[i] = mask1[i];
            mask1[i] = 0;
        }

        if (t == 0) {
            int no_updates = (__atomic_load_n(&flag, __ATOMIC_RELAXED) == 0);
            __atomic_store_n(&stop, no_updates, __ATOMIC_RELAXED);
            if (!no_updates) {
                __atomic_store_n(&flag, 0, __ATOMIC_RELAXED);
            }
        }

        pthread_barrier_wait(&bar);

        if (__atomic_load_n(&stop, __ATOMIC_RELAXED)) {
            return NULL;
        }
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <NumberOfVertices> <NumThreads> <edge_prob>\n", argv[0]);
        fprintf(stderr, " edge_prob: 0.0 < p <= 1.0 (use 1.0 for dense)\n");
        return 1;
    }

    N_V = atoi(argv[1]);
    NUM_THREADS = atoi(argv[2]);
    double p = atof(argv[3]);

    if (N_V <= 0 || NUM_THREADS <= 0 || p <= 0.0 || p > 1.0) {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    int rc;
    if (p >= 1.0) {
        rc = graphgen_dense_csr(N_V, SEED, &g);
    } else {
        rc = graphgen_er_csr(N_V, p, SEED, &g);
    }
    if (rc != 0) {
        fprintf(stderr, "Graph generation failed.\n");
        return 1;
    }

    if (csr_build_transpose(&g, &gt) != 0) {
        fprintf(stderr, "Transposed CSR build failed.\n");
        csr_free(&g);
        return 1;
    }

    d = malloc((size_t)N_V * sizeof(int));
    d_local = malloc((size_t)N_V * sizeof(int));
    mask = calloc((size_t)N_V, sizeof(int));
    mask1 = calloc((size_t)N_V, sizeof(int));
    if (!d || !d_local || !mask || !mask1) {
        fprintf(stderr, "Allocation failed.\n");
        csr_free(&g);
        csr_free(&gt);
        free(d);
        free(d_local);
        free(mask);
        free(mask1);
        return 1;
    }

    for (int i = 0; i < N_V; i++) {
        d[i] = INF;
        d_local[i] = INF;
        mask[i] = 0;
        mask1[i] = 0;
    }

    d[0] = 0;
    d_local[0] = 0;
    mask[0] = 1;
    flag = 0;
    stop = 0;

    pthread_barrier_init(&bar, NULL, NUM_THREADS);

    pthread_t *threads = malloc((size_t)NUM_THREADS * sizeof(pthread_t));
    ThreadArg *targs = malloc((size_t)NUM_THREADS * sizeof(ThreadArg));
    if (!threads || !targs) {
        fprintf(stderr, "Thread allocation failed.\n");
        free(threads);
        free(targs);
        csr_free(&g);
        csr_free(&gt);
        free(d);
        free(d_local);
        free(mask);
        free(mask1);
        return 1;
    }

    struct timespec begin, end;
    clock_gettime(CLOCK_MONOTONIC, &begin);

    for (int t = 0; t < NUM_THREADS; t++) {
        targs[t].tid = t;
        pthread_create(&threads[t], NULL, worker, &targs[t]);
    }

    for (int t = 0; t < NUM_THREADS; t++) {
        pthread_join(threads[t], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    uint64_t elapsed = BILLION * (uint64_t)(end.tv_sec - begin.tv_sec)
        + (uint64_t)(end.tv_nsec - begin.tv_nsec);

    printf("V=%d E=%d T=%d p=%.4f time=%.6f s\n",
        N_V, g.n_edges, NUM_THREADS, p, (double)elapsed / BILLION);

    pthread_barrier_destroy(&bar);
    free(threads);
    free(targs);
    csr_free(&g);
    csr_free(&gt);
    free(d);
    free(d_local);
    free(mask);
    free(mask1);

    return 0;
}
