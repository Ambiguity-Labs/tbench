"""Append-only log writer."""
from __future__ import annotations

from . import format as fmt

LOG = "data.log"

# fsync is slow on the gateways' eMMC; acknowledge writes in groups
SYNC_EVERY = 8


class LogWriter:
    def __init__(self, vfs, directory: str, name: str = LOG):
        self._vfs = vfs
        self._dir = directory
        self.path = f"{directory}/{name}"
        self._f = vfs.open(self.path, "ab")
        self._pending = 0

    def append(self, key: bytes, value: bytes | None) -> None:
        self._f.write(fmt.encode(key, value))
        self._pending += 1
        if self._pending >= SYNC_EVERY:
            self.sync()

    def sync(self) -> None:
        self._f.fsync()
        self._pending = 0

    def close(self) -> None:
        if self._f is not None:
            self.sync()
            self._f.close()
            self._f = None
