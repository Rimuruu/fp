# Tests

Catch2 test suite for `fp`. Wired into `CMakeLists.txt` behind `FP_BUILD_TESTS`
(default: on when this is the top-level project).

```
cmake -S . -B build-tests -DFP_BUILD_TESTS=ON
cmake --build build-tests --config Debug --target fp_tests
build-tests\Debug\fp_tests.exe
```

## Files

- `tests/helpers.hpp` — scratch folders under the system temp dir, byte/file
  readers and writers, `find_by_name` (the pack stores lexically-relative
  names, so lookups go by stored name instead of re-hashing), `contents_of`.
- `tests/test_roundtrip.cpp` — write a folder, read it back, compare bytes:
  flat folder, size edges (0 / 1 / 1 MiB), subdirectories, empty folder, 300 files.
- `tests/test_cache.cpp` — `get_fp` cache hit, unknown hash, `free_fp` on an
  unknown hash, and what `free_fp` leaves behind.
- `tests/test_format.cpp` — raw byte layout of the pack file (count, per-entry
  hash/size/offset/name-length/name, data placement) plus corruption cases:
  truncated entry, inflated count, non-pack file, empty file, and an FNV-1a
  hash collision (two paths, one map slot).

## Notes

- `write_pack` stores names with `\` separators on Windows; the subdirectory
  test builds its expected names with `fs::path::preferred_separator`.
- The collision test does a birthday search over `f<i>.bin` names at runtime;
  it takes a moment but needs no precomputed table.
- `tests/coll_check.py` is a scratch script used to check whether
  `file_<i>.dat` names collide under FNV-1a (they do not, up to 300).