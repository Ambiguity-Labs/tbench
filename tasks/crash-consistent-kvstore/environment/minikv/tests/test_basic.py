"""Basic functional tests: python3 -m tests.test_basic (from /app/minikv)."""
import shutil
import tempfile

from minikv import KV, OSVFS


def main():
    d = tempfile.mkdtemp()
    try:
        kv = KV(OSVFS(), d)
        kv.put(b"a", b"1")
        kv.put(b"b", b"2")
        kv.put(b"a", b"3")
        kv.delete(b"b")
        assert kv.get(b"a") == b"3" and kv.get(b"b") is None
        kv.close()

        kv = KV(OSVFS(), d)
        assert sorted(kv.keys()) == [b"a"]
        for i in range(100):
            kv.put(b"k%d" % i, bytes([i]) * i)
        kv.compact()
        kv.put(b"after", b"compaction")
        kv.close()

        kv = KV(OSVFS(), d)
        assert len(kv.keys()) == 102
        assert kv.get(b"k50") == bytes([50]) * 50
        assert kv.get(b"after") == b"compaction"
        kv.close()
        print("ok")
    finally:
        shutil.rmtree(d)


if __name__ == "__main__":
    main()
