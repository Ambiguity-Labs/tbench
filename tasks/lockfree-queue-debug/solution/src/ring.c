/* Ring lifetime: creation, destruction, capacity. */
#include <stdlib.h>

#include "tring_internal.h"

/* Number of cells for a requested minimum size. */
static size_t tring_round_capacity(size_t n)
{
    size_t c = 2;
    while (c < n)
        c <<= 1;
    return c;
}

tring *tring_create(size_t min_records)
{
    size_t cap = tring_round_capacity(min_records);
    tring *q = aligned_alloc(TRING_CACHELINE, sizeof *q);
    if (!q)
        return NULL;
    /* C11: the size passed to aligned_alloc must be a multiple of the alignment */
    size_t bytes = (cap * sizeof(tring_cell) + TRING_CACHELINE - 1) & ~(size_t)(TRING_CACHELINE - 1);
    q->cells = aligned_alloc(TRING_CACHELINE, bytes);
    if (!q->cells) {
        free(q);
        return NULL;
    }
    for (size_t i = 0; i < cap; i++)
        atomic_init(&q->cells[i].seq, i);
    q->mask = cap - 1;
    atomic_init(&q->tail, 0);
    atomic_init(&q->head, 0);
    return q;
}

void tring_destroy(tring *q)
{
    if (!q)
        return;
    free(q->cells);
    free(q);
}

size_t tring_capacity(const tring *q)
{
    return q->mask + 1;
}
