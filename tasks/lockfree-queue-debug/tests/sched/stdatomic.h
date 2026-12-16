/* Scheduling-point shim for <stdatomic.h> (verifier only).
 *
 * Every C11 atomic operation calls __tring_sched() before and after it, which hands control to a
 * deterministic, seeded scheduler that runs exactly one test thread at a time
 * (systematic concurrency testing in the style of CHESS / PCT). Types, memory_order
 * and atomic_init come from the real header. */
#ifndef TRING_SCHED_STDATOMIC_H
#define TRING_SCHED_STDATOMIC_H
#include_next <stdatomic.h>

void __tring_sched(void);

#define __TS_VAL(P) __typeof__((void)0, *(P))

#undef atomic_load_explicit
#define atomic_load_explicit(P, MO) __extension__({ __tring_sched(); \
    __auto_type __tp = (P); __TS_VAL(__tp) __tv; __atomic_load(__tp, &__tv, (MO)); __tring_sched(); __tv; })
#undef atomic_load
#define atomic_load(P) atomic_load_explicit(P, __ATOMIC_SEQ_CST)

#undef atomic_store_explicit
#define atomic_store_explicit(P, V, MO) __extension__({ __tring_sched(); \
    __auto_type __tp = (P); __TS_VAL(__tp) __tv = (V); __atomic_store(__tp, &__tv, (MO)); __tring_sched(); })
#undef atomic_store
#define atomic_store(P, V) atomic_store_explicit(P, V, __ATOMIC_SEQ_CST)

#undef atomic_exchange_explicit
#define atomic_exchange_explicit(P, V, MO) __extension__({ __tring_sched(); \
    __auto_type __tp = (P); __TS_VAL(__tp) __tv = (V), __tr; __atomic_exchange(__tp, &__tv, &__tr, (MO)); __tring_sched(); __tr; })
#undef atomic_exchange
#define atomic_exchange(P, V) atomic_exchange_explicit(P, V, __ATOMIC_SEQ_CST)

#undef atomic_compare_exchange_strong_explicit
#define atomic_compare_exchange_strong_explicit(P, E, D, S, F) __extension__({ __tring_sched(); \
    __auto_type __tp = (P); __TS_VAL(__tp) __td = (D); _Bool __tok = __atomic_compare_exchange(__tp, (E), &__td, 0, (S), (F)); __tring_sched(); __tok; })
#undef atomic_compare_exchange_weak_explicit
#define atomic_compare_exchange_weak_explicit(P, E, D, S, F) __extension__({ __tring_sched(); \
    __auto_type __tp = (P); __TS_VAL(__tp) __td = (D); _Bool __tok = __atomic_compare_exchange(__tp, (E), &__td, 1, (S), (F)); __tring_sched(); __tok; })
#undef atomic_compare_exchange_strong
#define atomic_compare_exchange_strong(P, E, D) \
    atomic_compare_exchange_strong_explicit(P, E, D, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#undef atomic_compare_exchange_weak
#define atomic_compare_exchange_weak(P, E, D) \
    atomic_compare_exchange_weak_explicit(P, E, D, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)

#undef atomic_fetch_add_explicit
#define atomic_fetch_add_explicit(P, V, MO) __extension__({ __tring_sched(); __auto_type __tf = __atomic_fetch_add((P), (V), (MO)); __tring_sched(); __tf; })
#undef atomic_fetch_sub_explicit
#define atomic_fetch_sub_explicit(P, V, MO) __extension__({ __tring_sched(); __auto_type __tf = __atomic_fetch_sub((P), (V), (MO)); __tring_sched(); __tf; })
#undef atomic_fetch_or_explicit
#define atomic_fetch_or_explicit(P, V, MO) __extension__({ __tring_sched(); __auto_type __tf = __atomic_fetch_or((P), (V), (MO)); __tring_sched(); __tf; })
#undef atomic_fetch_xor_explicit
#define atomic_fetch_xor_explicit(P, V, MO) __extension__({ __tring_sched(); __auto_type __tf = __atomic_fetch_xor((P), (V), (MO)); __tring_sched(); __tf; })
#undef atomic_fetch_and_explicit
#define atomic_fetch_and_explicit(P, V, MO) __extension__({ __tring_sched(); __auto_type __tf = __atomic_fetch_and((P), (V), (MO)); __tring_sched(); __tf; })
#undef atomic_fetch_add
#define atomic_fetch_add(P, V) atomic_fetch_add_explicit(P, V, __ATOMIC_SEQ_CST)
#undef atomic_fetch_sub
#define atomic_fetch_sub(P, V) atomic_fetch_sub_explicit(P, V, __ATOMIC_SEQ_CST)
#undef atomic_fetch_or
#define atomic_fetch_or(P, V) atomic_fetch_or_explicit(P, V, __ATOMIC_SEQ_CST)
#undef atomic_fetch_xor
#define atomic_fetch_xor(P, V) atomic_fetch_xor_explicit(P, V, __ATOMIC_SEQ_CST)
#undef atomic_fetch_and
#define atomic_fetch_and(P, V) atomic_fetch_and_explicit(P, V, __ATOMIC_SEQ_CST)

#undef atomic_thread_fence
#define atomic_thread_fence(MO) __extension__({ __tring_sched(); __atomic_thread_fence(MO); __tring_sched(); })
#undef atomic_flag_test_and_set_explicit
#define atomic_flag_test_and_set_explicit(P, MO) __extension__({ __tring_sched(); _Bool __tf = __atomic_test_and_set((P), (MO)); __tring_sched(); __tf; })
#undef atomic_flag_test_and_set
#define atomic_flag_test_and_set(P) atomic_flag_test_and_set_explicit(P, __ATOMIC_SEQ_CST)
#undef atomic_flag_clear_explicit
#define atomic_flag_clear_explicit(P, MO) __extension__({ __tring_sched(); __atomic_clear((P), (MO)); __tring_sched(); })
#undef atomic_flag_clear
#define atomic_flag_clear(P) atomic_flag_clear_explicit(P, __ATOMIC_SEQ_CST)

#endif
