# fp

A small C++20 asset packer for games. It packs a folder of assets into a single
binary file, and loads that file back so a game can look assets up by name.

- **Library** — `FilePack::fp` (static, header `fp.h`)
- **Executable** — `fp` (pack a folder, or test a pack)
- **Tests** — Catch2 suite under `tests/`

## Requirements

- CMake 3.21+
- A C++20 compiler (MSVC 2022 or clang/GCC with C++20)
- `cxxopts` (vendored in `third_party/cxxopts`, git submodule)

## Build

```
cmake -S . -B build
cmake --build build --config Release
```

The executable lands in `build/Release/fp.exe` (Windows) or `build/bin/fp`.

### Options

| Option          | Default (top level) | What it does                    |
|-----------------|---------------------|---------------------------------|
| `FP_BUILD_APP`  | `ON`                | Build the `fp` executable       |
| `FP_ENABLE_LOG` | `OFF`               | Verbose debug logs in `fp`      |
| `FP_BUILD_TESTS`| `ON`                | Build the Catch2 test suite     |

## Usage

```
fp --input <folder> --output <pack>     # pack a folder into a file
fp --test --input <pack> --asset <name> # dump an asset from a pack as hex
```

`--quiet` silences the per-file logging. `--help` prints the full option list.

## Library API

```cpp
#include "fp.h"

// Pack a folder into a file
fp::write_pack("assets/", "assets.pack");

// Open a pack and read assets out
fp::pack p("assets.pack");
auto entry = p.get_fp("player/sprite.png");   // by name (hashed)
if (entry) {
    const char* data = static_cast<const char*>(entry->cached);
    // entry->size bytes of data
}

// Release a cached asset
p.free_fp(fp::Fnv1a32("player/sprite.png"));
```

### Key types

- `fp::pack` — an opened pack file. Holds `file_packs`, a map from hash to
  entry, plus `start_offset` where the data section begins.
- `fp::file_pack` — one asset: `hash`, `size`, `offset`, `file_name`, and a
  `cached` pointer to the loaded bytes.
- `fp::Fnv1a32(name)` — the hash used as the lookup key.

### Lookup

`get_fp` takes either a name (hashed internally) or a raw hash. It returns the
entry, loading its bytes on first access and caching them. An unknown hash
returns `nullptr`. `free_fp` releases the cached buffer for one entry.

## Pack file format

The file has no magic number or version field yet — it starts straight with the
file count. Layout:

```
u32  count                 number of entries
per entry:
  u32  hash                FNV-1a of the file name
  u32  size                file size in bytes
  u32  offset              byte offset into the data section
  u32  name_length         length of the file name
  char name[name_length]   the file name (relative path, '\' on Windows)
data section:
  file bytes, concatenated in the order the entries appear
```

The data section starts right after the last header entry. An entry's bytes live
at `start_offset + offset`.

## Tests

```
cmake -S . -B build-tests -DFP_BUILD_TESTS=ON
cmake --build build-tests --config Debug --target fp_tests
build-tests\Debug\fp_tests.exe
```

Three suites (see `tests/README.md`):

- `test_roundtrip.cpp` — write a folder, read it back, compare bytes.
- `test_cache.cpp` — `get_fp` / `free_fp` behavior.
- `test_format.cpp` — raw byte layout and corruption cases.

## Notes and known limits

- **No magic/version header.** The format is unvalidated; a wrong file is only
  caught by the count/entry reads failing. A magic + version field is the first
  planned addition.
- **`free_fp` nulls the pointer** but the entry stays in the map, so the next
  `get_fp` re-reads from disk.
- **Hash collisions are silent.** Two file names with the same FNV-1a hash
  collapse into one map slot; `emplace` keeps the first and drops the second.
- **Sizes are `uint32_t`.** Assets larger than 4 GiB overflow.
- **Names use `\` separators** on Windows (lexically-relative paths).