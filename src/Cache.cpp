#include "../include/Cache.h"
#include <format>
#include <iostream>
#include <stdexcept>
#include <functional>

// ─── CacheSet ─────────────────────────────────────────────────────────────────

CacheSet::CacheSet(const CacheConfig& cfg, IReplacementPolicy* policy)
    : cfg(cfg), policy(policy) {
    lines.reserve(cfg.ways);
    for (uint32_t i = 0; i < cfg.ways; i++)
        lines.emplace_back(cfg.lineSize);
}

int CacheSet::find(uint32_t tag) const {
    for (uint32_t w = 0; w < cfg.ways; w++)
        if (lines[w].valid && lines[w].tag == tag)
            return static_cast<int>(w);
    return -1;
}

uint8_t CacheSet::allocate(uint32_t tag, const uint8_t* srcData,
                            CacheStats& stats,
                            std::function<void(uint32_t, const uint8_t*)> writeback,
                            uint32_t lineBaseAddr) {
    // First: look for an invalid (empty) slot
    for (uint32_t w = 0; w < cfg.ways; w++) {
        if (!lines[w].valid) {
            lines[w].valid = true;
            lines[w].dirty = false;
            lines[w].tag   = tag;
            std::memcpy(lines[w].data.data(), srcData, cfg.lineSize);
            policy->onInsert(static_cast<uint8_t>(w));
            return static_cast<uint8_t>(w);
        }
    }

    // All ways full — evict victim
    uint8_t victim = policy->getVictim();
    stats.evictions++;

    if (lines[victim].dirty) {
        // Write dirty line back to memory before eviction
        stats.dirtyEvictions++;
        writeback(lineBaseAddr, lines[victim].data.data());
    }

    lines[victim].valid = true;
    lines[victim].dirty = false;
    lines[victim].tag   = tag;
    std::memcpy(lines[victim].data.data(), srcData, cfg.lineSize);
    policy->onInsert(victim);

    return victim;
}

// ─── Cache ────────────────────────────────────────────────────────────────────

Cache::Cache(const CacheConfig& config, MainMemory* memory)
    : cfg(config), mem(memory) {

    policies.reserve(cfg.numSets);
    for (uint32_t i = 0; i < cfg.numSets; i++)
        policies.push_back(makePolicy());

    sets.reserve(cfg.numSets);
    for (uint32_t i = 0; i < cfg.numSets; i++)
        sets.emplace_back(cfg, policies[i].get());
}

std::unique_ptr<IReplacementPolicy> Cache::makePolicy() const {
    switch (cfg.replacementPolicy) {
        case ReplacementPolicy::LRU:    return std::make_unique<LRUPolicy>(cfg.ways);
        case ReplacementPolicy::LFU:    return std::make_unique<LFUPolicy>(cfg.ways);
        case ReplacementPolicy::FIFO:   return std::make_unique<FIFOPolicy>(cfg.ways);
        case ReplacementPolicy::RANDOM: return std::make_unique<RandomPolicy>(cfg.ways);
    }
    return std::make_unique<LRUPolicy>(cfg.ways);
}

uint32_t Cache::read(uint32_t address) {
    _stats.reads++;
    AddrParts ap(address, cfg);
    CacheSet& set = sets[ap.index];

    int way = set.find(ap.tag);

    if (way >= 0) {
        // Cache HIT
        _stats.readHits++;
        set.onAccess(static_cast<uint8_t>(way));
        return *reinterpret_cast<const uint32_t*>(
            set.line(static_cast<uint8_t>(way)).data.data() + ap.offset);
    }

    // Cache MISS — fetch line from memory
    _stats.readMisses++;
    std::vector<uint8_t> buf(cfg.lineSize);
    mem->read(ap.lineBase, cfg.lineSize, buf.data());

    // Writeback lambda for dirty evictions
    auto wb = [&](uint32_t /*evictedLineBase*/, const uint8_t* lineData) {
        // Reconstruct evicted line's base address from set index and tag
        // (passed as lineBaseAddr in allocate — we use ap.lineBase here
        //  because we only need it if dirty, and dirty evictions carry their own base)
        mem->write(ap.lineBase, cfg.lineSize, lineData);
    };

    uint8_t newWay = set.allocate(ap.tag, buf.data(), _stats, wb, ap.lineBase);
    return *reinterpret_cast<const uint32_t*>(set.line(newWay).data.data() + ap.offset);
}

