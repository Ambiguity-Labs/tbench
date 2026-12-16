/* Internal layout and slot protocol shared by the tring sources. */
#ifndef TRING_INTERNAL_H
#define TRING_INTERNAL_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#include "tring.h"

#define TRING_CACHELINE 64

/*
 * Slot protocol. Ring position pos maps to cell pos & mask. The cell's sequence
 * number says who may touch it:
 *   seq == pos             free: the producer that claims position pos may fill it
 *   seq == pos + 1         full: the consumer that claims position pos may empty it
 *   seq == pos + capacity  emptied; free for the producer of the next lap
 * Positions are claimed with a CAS on tail (producers) or head (consumers).
 */
typedef struct tring_cell {
    _Atomic size_t seq;
    tring_rec rec;
} tring_cell;

struct tring {
    _Alignas(TRING_CACHELINE) _Atomic size_t tail; /* next position to push */
    _Alignas(TRING_CACHELINE) _Atomic size_t head; /* next position to pop */
    _Alignas(TRING_CACHELINE) size_t mask;
    tring_cell *cells;
};

static inline tring_cell *tring_cell_at(const tring *q, size_t pos)
{
    return &q->cells[pos & q->mask];
}

/* Signed distance between a cell's sequence number and a position. */
static inline intptr_t tring_seq_diff(size_t seq, size_t pos)
{
    return (intptr_t)(seq - pos);
}

/* Current sequence number of a cell. Acquire: pairs with the release in
 * tring_mark_full (consumer sees the record) and tring_mark_free (producer's
 * overwrite happens after the consumer's copy). The relaxed CAS on head/tail
 * only arbitrates ownership; it orders nothing. */
static inline size_t tring_seq(const tring_cell *c)
{
    return atomic_load_explicit(&c->seq, memory_order_acquire);
}

/* Producer side: the record for pos has been written. */
static inline void tring_mark_full(tring_cell *c, size_t pos)
{
    atomic_store_explicit(&c->seq, pos + 1, memory_order_release);
}

/* Consumer side: the record for pos has been taken; hand the cell to the
 * producer of the next lap. */
static inline void tring_mark_free(const tring *q, tring_cell *c, size_t pos)
{
    atomic_store_explicit(&c->seq, pos + q->mask + 1, memory_order_release);
}

#endif
