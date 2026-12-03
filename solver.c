/*
 * solver.c - Cache Lab Bonus.
 *
 * The cache API tells us hit/miss for one access.  The probe order below
 * is chosen so that the geometry is independent of the replacement policy.
 */
#include "solver.h"

void solve(void)
{
    int b = 0, s = 9, E = 0;
    int c, k, n, t;
    int all_hit;
    int a0_hits = 0, a1_hits = 0;
    const int trials = 24;
    uint32_t addr;

    /* 1. Block offset: 0 and 1<<b are in the same block until 1<<b
     *    crosses the block boundary. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load((uint32_t)1u << b))
        b++;

    /*
     * 2. Associativity.  Blocks k * 512 all map to set 0 for every
     *    allowed s (s <= 9).  After loading n of them, all n are still
     *    resident iff n <= E; if n > E, at least one is absent and
     *    testing all n must produce a miss.  This is independent of the
     *    replacement policy.
     */
    for (n = 1; n <= 16; n++) {
        cache_flush();
        for (k = 0; k < n; k++) {
            addr = ((uint32_t)k * 512u) << b;
            cache_load(addr);
        }

        all_hit = 1;
        for (k = 0; k < n; k++) {
            addr = ((uint32_t)k * 512u) << b;
            if (!cache_load(addr)) {
                all_hit = 0;
                break;
            }
        }

        if (!all_hit)
            break;
        E = n;
    }

    /*
     * 3. Set index bits.  For a candidate c, E + 1 blocks spaced 2^c
     *    blocks apart are in distinct sets when c < s (and all fit),
     *    but all collide in one set when c >= s.  The first c that
     *    produces a miss is therefore s.
     */
    for (c = 1; c <= 9; c++) {
        cache_flush();
        for (k = 0; k <= E; k++) {
            addr = ((uint32_t)k << c) << b;
            cache_load(addr);
        }

        all_hit = 1;
        for (k = 0; k <= E; k++) {
            addr = ((uint32_t)k << c) << b;
            if (!cache_load(addr)) {
                all_hit = 0;
                break;
            }
        }

        if (!all_hit) {
            s = c;
            break;
        }
    }

    /*
     * 4. Write allocate.  A store miss either brings the block in
     *    (the following load hits) or leaves the cache unchanged (the
     *    following load misses).
     */
    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0) ? 1 : 0;

    /*
     * 5. Replacement policy, only relevant for E > 1.
     *
     *    Fill one set with A0..A(E-1), touch A0 (LRU becomes recent,
     *    FIFO order unchanged), then insert X.  LRU evicts A1; FIFO
     *    evicts A0.  A0 and A1 are probed in separate trials so that
     *    the probe itself cannot evict the other candidate.
     *
     *    LRU:   A0 always hits, A1 always misses.
     *    FIFO:  A0 always misses, A1 always hits.
     *    RANDOM gives varying results; 24 trials make a false
     *    deterministic classification vanishingly unlikely.
     */
    int policy = POLICY_LRU;
    if (E > 1) {
        for (t = 0; t < trials; t++) {
            /* Probe A0. */
            cache_flush();
            for (k = 0; k < E; k++)
                cache_load(((uint32_t)k * 512u) << b);
            cache_load(0);
            cache_load(((uint32_t)E * 512u) << b);
            if (cache_load(0))
                a0_hits++;

            /* Probe A1 in a fresh trial. */
            cache_flush();
            for (k = 0; k < E; k++)
                cache_load(((uint32_t)k * 512u) << b);
            cache_load(0);
            cache_load(((uint32_t)E * 512u) << b);
            if (cache_load(512u << b))
                a1_hits++;
        }

        if (a0_hits == trials && a1_hits == 0)
            policy = POLICY_LRU;
        else if (a0_hits == 0 && a1_hits == trials)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, write_allocate);
}