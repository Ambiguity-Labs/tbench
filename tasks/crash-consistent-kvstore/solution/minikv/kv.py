"""minikv - a small log-structured key-value store.

All live data is kept in memory; every update is appended to a log file in the
store's directory, and the log is replayed when the store is opened.

    kv = KV(vfs, "/var/lib/gateway/state")
    kv.put(b"wifi.ssid", b"plant-3")
    kv.get(b"wifi.ssid")        # -> b"plant-3"
    kv.delete(b"wifi.ssid")
    kv.keys()                   # -> list of keys currently stored
    kv.compact()                # rewrite the log with only the live records
    kv.close()

Keys are non-empty bytes of at most 1 KiB, values are bytes of at most 64 KiB
(empty values are allowed). put/delete/compact return once their effect is
durable.

Modules: format (record encoding), log (append-only writer), recovery
(replay at open), compaction (log rewrite).
"""
from __future__ import annotations

from . import format as fmt
from .compaction import compact as _compact
from .log import LogWriter
from .recovery import recover


class KV:
    def __init__(self, vfs, directory: str):
        self._vfs = vfs
        self._dir = directory.rstrip("/") or "/"
        self._data = recover(vfs, self._dir)
        self._log: LogWriter | None = LogWriter(vfs, self._dir)

    def get(self, key: bytes) -> bytes | None:
        return self._data.get(bytes(key))

    def keys(self) -> list[bytes]:
        return list(self._data)

    def put(self, key: bytes, value: bytes) -> None:
        key, value = bytes(key), bytes(value)
        _check_key(key)
        if len(value) > fmt.MAX_VALUE:
            raise ValueError("value too large")
        self._writer().append(key, value)
        self._data[key] = value

    def delete(self, key: bytes) -> None:
        key = bytes(key)
        _check_key(key)
        if key not in self._data:
            return
        self._writer().append(key, None)
        del self._data[key]

    def compact(self) -> None:
        self._log = _compact(self._vfs, self._dir, self._data, self._writer())

    def close(self) -> None:
        if self._log is not None:
            self._log.close()
            self._log = None

    def _writer(self) -> LogWriter:
        if self._log is None:
            raise ValueError("store is closed")
        return self._log


def _check_key(key: bytes) -> None:
    if not key or len(key) > fmt.MAX_KEY:
        raise ValueError("keys must be 1..1024 bytes")
