#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include <iostream>
#include <format>

const uint32_t MAIN_MEMORY_SIZE = 4 * 1024 * 1024;  // 4MB

class MainMemory {
public:
    MainMemory();

    void read(uint32_t address, uint32_t size, uint8_t* dest) const;
    void write(uint32_t address, uint32_t size, const uint8_t* src);
    void printRegion(uint32_t startAddress, uint32_t numBytes) const;

private:
    std::vector<uint8_t> data;
};
