/* Verifier harness for tring. Every test is deterministic.
 *
 *   harness capacity | nonblocking | sequential
 *   harness sched <pop|batch|mixed> <first_seed> <n_seeds>
 *       Systematic concurrency testing: built against the scheduling-point
 *       <stdatomic.h> shim, so every atomic operation (and every call boundary)
 *       yields to a seeded scheduler that runs exactly one thread at a time.
 *       The same seed always produces the same interleaving.
 *   harness lockstep <pop|batch|mixed>
 *       For the ThreadSanitizer build: threads hand operations to each other in a
 *       fixed order using relaxed atomics only (which create no happens-before),
 *       so every cross-thread hand-off must be ordered by the ring itself.
 *
 * Exit status 0 = pass; diagnostics on stderr. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "tring.h"

#define FAIL(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); exit(1); } while (0)

static uint64_t mix(uint64_t x)
{
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static void make_rec(tring_rec *r, uint32_t src, uint64_t seq)
{
    uint64_t h = mix(((uint64_t)src << 40) ^ seq);
    r->ts_ns = h;
    r->src = src;
    r->kind = (uint32_t)(h >> 7);
    r->seq = seq;
    for (int k = 0; k < 4; k++)
        r->val[k] = mix(h + (uint64_t)k);
    r->check = mix(r->ts_ns ^ r->val[0] ^ r->val[1] ^ r->val[2] ^ r->val[3] ^ r->kind ^ ((uint64_t)r->src << 32) ^ r->seq);
}

static int rec_ok(const tring_rec *r)
{
    tring_rec e;
    make_rec(&e, r->src, r->seq);
    return memcmp(&e, r, sizeof e) == 0;
}

static size_t expect_cap(size_t n)
{
    size_t c = 2;
    while (c < n) c <<= 1;
    return c;
}

/* ===================================================================== scheduler */
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static __thread int my_id = -1;
static int cur = -1, nthreads, nalive, alive[16];
static uint64_t srng, seed_now;
static unsigned switch_den;
static long steps;
#define MAX_STEPS 3000000L

static int pick(int me)
{
    srng = mix(srng);
    if (me >= 0 && alive[me] && (srng % switch_den) != 0)
        return me;
    int k = (int)((srng >> 20) % (uint64_t)nalive);
    for (int i = 0; i < nthreads; i++)
        if (alive[i] && k-- == 0)
            return i;
    return -1;
}

void __tring_sched(void)
{
    if (my_id < 0)
        return;
    pthread_mutex_lock(&mu);
    if (++steps > MAX_STEPS) {
        fprintf(stderr, "seed %llu: no progress after %ld scheduling points (a thread spins forever)\n",
                (unsigned long long)seed_now, MAX_STEPS);
        _exit(3);
    }
    int nx = pick(my_id);
    if (nx != my_id) {
        cur = nx;
        pthread_cond_broadcast(&cv);
        while (cur != my_id)
            pthread_cond_wait(&cv, &mu);
    }
    pthread_mutex_unlock(&mu);
}

/* ------------------------------------------------------- scheduled MPMC workload */
static tring *Q;
static int NP, NC, MODE; /* MODE 0 pop, 1 batch, 2 mixed */
static uint64_t PER, consumed, total;
static unsigned char seen[4][64];
static char failmsg[300];
static int failed;

static void report(const char *m, const tring_rec *r)
{
    if (!failed) {
        failed = 1;
        snprintf(failmsg, sizeof failmsg, "seed %llu (%d producers, %d consumers, capacity %zu): %s (src %u seq %llu)",
                 (unsigned long long)seed_now, NP, NC, tring_capacity(Q), m, r ? r->src : 0,
                 (unsigned long long)(r ? r->seq : 0));
    }
}

static void producer(int pid)
{
    tring_rec r;
    for (uint64_t i = 0; i < PER && !failed; i++) {
        make_rec(&r, (uint32_t)pid, i);
        while (!tring_try_push(Q, &r)) {
            if (failed) return;
            __tring_sched();
        }
        __tring_sched();
    }
}

static void consumer(int cid)
{
    uint64_t last[4] = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX};
    uint64_t rng = mix(seed_now * 31 + (uint64_t)cid);
    tring_rec buf[8];
    while (consumed < total && !failed) {
        rng = mix(rng);
        int batch = MODE == 1 || (MODE == 2 && (rng & 1));
        size_t n = batch ? tring_pop_batch(Q, buf, 1 + (size_t)((rng >> 8) % 6)) : (tring_try_pop(Q, buf) ? 1 : 0);
        for (size_t i = 0; i < n; i++) {
            const tring_rec *r = &buf[i];
            if (r->src >= (uint32_t)NP || r->seq >= PER || !rec_ok(r)) { report("corrupted or stale record popped", r); return; }
            if (last[r->src] != UINT64_MAX && r->seq <= last[r->src]) { report("a producer's records popped out of order", r); return; }
            last[r->src] = r->seq;
            if (seen[r->src][r->seq]++) { report("record popped twice", r); return; }
        }
        consumed += n;
        __tring_sched();
    }
}

