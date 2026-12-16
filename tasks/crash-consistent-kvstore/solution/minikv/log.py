"""Append-only log writer."""
from __future__ import annotations

from . import format as fmt

LOG = "data.log"


class LogWriter:
    def __init__(self, vfs, directory: str, name: str = LOG):
        self._vfs = vfs
        self._dir = directory
        self.path = f"{directory}/{name}"
        created = not vfs.exists(self.path)
        self._f = vfs.open(self.path, "ab")
        if created:
            # the new file's directory entry must be durable before anything
            # acknowledged is stored in it
            self._f.fsync()
            vfs.fsync_dir(directory)

    def append(self, key: bytes, value: bytes | None) -> None:
        """Returns once the record is durable."""
        self._f.write(fmt.encode(key, value))
        self._f.fsync()

    def sync(self) -> None:
        self._f.fsync()

    def close(self) -> None:
        if self._f is not None:
            self._f.close()
            self._f = None
