#pragma once
#include <cstdint>
#include <string>

enum class ReplacementPolicy {
    LRU,
    LFU,
    FIFO,
    RANDOM
};

enum class WritePolicy {
    WRITE_THROUGH,
    WRITE_BACK
};

struct CacheConfig {
    uint32_t cacheSize     = 16 * 1024;  // 16KB default
    uint32_t lineSize      = 64;         // 64 bytes per line
    uint32_t ways          = 4;          // 4-way set associative
    ReplacementPolicy replacementPolicy = ReplacementPolicy::LRU;
    WritePolicy writePolicy             = WritePolicy::WRITE_BACK;

    // Derived (computed in constructor)
    uint32_t numSets       = 0;
    uint8_t  offsetBits    = 0;
    uint8_t  indexBits     = 0;
    uint8_t  tagBits       = 0;

    CacheConfig() { compute(); }

    CacheConfig(uint32_t size, uint32_t line, uint32_t w,
                ReplacementPolicy rp = ReplacementPolicy::LRU,
                WritePolicy wp       = WritePolicy::WRITE_BACK)
        : cacheSize(size), lineSize(line), ways(w),
          replacementPolicy(rp), writePolicy(wp)
    { compute(); }

    std::string replacementPolicyStr() const {
        switch (replacementPolicy) {
            case ReplacementPolicy::LRU:    return "LRU";
            case ReplacementPolicy::LFU:    return "LFU";
            case ReplacementPolicy::FIFO:   return "FIFO";
            case ReplacementPolicy::RANDOM: return "Random";
        }
        return "Unknown";
    }

    std::string writePolicyStr() const {
        return (writePolicy == WritePolicy::WRITE_BACK) ? "Write-Back" : "Write-Through";
    }

private:
    void compute() {
        numSets    = cacheSize / (lineSize * ways);
        offsetBits = log2i(lineSize);
        indexBits  = log2i(numSets);
        tagBits    = 32 - offsetBits - indexBits;
    }

    static uint8_t log2i(uint32_t v) {
        uint8_t n = 0;
        while (v >>= 1) n++;
        return n;
    }
};