static void *thread_main(void *arg)
{
    int id = (int)(intptr_t)arg;
    pthread_mutex_lock(&mu);
    while (cur != id)
        pthread_cond_wait(&cv, &mu);
    pthread_mutex_unlock(&mu);
    my_id = id;
    if (id < NP) producer(id);
    else consumer(id - NP);
    my_id = -1;
    pthread_mutex_lock(&mu);
    alive[id] = 0;
    nalive--;
    cur = nalive ? pick(-1) : -1;
    pthread_cond_broadcast(&cv);
    pthread_mutex_unlock(&mu);
    return NULL;
}

static void run_seed(uint64_t seed, int mode)
{
    static const size_t caps[] = {0, 1, 2, 3, 4, 8};
    uint64_t r = mix(seed ^ 0x5eed);
    seed_now = seed;
    MODE = mode;
    NP = 1 + (int)(r % 3);
    NC = 1 + (int)((r >> 8) % 3);
    PER = 4 + (r >> 16) % 14;
    switch_den = (unsigned[]){2, 3, 4, 6, 10}[(r >> 24) % 5];
    Q = tring_create(caps[(r >> 32) % 6]);
    if (!Q) FAIL("create failed");
    total = (uint64_t)NP * PER;
    consumed = 0;
    failed = 0;
    memset(seen, 0, sizeof seen);
    srng = mix(seed * 7 + 1);
    steps = 0;
    nthreads = NP + NC;
    nalive = nthreads;
    pthread_t th[8];
    for (int i = 0; i < nthreads; i++) alive[i] = 1;
    for (int i = 0; i < nthreads; i++) pthread_create(&th[i], NULL, thread_main, (void *)(intptr_t)i);
    pthread_mutex_lock(&mu);
    cur = pick(-1);
    pthread_cond_broadcast(&cv);
    pthread_mutex_unlock(&mu);
    for (int i = 0; i < nthreads; i++) pthread_join(th[i], NULL);
    if (failed) FAIL("%s", failmsg);
    for (int p = 0; p < NP; p++)
        for (uint64_t i = 0; i < PER; i++)
            if (seen[p][i] != 1)
                FAIL("seed %llu: record %llu of producer %d popped %d times",
                     (unsigned long long)seed, (unsigned long long)i, p, seen[p][i]);
    tring_rec o;
    if (tring_try_pop(Q, &o)) FAIL("seed %llu: ring not empty after every record was popped", (unsigned long long)seed);
    tring_destroy(Q);
}

static void t_sched(int argc, char **argv)
{
    if (argc != 5) FAIL("usage");
    int mode = !strcmp(argv[2], "pop") ? 0 : !strcmp(argv[2], "batch") ? 1 : 2;
    uint64_t s0 = strtoull(argv[3], NULL, 10), n = strtoull(argv[4], NULL, 10);
    for (uint64_t s = s0; s < s0 + n; s++)
        run_seed(s, mode);
    printf("sched %s: %llu schedules ok\n", argv[2], (unsigned long long)n);
}

/* ===================================================================== lockstep */
/* A fixed script of (thread, operation) steps. Thread t waits (relaxed) until the
 * shared step counter reaches one of its steps, performs it, then advances the
 * counter (relaxed). Relaxed atomics give no happens-before, so the only ordering
 * between the threads' accesses to the records is whatever the ring provides. */
enum { OP_PUSH, OP_POP, OP_BATCH };
typedef struct { int thread, op, arg; } step_t;
static step_t script[20000];
static int nsteps, lthreads;
static atomic_int step_ctr;
static tring *LQ;
static _Atomic uint64_t next_push, next_pop; /* harness bookkeeping: atomic so it never races */
static atomic_int lfail;
static char lmsg[200];

static void lfailf(const char *m, long s)
{
    if (atomic_exchange_explicit(&lfail, 1, memory_order_relaxed) == 0)
        snprintf(lmsg, sizeof lmsg, "step %ld: %s", s, m); /* read by main after join */
}

