#include "../include/MainMemory.h"
#include <stdexcept>
#include <format>
#include <cstring>

MainMemory::MainMemory() : data(MAIN_MEMORY_SIZE, 0) {}

void MainMemory::read(uint32_t address, uint32_t size, uint8_t* dest) const {
    if (address + size > MAIN_MEMORY_SIZE)
        throw std::out_of_range(std::format("MainMemory::read out of range: 0x{:x}", address));
    std::memcpy(dest, data.data() + address, size);
}

void MainMemory::write(uint32_t address, uint32_t size, const uint8_t* src) {
    if (address + size > MAIN_MEMORY_SIZE)
        throw std::out_of_range(std::format("MainMemory::write out of range: 0x{:x}", address));
    std::memcpy(data.data() + address, src, size);
}

void MainMemory::printRegion(uint32_t startAddress, uint32_t numBytes) const {
    const uint32_t cols = 16;
    std::cout << std::format("\nMemory dump @ 0x{:08x} ({} bytes):\n", startAddress, numBytes);
    std::cout << std::string(cols * 3 + 12, '-') << "\n";

    for (uint32_t i = 0; i < numBytes; i += cols) {
        std::cout << std::format("  {:08x}: ", startAddress + i);
        for (uint32_t j = 0; j < cols && (i + j) < numBytes; j++) {
            std::cout << std::format("{:02x} ", data[startAddress + i + j]);
        }
        std::cout << "\n";
    }
    std::cout << std::string(cols * 3 + 12, '-') << "\n";
}
