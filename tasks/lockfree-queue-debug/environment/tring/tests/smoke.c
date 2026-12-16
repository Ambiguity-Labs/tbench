#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "tring.h"

int main(void)
{
    tring *q = tring_create(100);
    assert(q);
    assert(tring_capacity(q) >= 100);

    tring_rec r, o;
    memset(&r, 0, sizeof r);
    for (uint64_t i = 0; i < 50; i++) {
        r.seq = i;
        assert(tring_try_push(q, &r));
    }
    for (uint64_t i = 0; i < 50; i++) {
        assert(tring_try_pop(q, &o));
        assert(o.seq == i);
    }
    assert(!tring_try_pop(q, &o));

    for (uint64_t i = 0; i < 10; i++) {
        r.seq = i;
        assert(tring_try_push(q, &r));
    }
    tring_rec b[8];
    assert(tring_pop_batch(q, b, 8) == 8);
    for (int i = 0; i < 8; i++)
        assert(b[i].seq == (uint64_t)i);
    assert(tring_pop_batch(q, b, 8) == 2);
    assert(tring_pop_batch(q, b, 8) == 0);

    tring_destroy(q);
    puts("smoke: ok");
    return 0;
}
