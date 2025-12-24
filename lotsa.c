// https://github.com/tidwall/lotsa.c
//
// Copyright 2025 Joshua J Baker. All rights reserved.
// Use of this source code is governed by an MIT-style
// license that can be found in the LICENSE file.

#include <pthread.h>
#include <errno.h>
#include <stdatomic.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
#include "lotsa.h"

struct lotsa_ctx {
    pthread_t th;
    atomic_int *status;
    int t;
    int s, e;
    void (*op)(int i, int t, void *ud);
    void *ud;
    long long start, end;
};

static long long gettime(void) {
    struct timespec tm;
    clock_gettime(CLOCK_MONOTONIC, &tm);
    return (long long)(tm.tv_sec) * 1000000000ll + (long long)(tm.tv_nsec);
}

static void *lotsa_thread(void *arg) {
    struct lotsa_ctx *ctx = arg;
    while (1) {
        int status = atomic_load_explicit(ctx->status, __ATOMIC_ACQUIRE);
        if (status == -1) {
            return 0;
        } else if (status == 1) {
            break;
        }
        sched_yield();
    }
    ctx->start = gettime();
    for (int i = ctx->s; i < ctx->e; i++) {
        ctx->op(i, ctx->t, ctx->ud);
    }
    ctx->end = gettime();
    return 0;
}

static const char *commaize(unsigned long long n, char s2[64]) {
    char s1[64];
    memset(s2, 0, sizeof(64));
    snprintf(s1, sizeof(s1), "%llu", n);
    int i = strlen(s1)-1; 
    int j = 0;
	while (i >= 0) {
		if (j%3 == 0 && j != 0) {
            memmove(s2+1, s2, strlen(s2)+1);
            s2[0] = ',';
		}
        memmove(s2+1, s2, strlen(s2)+1);
		s2[0] = s1[i];
        i--;
        j++;
	}
	return s2;
}

static __thread int out_fileno = 0;

void lotsa_output(int fileno) {
    out_fileno = fileno;
}

bool lotsa(int count, int threads, void op(int i, int t, void *ud), void *ud) {
    if (threads == 0) {
        threads = sysconf(_SC_NPROCESSORS_CONF);
        threads = threads <= 0 ? 1 : threads;
    }
    struct lotsa_ctx *ctxs = malloc(threads*sizeof(struct lotsa_ctx));
    if (ctxs == 0) {
        return false;
    }
    atomic_int status;
    atomic_init(&status, 0);
    for (int i = 0; i < threads; i++) {
        struct lotsa_ctx *ctx = &ctxs[i];
        ctx->t = i;
        ctx->ud = ud;
        ctx->op = op;
        ctx->s = count / threads * i;
        ctx->e = count / threads * (i+1);
        ctx->status = &status;
        if (i == threads-1) {
            ctx->e = count;
        }
        int rc = pthread_create(&ctx->th, 0, lotsa_thread, ctx);
        if (rc != 0) {
            atomic_store(&status, -1);
            return false;
        }
    }
    atomic_store(&status, 1);
    long long start, end;
    for (int i = 0; i < threads; i++) {
        struct lotsa_ctx *ctx = &ctxs[i];
        pthread_join(ctx->th, 0);
        if (i == 0) {
            start = ctx->start;
            end = ctx->end;
        } else {
            start = ctx->start < start ? ctx->start : start;
            end = ctx->end > end ? ctx->end : end;
        }
    }
    if (out_fileno) {
        double elapsed = (end-start)/1e9;
        FILE *f = out_fileno == 1 ? stdout : out_fileno == 2 ? stderr : 0;
        if (f) {
            char s1[64], s2[64];
            commaize(count, s1);
            commaize(count/elapsed, s2);
            fprintf(f, "%s ops over %d threads in %.3f secs, %s ops/sec, "
                "%.0f ns/op\n", s1, threads, elapsed, s2, elapsed*1e9/count);
        }
    }
    free(ctxs);
    return true;
}
