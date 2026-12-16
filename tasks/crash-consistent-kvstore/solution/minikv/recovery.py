"""Rebuilding the in-memory table from the files in the store directory."""
from __future__ import annotations

from . import format as fmt
from .compaction import COMPACT
from .log import LOG


def recover(vfs, directory: str) -> dict[bytes, bytes]:
    """Return the table stored in directory (empty if there is no log yet).

    Leaves the directory ready for appending: an unfinished compaction is
    discarded and a torn tail is durably cut off the log."""
    log_path, compact_path = f"{directory}/{LOG}", f"{directory}/{COMPACT}"
    if vfs.exists(compact_path):
        # compaction only renames a fully synced file over the log, so a
        # leftover compact file was never committed: the log is authoritative
        vfs.unlink(compact_path)
    data: dict[bytes, bytes] = {}
    if not vfs.exists(log_path):
        return data
    f = vfs.open(log_path, "rb")
    try:
        buf = f.read()
    finally:
        f.close()
    end = 0
    for key, value, end in fmt.decode(buf):
        if value is None:
            data.pop(key, None)
        else:
            data[key] = value
    if end < len(buf):
        # new records must not land behind garbage that replay would stop at
        f = vfs.open(log_path, "r+b")
        try:
            f.truncate(end)
            f.fsync()
        finally:
            f.close()
    return data
