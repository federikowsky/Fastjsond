# fastjsond Benchmarks

Comprehensive benchmark suite comparing:

- **std.json** - D standard library JSON parser
- **fastjsond.std** - fastjsond compatibility layer (drop-in std.json replacement)
- **fastjsond native** - Zero-copy, maximum performance API

## Running Benchmarks

```bash
cd benchmarks
make run             # Basic tests + edge cases
make run-heavy       # + MB payload tests (1MB to 100MB)
make run-extreme     # + GB payload tests (500MB to 5GB)
make run-errors      # Error handling benchmarks
make run-all         # Everything
```

Or use the benchmark binary directly:
```bash
../build/benchmark              # Basic tests
../build/benchmark --heavy      # + Heavy tests
../build/benchmark --extreme    # + Extreme tests  
../build/benchmark --errors     # + Error tests
../build/benchmark --all        # All tests
```

## Benchmark Categories

### Basic Tests
| Test | Payload | Description |
|------|---------|-------------|
| Tiny JSON | 2 B | Minimal `{}` |
| Simple JSON | 45 B | Small object with few fields |
| Medium JSON | 200 B | Nested object |
| Complex JSON | 331 B | API response with arrays |
| Very Complex | 3.6 KB | E-commerce order payload |

### Edge Cases
- Empty structures, Unicode-heavy, Escape-heavy
- Whitespace-heavy, Number edge cases
- Long strings (1KB), Deep nesting (30 levels)
- Wide objects (200 fields), Sparse arrays

### Iteration Patterns
- Array iteration, Object iteration
- Random access, Sequential access, Mixed access

### Realistic Payloads
- Twitter-like, GitHub-like, E-commerce order
- GeoJSON, Log entries, Config files

### Stress Tests
- 1K records, 10K records
- Large arrays (10K, 50K numbers)

### Heavy Tests (MB Payloads)
- 1 MB, 5 MB, 10 MB, 50 MB, 100 MB

### Extreme Tests (GB Payloads)
- 500 MB, 1 GB, 2 GB, 5 GB

### Error Handling Tests
- Invalid syntax, Truncated JSON
- Unterminated strings, Invalid numbers
- Trailing content, Control characters
- Invalid escapes, Invalid Unicode

## Results

### Basic Tests (MacBook Pro M4)

| Benchmark | std.json | fastjsond.std | fastjsond native | Speedup |
|-----------|----------|---------------|------------------|---------|
| Simple (45B) | 114 MB/s | 144 MB/s | 682 MB/s | 6.0x |
| Medium (200B) | 133 MB/s | 203 MB/s | 1,955 MB/s | 14.6x |
| Complex (331B) | 135 MB/s | 201 MB/s | 2,036 MB/s | 15.1x |
| Very Complex (3.6KB) | 222 MB/s | 477 MB/s | 4,006 MB/s | 18.1x |

### Heavy Tests (MB Payloads)

| Payload | std.json | fastjsond.std | fastjsond native | Speedup |
|---------|----------|---------------|------------------|---------|
| 1 MB | 8.45 ms (118 MB/s) | 5.03 ms (199 MB/s) | 0.59 ms (1,694 MB/s) | **14.3x** |
| 5 MB | 45.82 ms (109 MB/s) | 27.50 ms (182 MB/s) | 3.07 ms (1,630 MB/s) | **14.9x** |
| 10 MB | 82.22 ms (122 MB/s) | 53.15 ms (188 MB/s) | 6.83 ms (1,463 MB/s) | **12.0x** |
| 50 MB | 458.06 ms (109 MB/s) | 277.29 ms (180 MB/s) | 37.32 ms (1,340 MB/s) | **12.3x** |
| 100 MB | 818.66 ms (122 MB/s) | 664.31 ms (151 MB/s) | 126.49 ms (791 MB/s) | **6.5x** |

### Extreme Tests (GB Payloads)

| Payload | std.json | fastjsond native | Speedup |
|---------|----------|------------------|---------|
| 500 MB | 9.0 sec (56 MB/s) | 1.05 sec (476 MB/s) | **8.6x** |
| 1 GB | ~18 sec | ~2 sec | ~9x |

### Error Handling Performance

fastjsond detects errors **93-210x faster** than std.json:

| Error Type | std.json | fastjsond native | Speedup |
|------------|----------|------------------|---------|
| Invalid JSON Syntax | 0.75 ms | 0.008 ms | **93x** |
| Truncated JSON | 0.72 ms | 0.005 ms | **144x** |
| Unterminated Strings | 0.80 ms | 0.005 ms | **160x** |
| Invalid Escapes | 0.86 ms | 0.004 ms | **210x** |
| Invalid Numbers | 0.76 ms | 0.005 ms | **152x** |

Note: std.json doesn't detect trailing content errors (false positives).

## Why fastjsond is Faster

