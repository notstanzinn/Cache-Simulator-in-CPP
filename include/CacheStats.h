#pragma once
#include <cstdint>
#include <string>
#include <format>
#include <iostream>
#include <iomanip>

struct CacheStats {
    uint64_t reads        = 0;
    uint64_t writes       = 0;
    uint64_t readHits     = 0;
    uint64_t readMisses   = 0;
    uint64_t writeHits    = 0;
    uint64_t writeMisses  = 0;
    uint64_t evictions    = 0;
    uint64_t dirtyEvictions = 0;  // write-back dirty line evictions

    uint64_t totalAccesses() const { return reads + writes; }
    uint64_t totalHits()     const { return readHits + writeHits; }
    uint64_t totalMisses()   const { return readMisses + writeMisses; }

    double hitRate()  const {
        return totalAccesses() ? (100.0 * totalHits() / totalAccesses()) : 0.0;
    }
    double missRate() const { return 100.0 - hitRate(); }

    void reset() { *this = CacheStats{}; }

    void print() const {
        std::cout << "\n";
        std::cout << std::string(52, '=') << "\n";
        std::cout << "           CACHE PERFORMANCE STATISTICS\n";
        std::cout << std::string(52, '=') << "\n";
        std::cout << std::format("  Total Accesses   : {:>10}\n", totalAccesses());
        std::cout << std::format("  Total Reads      : {:>10}\n", reads);
        std::cout << std::format("  Total Writes     : {:>10}\n", writes);
        std::cout << std::string(52, '-') << "\n";
        std::cout << std::format("  Read  Hits       : {:>10}\n", readHits);
        std::cout << std::format("  Read  Misses     : {:>10}\n", readMisses);
        std::cout << std::format("  Write Hits       : {:>10}\n", writeHits);
        std::cout << std::format("  Write Misses     : {:>10}\n", writeMisses);
        std::cout << std::string(52, '-') << "\n";
        std::cout << std::format("  Total Hits       : {:>10}  ({:.2f}%)\n", totalHits(),  hitRate());
        std::cout << std::format("  Total Misses     : {:>10}  ({:.2f}%)\n", totalMisses(), missRate());
        std::cout << std::string(52, '-') << "\n";
        std::cout << std::format("  Evictions        : {:>10}\n", evictions);
        std::cout << std::format("  Dirty Evictions  : {:>10}\n", dirtyEvictions);
        std::cout << std::string(52, '=') << "\n";
    }
};