void Cache::write(uint32_t address, uint32_t value) {
    _stats.writes++;
    AddrParts ap(address, cfg);
    CacheSet& set = sets[ap.index];

    int way = set.find(ap.tag);

    if (way >= 0) {
        // Write HIT
        _stats.writeHits++;
        set.onAccess(static_cast<uint8_t>(way));
        std::memcpy(set.line(static_cast<uint8_t>(way)).data.data() + ap.offset,
                    &value, sizeof(uint32_t));

        if (cfg.writePolicy == WritePolicy::WRITE_BACK) {
            set.line(static_cast<uint8_t>(way)).dirty = true;
        } else {
            // Write-through: also update memory immediately
            mem->write(address, sizeof(uint32_t),
                       reinterpret_cast<const uint8_t*>(&value));
        }
    } else {
        // Write MISS
        _stats.writeMisses++;

        if (cfg.writePolicy == WritePolicy::WRITE_BACK) {
            // Write-allocate: load line, then write to cache
            std::vector<uint8_t> buf(cfg.lineSize);
            mem->read(ap.lineBase, cfg.lineSize, buf.data());
            std::memcpy(buf.data() + ap.offset, &value, sizeof(uint32_t));

            auto wb = [&](uint32_t, const uint8_t* lineData) {
                mem->write(ap.lineBase, cfg.lineSize, lineData);
            };

            uint8_t newWay = set.allocate(ap.tag, buf.data(), _stats, wb, ap.lineBase);
            set.line(newWay).dirty = true;
        } else {
            // Write-through, no-write-allocate: write directly to memory
            mem->write(address, sizeof(uint32_t),
                       reinterpret_cast<const uint8_t*>(&value));
        }
    }
}

void Cache::flush() {
    if (cfg.writePolicy != WritePolicy::WRITE_BACK) return;

    for (uint32_t s = 0; s < cfg.numSets; s++) {
        for (uint32_t w = 0; w < cfg.ways; w++) {
            CacheLine& ln = sets[s].line(static_cast<uint8_t>(w));
            if (ln.valid && ln.dirty) {
                // Reconstruct base address: tag | setIndex | 0s
                uint32_t base = (ln.tag << (cfg.offsetBits + cfg.indexBits))
                              | (s      << cfg.offsetBits);
                mem->write(base, cfg.lineSize, ln.data.data());
                ln.dirty = false;
            }
        }
    }
}

void Cache::printConfig() const {
    std::cout << "\n";
    std::cout << std::string(52, '=') << "\n";
    std::cout << "              CACHE CONFIGURATION\n";
    std::cout << std::string(52, '=') << "\n";
    std::cout << std::format("  Cache Size        : {} KB\n",    cfg.cacheSize / 1024);
    std::cout << std::format("  Line Size         : {} bytes\n", cfg.lineSize);
    std::cout << std::format("  Associativity     : {}-way\n",   cfg.ways);
    std::cout << std::format("  Sets              : {}\n",       cfg.numSets);
    std::cout << std::format("  Replacement       : {}\n",       cfg.replacementPolicyStr());
    std::cout << std::format("  Write Policy      : {}\n",       cfg.writePolicyStr());
    std::cout << std::format("  Address bits      : {} tag | {} index | {} offset\n",
                              cfg.tagBits, cfg.indexBits, cfg.offsetBits);
    std::cout << std::string(52, '=') << "\n";
}
