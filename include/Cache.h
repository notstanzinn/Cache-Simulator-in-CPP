#pragma once
#include "CacheConfig.h"
#include "CacheStats.h"
#include "MainMemory.h"
#include "ReplacementPolicy.h"

#include <vector>
#include <memory>
#include <cstdint>
#include <cstring>
#include <functional>

struct CacheLine {
    uint32_t             tag      = 0;
    std::vector<uint8_t> data;
    bool                 valid    = false;
    bool                 dirty    = false;   // for write-back

    CacheLine() = default;
    explicit CacheLine(uint32_t lineSize) : data(lineSize, 0) {}
};

class CacheSet {
public:
    CacheSet(const CacheConfig& cfg, IReplacementPolicy* policy);

    // Returns index of the way if hit, -1 on miss
    int find(uint32_t tag) const;

    // Allocate a line (may evict). Returns the way index.
    // If evicting a dirty line, writes back via writeback callback.
    uint8_t allocate(uint32_t tag, const uint8_t* srcData,
                     CacheStats& stats,
                     std::function<void(uint32_t, const uint8_t*)> writeback,
                     uint32_t lineBaseAddr);

    CacheLine&       line(uint8_t way)       { return lines[way]; }
    const CacheLine& line(uint8_t way) const { return lines[way]; }

    void onAccess(uint8_t way) { policy->onAccess(way); }

private:
    const CacheConfig&       cfg;
    IReplacementPolicy*      policy;
    std::vector<CacheLine>   lines;
};

class Cache {
public:
    Cache(const CacheConfig& config, MainMemory* memory);

    uint32_t read (uint32_t address);
    void     write(uint32_t address, uint32_t value);

    // Flush all dirty lines back to memory (write-back policy)
    void flush();

    const CacheStats& stats() const { return _stats; }
    void  resetStats()              { _stats.reset(); }

    void printConfig() const;

private:
    CacheConfig                              cfg;
    MainMemory*                              mem;
    std::vector<CacheSet>                   sets;
    std::vector<std::unique_ptr<IReplacementPolicy>> policies;
    CacheStats                               _stats;

    struct AddrParts {
        uint32_t tag;
        uint32_t index;
        uint32_t offset;
        uint32_t lineBase;

        AddrParts(uint32_t addr, const CacheConfig& c) {
            offset   = addr & ((1u << c.offsetBits) - 1);
            index    = (addr >> c.offsetBits) & ((1u << c.indexBits) - 1);
            tag      = addr >> (c.offsetBits + c.indexBits);
            lineBase = addr & ~((1u << c.offsetBits) - 1);
        }
    };

    std::unique_ptr<IReplacementPolicy> makePolicy() const;
};
