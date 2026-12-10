/*
 * solver.c - Infer the cache geometry and policies from hit/miss responses.
 */
#include "solver.h"

/* If any block was evicted, the first missing block ends the second pass.
   Up to that point every reread is a hit and cannot change membership. */
static int all_fit(int count, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < count; i++)
        cache_load(i * stride);
    for (int i = 0; i < count; i++)
        if (!cache_load(i * stride))
            return 0;
    return 1;
}

static int replacement_policy(int ways, uint32_t stride)
{
    if (ways == 1)
        return POLICY_LRU;

    /* Cycling through E+1 distinct blocks in one set always misses under
       FIFO and LRU. A random victim can leave the next block resident. */
    cache_flush();
    for (int i = 0; i < ways + 1 + 64; i++)
        if (cache_load((i % (ways + 1)) * stride))
            return POLICY_RANDOM;

    /* Refresh the oldest block, then force a replacement. Only LRU
       promotes the refreshed block, so only LRU retains block zero. */
    cache_flush();
    for (int i = 0; i < ways; i++)
        cache_load(i * stride);
    cache_load(0);
    cache_load(ways * stride);
    return cache_load(0) ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b = 0;

    /* The first power-of-two offset that misses is the block size. */
    cache_flush();
    cache_load(0);
    while (cache_load(1u << b))
        b++;

    /* With at most nine index bits (solver.h), this stride fixes the set. */
    uint32_t stride = 1u << (b + 9);
    int ways = 1;
    while (all_fit(ways + 1, stride))
        ways++;

    /* E+1 blocks fit while distributed over multiple sets. At stride
       2^(b+s) they all map to the same set for the first time. */
    int s = 0;
    while (all_fit(ways + 1, 1u << (b + s)))
        s++;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);

    int policy = replacement_policy(ways, 1u << (b + s));
    report(b, s, ways, policy, write_allocate);
}
