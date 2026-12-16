# tring

Bounded multi-producer / multi-consumer ring for 64-byte telemetry records.
Capture threads push, exporter threads pop (singly or in batches).

    include/tring.h        public interface
    src/tring_internal.h   cell layout and slot protocol
    src/ring.c             create / destroy / capacity
    src/push.c             tring_try_push
    src/pop.c              tring_try_pop
    src/batch.c            tring_pop_batch

`make` builds `libtring.a`; `make check` runs the smoke test. Downstream projects
compile `src/*.c` directly into their own builds.
