/* Producer side. */
#include "tring_internal.h"

bool tring_try_push(tring *q, const tring_rec *rec)
{
    size_t pos = atomic_load_explicit(&q->tail, memory_order_relaxed);
    tring_cell *c;
    for (;;) {
        c = tring_cell_at(q, pos);
        intptr_t diff = tring_seq_diff(tring_seq(c), pos);
        if (diff == 0) {
            if (atomic_compare_exchange_weak_explicit(&q->tail, &pos, pos + 1,
                                                      memory_order_relaxed,
                                                      memory_order_relaxed))
                break;
        } else if (diff < 0) {
            return false; /* full: the cell still holds last lap's record */
        } else {
            pos = atomic_load_explicit(&q->tail, memory_order_relaxed);
        }
    }
    c->rec = *rec;
    tring_mark_full(c, pos);
    return true;
}
