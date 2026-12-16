/*
 * tring - bounded multi-producer / multi-consumer ring for telemetry records.
 *
 * Records are copied by value into and out of the ring. Any number of threads
 * may push and pop concurrently. No call ever blocks: a push into a full ring
 * or a pop from an empty ring fails immediately.
 */
#ifndef TRING_H
#define TRING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct tring_rec {
    uint64_t ts_ns;   /* capture timestamp */
    uint32_t src;     /* capture queue that produced the record */
    uint32_t kind;
    uint64_t seq;     /* per-source sequence number */
    uint64_t val[4];
    uint64_t check;   /* producer-defined checksum; opaque to the ring */
} tring_rec;          /* 64 bytes */

typedef struct tring tring;

/* Create a ring. Its capacity is the smallest power of two that is
 * >= min_records and >= 2. Returns NULL if allocation fails. */
tring *tring_create(size_t min_records);
void tring_destroy(tring *q);
size_t tring_capacity(const tring *q);

/* Copy *rec into the ring. Returns false if the ring is full. */
bool tring_try_push(tring *q, const tring_rec *rec);

/* Pop the oldest record into *out. Returns false if the ring is empty. */
bool tring_try_pop(tring *q, tring_rec *out);

/* Pop up to max of the oldest records into out[0..n-1], oldest first.
 * Returns n (0 if the ring is empty). */
size_t tring_pop_batch(tring *q, tring_rec *out, size_t max);

#endif