1. **SIMD Parsing** - simdjson processes 64 bytes at a time using AVX2/NEON
2. **Zero-Copy Strings** - Native API returns slices into original buffer
3. **Reusable Parser** - Internal buffers are reused across parses
4. **Lazy Parsing** - Values are decoded on-demand
5. **Cache-Friendly** - Memory layout optimized for CPU caches

## Notes

- First run may include JIT compilation overhead
- Results vary based on CPU architecture (AVX2, ARM NEON)
- Memory pressure affects large payload tests
- GB tests require 16GB+ RAM
- `fastjsond.std` copies data for std.json compatibility

## DOM lifetime cost, 13 December 2026

[Exact driver](evidence/2026-12-13/dom_cost.cpp), [final A/A–A/B rows](evidence/2026-12-13/accepted-control.csv), [design experiment](evidence/2026-12-13/design-controls.csv). A1/A2 are two runs of `23a51d692103a0b77cba153afa2994df0c14f4d3`; B is `a07a5e3ad55e90ca8574552706b4c3d41b27a785`. Each pair parses two ordinary objects, reads both integer members and checks them. The overlap case retains both documents. All old overlap pairs were incorrect: their times are ineligible.

From each revision (use the same dated driver for both):

```sh
make -j2 build/api.o build/simdjson.o CXX=c++
c++ -O2 -std=c++17 -DNDEBUG -march=native -Isource/fastjsond/c \
  /path/to/dom_cost.cpp build/api.o build/simdjson.o -o dom-cost
taskset -c 5 ./dom-cost sequential 0 30000
taskset -c 5 ./dom-cost overlap 4096 30000
```

Cross both lifetime modes with 0 and 4,096 padding characters **inside** the JSON string. Each fresh process warms 1,000 pairs, then measures 30,000 pairs; divide elapsed ns by 60,000 for ns/document including lookup and release. Rotate A1/B/A2 for five blocks. Compile separately with `-DCOUNT_NEW` to count requested C++ new/new[] calls and bytes; those timings have no performance standing. These counters do not cover the whole native allocator or D-GC. Linux x86-64 container, AMD EPYC 9V74, GCC 14.2; CPU quota/hypervisor placement unavailable. Absolute timings are indicative.

The design experiment held the entire parser (`engine`), allocated a fresh DOM per parse (`fresh`), or retained only the DOM tape (`tape`). Compared with allocating every DOM, retaining the tape removed two counted C++ allocations per warm sequential parse. Live-overlap costs include new DOM storage; they depend on payload and lifetime.

## Retained DOM values, 20 December 2026

A child view remains meaningful until its document dies. To test cost independently of that new guarantee, [the driver](evidence/2026-12-20/value_cost.d) checks five operations where the old and new implementations both give correct answers: root type, two member lookups, an indexed read, a complete eight-value iteration, and a warm parse/read/release. It excludes JSON generation, setup, warm-up, logging and network. The parse case includes the native document wrapper. Never compare the time of an incorrect retained read with the time of a correct one.

Build both worktrees with the same LDC, C++ compiler, flags and [driver](evidence/2026-12-20/value_cost.d). From the shared parent directory, set SRC to each checkout in turn and DRV to the absolute path of this revision's `benchmarks/evidence/2026-12-20` directory:

```sh
make -C "$SRC" -j2 CXX=c++ lib
c++ -O2 -std=c++17 -c "$DRV/count_new.cpp" -o count_new.o
ldc2 -O2 -release -enable-inlining -I"$SRC/source" "$DRV/value_cost.d"   "$SRC/build/libfastjsond.a" -L-lstdc++ -of="$SRC/cost"
ldc2 -O2 -release -enable-inlining -d-version=CountNew -I"$SRC/source" "$DRV/value_cost.d"   "$SRC/build/libfastjsond.a" count_new.o -L-lstdc++ -L--wrap=_Znwm -L--wrap=_Znam -of="$SRC/count"
```

From the shared parent directory, `python3 "$DRV/compare.py" base/cost candidate/cost base/count candidate/count 5` rotates three fresh processes (A1/B/A2, A1 and A2 the same binary) across nine timing blocks and three separate allocation blocks, pinned to logical CPU 5. Warm-up 10,000 calls per case; measured loop counts, errors and checksums are in [all selected rows](evidence/2026-12-20/words.csv). D-GC enabled, collection before each timed section, thread allocation counter and process collection delta; GNU ld wraps ordinary linked C++ new/new[] on x86-64, not malloc/aligned allocations or full process memory. Count-build timings do not estimate performance.

Linux x86-64, GCC 14.2, LDC 1.42.0, Makefile native ISA flags, one client thread, no socket. Baseline `edc162ae372a2e9b78a0ce64e585520cd23d4cb4` has the same bridge as Aurora's earlier pin `a07a5e3ad55e90ca8574552706b4c3d41b27a785`. Also retain [the first correct but slower variant](evidence/2026-12-20/bulk.csv): to reconstruct it, replace the word loop in `pack` with `std::memcpy(&value, &elem, sizeof(value));`. On this compiler that emits a store to the stack followed by a wide reload in the lookup result. No end-to-end throughput inference follows.
