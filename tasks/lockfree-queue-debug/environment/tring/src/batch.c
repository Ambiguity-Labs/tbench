/* Consumer side: batch pops (the exporters drain up to 64 records at a time). */
#include "tring_internal.h"

size_t tring_pop_batch(tring *q, tring_rec *out, size_t max)
{
    if (max == 0)
        return 0;
    size_t pos = atomic_load_explicit(&q->head, memory_order_relaxed);
    size_t n;
    for (;;) {
        /* everything between head and tail has been pushed */
        size_t tail = atomic_load_explicit(&q->tail, memory_order_acquire);
        if (tail == pos)
            return 0;
        n = tail - pos;
        if (n > max)
            n = max;
        if (atomic_compare_exchange_weak_explicit(&q->head, &pos, pos + n,
                                                  memory_order_relaxed,
                                                  memory_order_relaxed))
            break;
    }
    tring_cell *first = tring_cell_at(q, pos);
    for (size_t i = 0; i < n; i++) {
        out[i] = first[i].rec;
        atomic_store_explicit(&first[i].seq, pos + i + q->mask, memory_order_release);
    }
    return n;
}
