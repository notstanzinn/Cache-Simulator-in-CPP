#pragma once
#include "Cache.h"
#include "CacheStats.h"
#include <string>
#include <vector>

// Trace file format (one operation per line):
//   R 0x1A2B3C4D       <- read from address
//   W 0x1A2B3C4D 0xFF  <- write value to address
//   # comment line

struct TraceEntry {
    bool     isWrite;
    uint32_t address;
    uint32_t value;   // only relevant for writes
};

class TraceRunner {
public:
    // Load a trace file; throws on file-not-found
    static std::vector<TraceEntry> loadTrace(const std::string& filepath);

    // Run all entries through the given cache, return stats
    static CacheStats run(Cache& cache, const std::vector<TraceEntry>& trace, bool verbose = false);

    // Compare two policies on the same trace and print a side-by-side report
    static void compare(
        const std::string& traceFile,
        const CacheConfig& baseConfig,
        MainMemory& mem
    );
};
