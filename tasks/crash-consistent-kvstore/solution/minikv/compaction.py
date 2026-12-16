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
        tmp.fsync()  # contents durable before the file can take the log's name
    finally:
        tmp.close()
    writer.close()
    # rename atomically replaces the old log; unlinking first would leave a
    # window with no log at all
    vfs.rename(tmp_path, log_path)
    vfs.fsync_dir(directory)  # later appends go to the new log: its name must stick
    return LogWriter(vfs, directory)
