"""File-system abstraction used by minikv.

minikv never touches the operating system directly; every file operation goes
through a VFS object. Production uses OSVFS below. Tests substitute their own
implementations, including ones that simulate power loss.

Interface
---------
VFS.open(path, mode) -> File      mode is one of "rb", "r+b", "wb", "ab".
                                   "wb" creates the file or truncates it to 0,
                                   "ab" creates it if needed and every write
                                   goes to the end, "rb"/"r+b" require it to
                                   exist. Reads/writes start at offset 0
                                   ("ab": writes always append).
VFS.exists(path) -> bool
VFS.size(path) -> int
VFS.listdir(directory) -> list[str]   names only, any order
VFS.rename(src, dst)               atomically replaces dst if it exists
VFS.unlink(path)
VFS.fsync_dir(directory)

File.read(n=-1) -> bytes          from the current offset
File.write(data)                  at the current offset (or the end for "ab")
File.seek(offset)                 absolute
File.tell() -> int
File.truncate(size)               does not move the offset
File.fsync()
File.close()

Paths are POSIX strings. The store's directory already exists and is durable.

Durability model
----------------
This is everything code may rely on when the machine loses power. It is what
POSIX promises and what our filesystems are qualified against; anything else
that happens to be true on a particular filesystem must not be relied on.

* A crash discards every open file and everything that was not yet durable.
* Changes to a directory's entries (creating a file, rename, unlink) are each
  atomic and take effect in the order they were made. After a crash, the
  directory reflects some prefix of the changes made since the last
  fsync_dir() of that directory. fsync_dir() makes all earlier changes to the
  directory's entries durable.
* Changes to a file's contents (writes, truncate, and the truncation done by
  opening with "wb") take effect in the order they were made. After a crash,
  the file reflects some prefix of the changes made since its last fsync().
  The last change in that prefix, if it is a write, may be only partly there:
  some prefix of its bytes is present, and the rest of the range it covered
  is either missing or reads back as zero bytes. File.fsync() makes all
  earlier changes to that file's contents durable.
* Directory entries and file contents become durable independently.
  fsync() does not make a new file's name durable, and a name that survives a
  crash may refer to a file whose recent changes were lost.
"""
from __future__ import annotations

import os


class OSFile:
    def __init__(self, fd: int, append: bool):
        self._fd = fd
        self._append = append

    def read(self, n: int = -1) -> bytes:
        if n < 0:
            chunks = []
            while True:
                b = os.read(self._fd, 1 << 20)
                if not b:
                    return b"".join(chunks)
                chunks.append(b)
        return os.read(self._fd, n)

    def write(self, data: bytes) -> None:
        view = memoryview(data)
        while view:
            n = os.write(self._fd, view)
            view = view[n:]

    def seek(self, offset: int) -> None:
        os.lseek(self._fd, offset, os.SEEK_SET)

    def tell(self) -> int:
        return os.lseek(self._fd, 0, os.SEEK_CUR)

    def truncate(self, size: int) -> None:
        os.ftruncate(self._fd, size)

    def fsync(self) -> None:
        os.fsync(self._fd)

    def close(self) -> None:
        if self._fd >= 0:
            os.close(self._fd)
            self._fd = -1


class OSVFS:
    _MODES = {
        "rb": os.O_RDONLY,
        "r+b": os.O_RDWR,
        "wb": os.O_RDWR | os.O_CREAT | os.O_TRUNC,
        "ab": os.O_WRONLY | os.O_CREAT | os.O_APPEND,
    }

    def open(self, path: str, mode: str) -> OSFile:
        if mode not in self._MODES:
            raise ValueError(f"unsupported mode {mode!r}")
        return OSFile(os.open(path, self._MODES[mode], 0o644), mode == "ab")

    def exists(self, path: str) -> bool:
        return os.path.exists(path)

    def size(self, path: str) -> int:
        return os.stat(path).st_size

    def listdir(self, directory: str) -> list[str]:
        return os.listdir(directory)

    def rename(self, src: str, dst: str) -> None:
        os.replace(src, dst)

    def unlink(self, path: str) -> None:
        os.unlink(path)

    def fsync_dir(self, directory: str) -> None:
        fd = os.open(directory, os.O_RDONLY | os.O_DIRECTORY)
        try:
            os.fsync(fd)
        finally:
            os.close(fd)
