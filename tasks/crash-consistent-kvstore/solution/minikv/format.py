"""On-disk record format of the minikv log.

A log is a sequence of records:

    magic:u8  crc32:u32  klen:u32  vlen:u32  key[klen]  value[vlen]

vlen == TOMBSTONE marks a deletion and carries no value bytes. The CRC covers
klen..value, so a record that was only partly written by a crash (a torn tail)
is recognised and never replayed.
"""
from __future__ import annotations

import struct
import zlib
from typing import Iterator

MAGIC = 0xA7
HEADER = struct.Struct("<BIII")  # magic, crc, klen, vlen
_LENS = struct.Struct("<II")
TOMBSTONE = 0xFFFFFFFF

MAX_KEY = 1024
MAX_VALUE = 64 * 1024


def encode(key: bytes, value: bytes | None) -> bytes:
    """Serialise one update; value None means delete."""
    payload = _LENS.pack(len(key), TOMBSTONE if value is None else len(value)) + key + (value or b"")
    return struct.pack("<BI", MAGIC, zlib.crc32(payload)) + payload


def decode(buf: bytes) -> Iterator[tuple[bytes, bytes | None, int]]:
    """Yield (key, value-or-None, end_offset) for each intact record in buf.

    Stops at the end of the buffer or at the first record that is short, has a
    bad magic byte or length, or fails its CRC; everything from there on is a
    torn tail. The last end_offset yielded is the length of the valid prefix."""
    pos, n = 0, len(buf)
    while pos + HEADER.size <= n:
        magic, crc, klen, vlen = HEADER.unpack_from(buf, pos)
        if magic != MAGIC or not 1 <= klen <= MAX_KEY:
            return
        dlen = 0 if vlen == TOMBSTONE else vlen
        if dlen > MAX_VALUE:
            return
        body = pos + HEADER.size
        stop = body + klen + dlen
        if stop > n or zlib.crc32(buf[pos + 5:stop]) != crc:
            return
        key = buf[body:body + klen]
        yield key, (None if vlen == TOMBSTONE else buf[body + klen:stop]), stop
        pos = stop