static void *lock_main(void *arg)
{
    int me = (int)(intptr_t)arg;
    tring_rec r, buf[8];
    for (int s = 0; s < nsteps; s++) {
        if (script[s].thread != me) continue;
        int c;
        while ((c = atomic_load_explicit(&step_ctr, memory_order_relaxed)) != s) {
            if (c < 0) return NULL;
            sched_yield();
        }
        if (script[s].op == OP_PUSH) {
            uint64_t k = atomic_load_explicit(&next_push, memory_order_relaxed);
            make_rec(&r, 0, k);
            if (!tring_try_push(LQ, &r)) lfailf("push into a ring with free space failed", s);
            atomic_store_explicit(&next_push, k + 1, memory_order_relaxed);
        } else {
            size_t want = script[s].op == OP_POP ? 1 : (size_t)script[s].arg;
            size_t n = script[s].op == OP_POP ? (tring_try_pop(LQ, buf) ? 1 : 0) : tring_pop_batch(LQ, buf, want);
            if (n != want) lfailf("pop returned fewer records than were queued", s);
            uint64_t k = atomic_load_explicit(&next_pop, memory_order_relaxed);
            for (size_t i = 0; i < n; i++, k++)
                if (!rec_ok(&buf[i]) || buf[i].seq != k) lfailf("pop returned the wrong record", s);
            atomic_store_explicit(&next_pop, k, memory_order_relaxed);
        }
        int bad = atomic_load_explicit(&lfail, memory_order_relaxed);
        atomic_store_explicit(&step_ctr, bad ? -1 : s + 1, memory_order_relaxed);
        if (bad) return NULL;
    }
    return NULL;
}

static void build_script(int mode, int rounds, size_t cap)
{
    /* threads 0,1 produce; 2,3 consume; each round queues 1..3 records then drains them */
    nsteps = 0;
    for (int k = 0; k < rounds; k++) {
        int burst = mode == 0 ? 1 : 1 + k % (int)(cap < 3 ? cap : 3);
        for (int b = 0; b < burst; b++)
            script[nsteps++] = (step_t){(k + b) % 2, OP_PUSH, 0};
        int cons = 2 + k % 2;
        if (mode == 0 || (mode == 2 && k % 3 == 0)) {
            for (int b = 0; b < burst; b++)
                script[nsteps++] = (step_t){cons, OP_POP, 0};
        } else {
            script[nsteps++] = (step_t){cons, OP_BATCH, burst};
        }
    }
    lthreads = 4;
}

static void t_lockstep(int argc, char **argv)
{
    if (argc != 3) FAIL("usage");
    int mode = !strcmp(argv[2], "pop") ? 0 : !strcmp(argv[2], "batch") ? 1 : 2;
    static const size_t caps[] = {2, 3, 4};
    for (int c = 0; c < 3; c++) {
        LQ = tring_create(caps[c]);
        if (!LQ) FAIL("create failed");
        build_script(mode, 1500, tring_capacity(LQ) < 2 ? 2 : tring_capacity(LQ));
        atomic_store(&step_ctr, 0);
        atomic_store(&next_push, 0);
        atomic_store(&next_pop, 0);
        atomic_store(&lfail, 0);
        pthread_t th[4];
        for (int i = 0; i < lthreads; i++) pthread_create(&th[i], NULL, lock_main, (void *)(intptr_t)i);
        for (int i = 0; i < lthreads; i++) pthread_join(th[i], NULL);
        if (lfail) FAIL("lockstep %s, capacity %zu: %s", argv[2], tring_capacity(LQ), lmsg);
        tring_destroy(LQ);
    }
    printf("lockstep %s: ok\n", argv[2]);
}

/* ================================================================ single thread */
static void t_capacity(void)
{
    static const size_t ns[] = {0, 1, 2, 3, 4, 5, 7, 8, 9, 64, 100, 1000, 1024, 1025, 4096, 65535, 65536, 65537};
    for (size_t t = 0; t < sizeof ns / sizeof *ns; t++) {
        size_t n = ns[t], want = expect_cap(n);
        tring *q = tring_create(n);
        if (!q) FAIL("tring_create(%zu) returned NULL", n);
        size_t got = tring_capacity(q);
        if (got != want) FAIL("tring_create(%zu): capacity %zu, expected %zu", n, got, want);
        tring_rec r, o;
        for (size_t i = 0; i < want; i++) {
            make_rec(&r, 1, i);
            if (!tring_try_push(q, &r)) FAIL("capacity %zu: push %zu of %zu failed", want, i + 1, want);
        }
        make_rec(&r, 1, want);
        if (tring_try_push(q, &r)) FAIL("capacity %zu: push into full ring succeeded", want);
        for (size_t i = 0; i < want; i++) {
            if (!tring_try_pop(q, &o)) FAIL("capacity %zu: pop %zu failed", want, i);
            if (!rec_ok(&o) || o.seq != i) FAIL("capacity %zu: pop %zu returned wrong record", want, i);
        }
        if (tring_try_pop(q, &o)) FAIL("capacity %zu: pop from empty ring succeeded", want);
        tring_destroy(q);
    }
    puts("capacity: ok");
}

