#include "../include/TraceRunner.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <format>
#include <iostream>
#include <iomanip>

std::vector<TraceEntry> TraceRunner::loadTrace(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open())
        throw std::runtime_error("Cannot open trace file: " + filepath);

    std::vector<TraceEntry> entries;
    std::string line;

    while (std::getline(file, line)) {
        // Strip leading whitespace
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        line = line.substr(start);

        // Skip comments and blank lines
        if (line.empty() || line[0] == '#') continue;

        TraceEntry entry{};
        char op;
        std::istringstream ss(line);
        ss >> op;

        std::string addrStr;
        ss >> addrStr;
        entry.address = std::stoul(addrStr, nullptr, 16);

        if (op == 'W' || op == 'w') {
            entry.isWrite = true;
            std::string valStr;
            if (ss >> valStr)
                entry.value = std::stoul(valStr, nullptr, 16);
        } else {
            entry.isWrite = false;
            entry.value   = 0;
        }

        entries.push_back(entry);
    }

    return entries;
}

CacheStats TraceRunner::run(Cache& cache, const std::vector<TraceEntry>& trace, bool verbose) {
    cache.resetStats();

    for (size_t i = 0; i < trace.size(); i++) {
        const auto& e = trace[i];
        if (e.isWrite) {
            cache.write(e.address, e.value);
            if (verbose)
                std::cout << std::format("[{:>6}] W 0x{:08x} = 0x{:x}\n", i, e.address, e.value);
        } else {
            uint32_t val = cache.read(e.address);
            if (verbose)
                std::cout << std::format("[{:>6}] R 0x{:08x} -> 0x{:x}\n", i, e.address, val);
        }
    }

    cache.flush();
    return cache.stats();
}

void TraceRunner::compare(const std::string& traceFile,
                           const CacheConfig& baseConfig,
                           MainMemory& mem) {
    auto trace = loadTrace(traceFile);

    struct PolicyResult {
        std::string name;
        CacheStats  stats;
    };

    std::vector<PolicyResult> results;

    auto runPolicy = [&](ReplacementPolicy rp, const std::string& name) {
        CacheConfig cfg = baseConfig;
        cfg.replacementPolicy = rp;

        Cache cache(cfg, &mem);
        CacheStats s = run(cache, trace);
        results.push_back({ name, s });
    };

    runPolicy(ReplacementPolicy::LRU,    "LRU");
    runPolicy(ReplacementPolicy::LFU,    "LFU");
    runPolicy(ReplacementPolicy::FIFO,   "FIFO");
    runPolicy(ReplacementPolicy::RANDOM, "Random");

    // Print comparison table
    const int col = 12;
    std::cout << "\n" << std::string(72, '=') << "\n";
    std::cout << "            REPLACEMENT POLICY COMPARISON\n";
    std::cout << "            Trace: " << traceFile << "\n";
    std::cout << std::string(72, '=') << "\n";
    std::cout << std::format("  {:10} {:>12} {:>12} {:>12} {:>12}\n",
                              "Policy", "Accesses", "Hits", "Misses", "Hit Rate");
    std::cout << std::string(72, '-') << "\n";

    for (const auto& r : results) {
        std::cout << std::format("  {:10} {:>12} {:>12} {:>12} {:>11.2f}%\n",
                                  r.name,
                                  r.stats.totalAccesses(),
                                  r.stats.totalHits(),
                                  r.stats.totalMisses(),
                                  r.stats.hitRate());
    }

    std::cout << std::string(72, '=') << "\n";

    // Best policy
    auto best = std::max_element(results.begin(), results.end(),
        [](const PolicyResult& a, const PolicyResult& b) {
            return a.stats.hitRate() < b.stats.hitRate();
        });
    std::cout << std::format("  Best policy for this trace: {} ({:.2f}% hit rate)\n",
                              best->name, best->stats.hitRate());
    std::cout << std::string(72, '=') << "\n";
}
