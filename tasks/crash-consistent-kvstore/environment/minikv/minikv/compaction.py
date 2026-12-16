"""Rewriting the log so it only holds live records."""
from __future__ import annotations

from . import format as fmt
from .log import LOG, LogWriter

COMPACT = "data.log.compact"


def compact(vfs, directory: str, data: dict[bytes, bytes], writer: LogWriter) -> LogWriter:
    """Replace the log with one record per live key; returns the writer to use next."""
    tmp_path, log_path = f"{directory}/{COMPACT}", f"{directory}/{LOG}"
    tmp = vfs.open(tmp_path, "wb")
    try:
        tmp.write(b"".join(fmt.encode(k, v) for k, v in data.items()))
    finally:
        tmp.close()
    writer.close()
    # rename() refuses to overwrite on some of our older targets
    if vfs.exists(log_path):
        vfs.unlink(log_path)
    vfs.rename(tmp_path, log_path)
    return LogWriter(vfs, directory)