static void t_nonblocking(void)
{
    static const size_t ns[] = {2, 8, 1000};
    for (size_t t = 0; t < 3; t++) {
        tring *q = tring_create(ns[t]);
        if (!q) FAIL("create failed");
        size_t cap = tring_capacity(q);
        tring_rec r, o, b[4];
        for (int lap = 0; lap < 5; lap++) {
            if (tring_try_pop(q, &o)) FAIL("pop on empty ring returned true (lap %d)", lap);
            if (tring_pop_batch(q, b, 4) != 0) FAIL("pop_batch on empty ring returned non-zero (lap %d)", lap);
            for (size_t i = 0; i < cap; i++) { make_rec(&r, 2, i); if (!tring_try_push(q, &r)) FAIL("push failed (lap %d)", lap); }
            for (int k = 0; k < 3; k++)
                if (tring_try_push(q, &r)) FAIL("push into full ring returned true (lap %d)", lap);
            if (tring_pop_batch(q, b, 0) != 0) FAIL("pop_batch with max 0 returned non-zero");
            size_t half = cap / 2 + 1;
            for (size_t i = 0; i < half; i++) if (!tring_try_pop(q, &o)) FAIL("pop failed");
            for (size_t i = 0; i < half; i++) { make_rec(&r, 2, i); if (!tring_try_push(q, &r)) FAIL("push after partial drain failed (lap %d)", lap); }
            if (tring_try_push(q, &r)) FAIL("push into full wrapped ring returned true (lap %d)", lap);
            for (size_t i = 0; i < cap; i++) if (!tring_try_pop(q, &o)) FAIL("drain pop failed");
        }
        tring_destroy(q);
    }
    puts("nonblocking: ok");
}

static void t_sequential(void)
{
    static const size_t ns[] = {2, 3, 8, 1000};
    uint64_t rng = 12345;
    for (size_t t = 0; t < 4; t++) {
        tring *q = tring_create(ns[t]);
        if (!q) FAIL("create failed");
        size_t cap = tring_capacity(q);
        uint64_t pushed = 0, popped = 0;
        tring_rec r, o;
        tring_rec *b = malloc(sizeof(tring_rec) * (2 * cap + 2));
        for (long op = 0; op < 3000000; op++) {
            rng = mix(rng);
            int kind = (int)(rng % 10);
            if (kind < 5) {
                make_rec(&r, 3, pushed);
                bool ok = tring_try_push(q, &r);
                bool want = pushed - popped < cap;
                if (ok != want) FAIL("cap %zu op %ld: push returned %d with %llu queued", cap, op, ok, (unsigned long long)(pushed - popped));
                if (ok) pushed++;
            } else if (kind < 8) {
                bool ok = tring_try_pop(q, &o);
                bool want = pushed != popped;
                if (ok != want) FAIL("cap %zu op %ld: pop returned %d with %llu queued", cap, op, ok, (unsigned long long)(pushed - popped));
                if (ok) {
                    if (!rec_ok(&o) || o.seq != popped) FAIL("cap %zu op %ld: pop returned record %llu, expected %llu", cap, op, (unsigned long long)o.seq, (unsigned long long)popped);
                    popped++;
                }
            } else {
                size_t max = (size_t)((rng >> 20) % (2 * cap + 2));
                size_t n = tring_pop_batch(q, b, max);
                size_t avail = (size_t)(pushed - popped);
                size_t want = avail < max ? avail : max;
                if (n != want) FAIL("cap %zu op %ld: pop_batch(max=%zu) returned %zu with %zu queued", cap, op, max, n, avail);
                for (size_t i = 0; i < n; i++) {
                    if (!rec_ok(&b[i]) || b[i].seq != popped) FAIL("cap %zu op %ld: pop_batch record %zu wrong", cap, op, i);
                    popped++;
                }
            }
        }
        free(b);
        tring_destroy(q);
    }
    puts("sequential: ok");
}

int main(int argc, char **argv)
{
    if (argc < 2) FAIL("usage");
    if (!strcmp(argv[1], "capacity")) t_capacity();
    else if (!strcmp(argv[1], "nonblocking")) t_nonblocking();
    else if (!strcmp(argv[1], "sequential")) t_sequential();
    else if (!strcmp(argv[1], "sched")) t_sched(argc, argv);
    else if (!strcmp(argv[1], "lockstep")) t_lockstep(argc, argv);
    else FAIL("unknown test");
    return 0;
}
