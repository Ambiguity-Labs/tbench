CC      ?= cc
CFLAGS  ?= -O2 -g
CFLAGS  += -std=c11 -Wall -Wextra -pthread -Iinclude -Isrc

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:.c=.o)

all: libtring.a tests/smoke

libtring.a: $(OBJS)
	ar rcs $@ $^

src/%.o: src/%.c src/tring_internal.h include/tring.h
	$(CC) $(CFLAGS) -c $< -o $@

tests/smoke: tests/smoke.c libtring.a
	$(CC) $(CFLAGS) $< -L. -ltring -o $@

check: tests/smoke
	./tests/smoke

clean:
	rm -f src/*.o libtring.a tests/smoke

.PHONY: all check clean
