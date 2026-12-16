/* Consumer side: single pops. */
#include "tring_internal.h"

bool tring_try_pop(tring *q, tring_rec *out)
{
    size_t pos = atomic_load_explicit(&q->head, memory_order_relaxed);
    tring_cell *c;
    for (;;) {
        c = tring_cell_at(q, pos);
        intptr_t diff = tring_seq_diff(tring_seq(c), pos + 1);
        if (diff == 0) {
            if (atomic_compare_exchange_weak_explicit(&q->head, &pos, pos + 1,
                                                      memory_order_relaxed,
                                                      memory_order_relaxed))
                break;
        } else if (diff < 0) {
            return false; /* empty */
        } else {
            pos = atomic_load_explicit(&q->head, memory_order_relaxed);
        }
    }
    /* give the cell back to producers as early as possible; the record is
       ours now that head has moved past it */
    tring_mark_free(q, c, pos);
    *out = c->rec;
    return true;
}
