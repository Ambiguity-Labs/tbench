"""Rebuilding the in-memory table from the files in the store directory."""
from __future__ import annotations

from . import format as fmt
from .compaction import COMPACT
from .log import LOG


def recover(vfs, directory: str) -> dict[bytes, bytes]:
    """Return the table stored in directory (empty if there is no log yet)."""
    log_path, compact_path = f"{directory}/{LOG}", f"{directory}/{COMPACT}"
    if vfs.exists(compact_path):
        # a compaction was interrupted after its output was written: finish it
        vfs.rename(compact_path, log_path)
    data: dict[bytes, bytes] = {}
    if not vfs.exists(log_path):
        return data
    f = vfs.open(log_path, "rb")
    try:
        buf = f.read()
    finally:
        f.close()
    for key, value, _end in fmt.decode(buf):
        if value is None:
            data.pop(key, None)
        else:
            data[key] = value
    return data
