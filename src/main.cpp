#include "../include/TraceRunner.h"
#include <iostream>
#include<bits/stdc++.h>

int main() {
    MainMemory mem;

    // Default: 16KB, 64-byte lines, 4-way, LRU, write-back
    CacheConfig cfg;
    Cache cache(cfg, &mem);
    cache.printConfig();

    // Load and run a trace
    auto trace = TraceRunner::loadTrace("trace.txt");
    CacheStats stats = TraceRunner::run(cache, trace, true);
    stats.print();

    // Compare all 4 replacement policies
    TraceRunner::compare("trace.txt", cfg, mem);


    // 1. Clear any leftover characters in the input buffer
    std::cin.clear(); 
    
    // 2. Wait for the user to press Enter
    std::cout << "\nExecution finished. Press Enter to exit...";
    std::cin.get();
    return 0;
}