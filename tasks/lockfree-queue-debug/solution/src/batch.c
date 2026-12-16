/* Consumer side: batch pops (the exporters drain up to 64 records at a time). */
#include "tring_internal.h"

size_t tring_pop_batch(tring *q, tring_rec *out, size_t max)
{
    if (max == 0)
        return 0;
    size_t pos = atomic_load_explicit(&q->head, memory_order_relaxed);
    size_t n;
    for (;;) {
        /* tail counts claimed positions, not written records: count the
           consecutive cells whose records have been published */
        intptr_t diff = tring_seq_diff(tring_seq(tring_cell_at(q, pos)), pos + 1);
        if (diff < 0)
            return 0; /* empty */
        if (diff > 0) {
            pos = atomic_load_explicit(&q->head, memory_order_relaxed);
            continue;
        }
        n = 1;
        while (n < max && n <= q->mask && tring_seq(tring_cell_at(q, pos + n)) == pos + n + 1)
            n++;
        if (atomic_compare_exchange_weak_explicit(&q->head, &pos, pos + n,
                                                  memory_order_relaxed,
                                                  memory_order_relaxed))
            break;
    }
    for (size_t i = 0; i < n; i++) {
        tring_cell *c = tring_cell_at(q, pos + i);
        out[i] = c->rec;
        tring_mark_free(q, c, pos + i);
    }
    return n;
}
