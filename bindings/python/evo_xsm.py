# EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
# SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
"""EVO-XSM ABI v1. Python 3.10+ x64, no external packages."""
import ctypes as c
import json
from pathlib import Path


class Reader:
    """One consumer, one reader. Use a context manager. Reads live data by default."""
    def __init__(self, dll=None, *, live=True, log_path=None):
        path = Path(dll) if dll else Path(__file__).resolve().parents[2] / "bin/EVO-XSM.dll"
        d = self._dll = c.CDLL(str(path.resolve(strict=True)))
        pointer, size = c.c_void_p, c.c_size_t
        def bind(name, result, *args):
            func = getattr(d, "xsm_" + name)
            func.argtypes = args
            func.restype = result
        bind("abi_version", c.c_uint32)
        if d.xsm_abi_version() != 1:
            raise RuntimeError("Unsupported EVO-XSM ABI")
        bind("create", pointer, c.c_int, c.c_char_p)
        bind("destroy", None, pointer)
        bind("last_error", c.c_char_p, pointer)
        bind("reset", c.c_int, pointer)
        bind("poll", c.c_int, pointer)
        bind("feed_log", c.c_int, pointer, pointer, size)
        if hasattr(d, "xsm_feed_season"):
            bind("feed_season", c.c_int, pointer, pointer, size)
            bind("feed_results", c.c_int, pointer, pointer, size)
        bind("feed_memory", c.c_int, pointer, c.c_uint64, pointer, size, pointer, size, pointer, size)
        bind("snapshot_json", c.c_int, pointer, pointer, size, c.POINTER(size))
        path = None if log_path is None else str(log_path).encode("utf8")
        self._h = d.xsm_create(int(live), path)
        if not self._h:
            raise ValueError("Cannot create reader. Only live readers accept log_path.")

    def _check(self, code):
        if code < 0:
            raise RuntimeError(self._dll.xsm_last_error(self._h).decode("utf8"))
        return code

    def close(self):
        if self._h:
            self._dll.xsm_destroy(self._h)
            self._h = None

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def reset(self):
        self._check(self._dll.xsm_reset(self._h))

    def poll(self):
        """Live only. False means waiting for active telemetry."""
        return self._check(self._dll.xsm_poll(self._h)) == 0

    def feed_log(self, data):
        block = bytes(data)
        self._check(self._dll.xsm_feed_log(self._h, block, len(block)))

    def feed_season(self, data):
        block = bytes(data)
        self._check(self._dll.xsm_feed_season(self._h, block, len(block)))

    def feed_results(self, data):
        block = bytes(data)
        self._check(self._dll.xsm_feed_results(self._h, block, len(block)))

    def feed_memory(self, time_ms, graphics, physics=None, metadata=None):
        args = []
        for block in (graphics, physics, metadata):
            raw = None if block is None else bytes(block)
            args.extend((raw, len(raw) if raw is not None else 0))
        self._check(self._dll.xsm_feed_memory(self._h, time_ms, *args))

    def snapshot(self):
        size = c.c_size_t()
        call = self._dll.xsm_snapshot_json
        if self._check(call(self._h, None, 0, c.byref(size))) != 2:
            raise RuntimeError("Unexpected size response")
        data = c.create_string_buffer(size.value)
        if self._check(call(self._h, data, len(data), c.byref(size))) != 0:
            raise RuntimeError("Snapshot changed while copying")
        return json.loads(data.value)
