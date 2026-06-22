# Cache Simulator

A configurable, trace-driven **set-associative cache simulator** written in modern C++ (C++20). It accurately models CPU cache behaviour — including multiple replacement policies, write policies, dirty-line tracking, and eviction statistics.

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Project Structure](#project-structure)
- [How It Works](#how-it-works)
- [Configuration](#configuration)
- [Trace File Format](#trace-file-format)
- [Building & Running](#building--running)
- [Sample Output](#sample-output)
- [Concepts Covered](#concepts-covered)

---

## Overview

This simulator sits between a **trace player** (TraceRunner) and a **simulated main memory** (MainMemory), intercepting every memory read and write — exactly how a real CPU cache works. You give it a trace file (a list of memory accesses), configure the cache geometry and policies, and it tells you the hit rate, miss rate, eviction count, and more.

```
TraceRunner  →  Cache  →  MainMemory (4 MB)
  (plays        (checks    (backing store,
  trace)         hit/miss)  accessed on miss)
```

---

## Features

- **4 replacement policies** — LRU, LFU, FIFO, Random
- **2 write policies** — Write-Back (with write-allocate), Write-Through (no write-allocate)
- Configurable **cache size**, **line size**, and **associativity**
- **Trace-driven simulation** — replay any sequence of hex memory reads/writes
- **Policy comparison engine** — benchmarks all 4 algorithms on the same trace in one run
- Tracks **8 performance metrics** per run: reads, writes, read hits/misses, write hits/misses, evictions, dirty evictions
- **Memory dump** utility for inspecting simulated RAM

---

## Project Structure

```
cpp cache/
├── include/
│   ├── CacheConfig.h        # Cache geometry + address bit math
│   ├── CacheStats.h         # Performance metrics (hits, misses, rates)
│   ├── Cache.h              # CacheLine, CacheSet, Cache classes
│   ├── MainMemory.h         # 4 MB simulated main memory
│   ├── ReplacementPolicy.h  # IReplacementPolicy + LRU, LFU, FIFO, Random
│   └── TraceRunner.h        # Trace loader and simulation runner
│
└── src/
    ├── Cache.cpp            # Cache read/write/flush logic
    ├── MainMemory.cpp       # Byte-level read/write + hex dump
    ├── TraceRunner.cpp      # Trace parsing + policy comparison
    ├── main.cpp             # Entry point
    └── trace.txt            # Sample memory access trace
```

---

## How It Works

### 1. Address Decomposition

Every 32-bit address is automatically split into three fields based on the cache config:

```
 31                    tagBits         indexBits    offsetBits  0
 ┌──────────────────────────┬──────────────────┬───────────────┐
 │           Tag            │    Set Index     │  Block Offset │
 └──────────────────────────┴──────────────────┴───────────────┘
```

- **Offset** — which byte within the cache line
- **Index** — which set to look in
- **Tag** — which block of memory is stored in that set

With the default config (16 KB cache, 64-byte lines, 4-way):
```
offsetBits = log2(64)  = 6
indexBits  = log2(64)  = 6   (64 sets)
tagBits    = 32 - 6 - 6 = 20
```

### 2. Cache Lookup (Hit vs Miss)

On every access, the cache checks the target set for a line where **both**:
- `valid == true` (the slot is loaded)
- `tag == address tag` (it's the right block)

**Hit** → serve data directly from cache, update the replacement policy.  
**Miss** → fetch the full cache line from MainMemory, load it into the set (evicting if necessary).

### 3. Replacement Policies

| Policy | Strategy | Implementation |
|--------|----------|----------------|
| **LRU** | Evict the least recently *used* line | Doubly-linked list + hashmap, O(1) |
| **LFU** | Evict the least *frequently* used line (recency breaks ties) | Frequency + timestamp counters |
| **FIFO** | Evict the *oldest inserted* line | Insertion-order timestamps |
| **Random** | Evict a *random* way | Seeded RNG (seed=42 for reproducibility) |

### 4. Write Policies

| | Write-Back | Write-Through |
|---|---|---|
| **Hit** | Update cache, mark line dirty | Update cache AND MainMemory immediately |
| **Miss** | Fetch line → modify → cache as dirty (write-allocate) | Write straight to MainMemory, skip cache |

On simulation end, `flush()` writes all dirty lines back to MainMemory.

---

## Configuration

Edit `main.cpp` to change the cache parameters:

```cpp
// Default configuration
CacheConfig cfg;   // 16 KB, 64-byte lines, 4-way, LRU, Write-Back

// Custom configuration
CacheConfig cfg(
    32 * 1024,                    // cache size: 32 KB
    64,                           // line size:  64 bytes
    8,                            // ways:       8-way associative
    ReplacementPolicy::LFU,       // replacement policy
    WritePolicy::WRITE_THROUGH    // write policy
);
```

| Parameter | Default | Range |
|-----------|---------|-------|
| `cacheSize` | 16 KB | 1 KB – 256 KB |
| `lineSize` | 64 bytes | 16 – 256 bytes (power of 2) |
| `ways` | 4 | 1 (direct-mapped) to 16 |
| `replacementPolicy` | LRU | LRU, LFU, FIFO, Random |
| `writePolicy` | Write-Back | Write-Back, Write-Through |

---

## Trace File Format

One memory operation per line. Addresses and values are **hexadecimal**.

```
# Lines starting with # are comments and are ignored
# Blank lines are also ignored

R 0x00000010          # Read from address 0x10
W 0x00000020 0xDEADBEEF  # Write value 0xDEADBEEF to address 0x20
R 0x00001000
W 0x00002000 0xCAFEBABE
```

Place your trace file in the same directory as the executable (or update the path in `main.cpp`).

---

## Building & Running

### Prerequisites

- C++20 compatible compiler: **GCC 13+**, **MSVC 2022+**, or **Clang 16+**
- `std::format` support is required

### Compile

```bash
# GCC / MinGW
g++ -std=c++20 -O2 -I include \
    src/Cache.cpp src/MainMemory.cpp src/TraceRunner.cpp src/main.cpp \
    -o cache_sim
```

```bash
# MSVC (Developer Command Prompt)
cl /std:c++20 /O2 /I include src\Cache.cpp src\MainMemory.cpp src\TraceRunner.cpp src\main.cpp /Fe:cache_sim.exe
```

### Run

```bash
# Run from the src/ directory so trace.txt is found
cd src
./cache_sim        # Linux / macOS
cache_sim.exe      # Windows
```

> A pre-compiled `cache_sim.exe` is already included in `src/`.

---

## Sample Output

```
====================================================
              CACHE CONFIGURATION
====================================================
  Cache Size        : 16 KB
  Line Size         : 64 bytes
  Associativity     : 4-way
  Sets              : 64
  Replacement       : LRU
  Write Policy      : Write-Back
  Address bits      : 20 tag | 6 index | 6 offset
====================================================

[     0] R 0x00000010 -> 0x0
[     1] W 0x00000020 = 0xdeadbeef
[     2] R 0x00000070 -> 0x0
...

====================================================
           CACHE PERFORMANCE STATISTICS
====================================================
  Total Accesses   :         20
  Total Reads      :         13
  Total Writes     :          7
  ----------------------------------------------------
  Read  Hits       :          6
  Read  Misses     :          7
  Write Hits       :          3
  Write Misses     :          4
  ----------------------------------------------------
  Total Hits       :          9  (45.00%)
  Total Misses     :         11  (55.00%)
  ----------------------------------------------------
  Evictions        :          0
  Dirty Evictions  :          0
====================================================

========================================================================
            REPLACEMENT POLICY COMPARISON
========================================================================
  Policy          Accesses         Hits       Misses     Hit Rate
  ------------------------------------------------------------------------
  LRU                   20            9           11       45.00%
  LFU                   20            9           11       45.00%
  FIFO                  20            9           11       45.00%
  Random                20            9           11       45.00%
========================================================================
  Best policy for this trace: LRU (45.00% hit rate)
========================================================================
```

---

## Concepts Covered

| Concept | How It's Implemented |
|---------|----------------------|
| Set-associative mapping | N-way sets; address split into tag / index / offset |
| Cache line loading | Full `lineSize`-byte block fetched from MainMemory on miss |
| LRU eviction | Doubly-linked list + iterator map for O(1) move-to-front |
| LFU eviction | Per-way frequency counters; recency breaks ties |
| FIFO eviction | Insertion timestamps; accesses have no effect |
| Write-Back | Dirty bit per line; writeback only on eviction |
| Write-Through | Immediate MainMemory update on every write hit |
| Write-Allocate | Cache-line fill on write miss (Write-Back mode) |
| No-Write-Allocate | Bypass cache on write miss (Write-Through mode) |
| Spatial locality | Entire cache line loaded on miss (not just the requested byte) |

---

Made by notstanzinn
