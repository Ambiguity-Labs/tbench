"""On-disk record format of the minikv log.

A log is a sequence of records:

    klen:u32  vlen:u32  key[klen]  value[vlen]

vlen == TOMBSTONE marks a deletion and carries no value bytes.
"""
from __future__ import annotations

import struct
from typing import Iterator

HEADER = struct.Struct("<II")
TOMBSTONE = 0xFFFFFFFF

MAX_KEY = 1024
MAX_VALUE = 64 * 1024


def encode(key: bytes, value: bytes | None) -> bytes:
    """Serialise one update; value None means delete."""
    if value is None:
        return HEADER.pack(len(key), TOMBSTONE) + key
    return HEADER.pack(len(key), len(value)) + key + value


def decode(buf: bytes) -> Iterator[tuple[bytes, bytes | None, int]]:
    """Yield (key, value-or-None, end_offset) for each record in buf.

    Stops at the end of the buffer."""
    pos = 0
    while pos + HEADER.size <= len(buf):
        klen, vlen = HEADER.unpack_from(buf, pos)
        pos += HEADER.size
        key = buf[pos:pos + klen]
        pos += klen
        if vlen == TOMBSTONE:
            yield key, None, pos
            continue
        value = buf[pos:pos + vlen]
        pos += vlen
        yield key, value, pos
