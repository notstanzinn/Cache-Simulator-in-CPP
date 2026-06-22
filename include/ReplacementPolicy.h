#pragma once
#include <cstdint>
#include <vector>
#include <list>
#include <unordered_map>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <stdexcept>

// Abstract base for all replacement policies
class IReplacementPolicy {
public:
    virtual ~IReplacementPolicy() = default;

    // Called when a line is accessed (hit)
    virtual void onAccess(uint8_t way) = 0;

    // Called when a new line is inserted into a way
    virtual void onInsert(uint8_t way) = 0;

    // Returns the way index of the victim to evict
    virtual uint8_t getVictim() const = 0;

    // Reset internal state (e.g. when cache is flushed)
    virtual void reset() = 0;
};

// ─── LRU (Least Recently Used) ───────────────────────────────────────────────
// Evicts the way that was accessed least recently.
// Implemented with a doubly-linked list: front = MRU, back = LRU.
class LRUPolicy : public IReplacementPolicy {
public:
    explicit LRUPolicy(uint8_t numWays) : ways(numWays) {
        for (uint8_t i = 0; i < numWays; i++) {
            order.push_back(i);
            pos[i] = std::prev(order.end());
        }
    }

    void onAccess(uint8_t way) override { moveToFront(way); }
    void onInsert(uint8_t way) override { moveToFront(way); }

    uint8_t getVictim() const override { return order.back(); }

    void reset() override {
        order.clear(); pos.clear();
        for (uint8_t i = 0; i < ways; i++) {
            order.push_back(i);
            pos[i] = std::prev(order.end());
        }
    }

private:
    uint8_t ways;
    std::list<uint8_t> order;
    std::unordered_map<uint8_t, std::list<uint8_t>::iterator> pos;

    void moveToFront(uint8_t way) {
        order.erase(pos[way]);
        order.push_front(way);
        pos[way] = order.begin();
    }
};

// ─── LFU (Least Frequently Used) ─────────────────────────────────────────────
// Evicts the way accessed the fewest times. Ties broken by recency (LRU).
class LFUPolicy : public IReplacementPolicy {
public:
    explicit LFUPolicy(uint8_t numWays) : ways(numWays) { reset(); }

    void onAccess(uint8_t way) override {
        freq[way]++;
        recency[way] = ++timer;
    }

    void onInsert(uint8_t way) override {
        freq[way] = 1;
        recency[way] = ++timer;
    }

    uint8_t getVictim() const override {
        uint8_t victim = 0;
        for (uint8_t i = 1; i < ways; i++) {
            if (freq[i] < freq[victim] ||
               (freq[i] == freq[victim] && recency[i] < recency[victim])) {
                victim = i;
            }
        }
        return victim;
    }

    void reset() override {
        freq.assign(ways, 0);
        recency.assign(ways, 0);
        timer = 0;
    }

private:
    uint8_t ways;
    std::vector<uint64_t> freq;
    std::vector<uint64_t> recency;
    uint64_t timer = 0;
};

// ─── FIFO (First In, First Out) ───────────────────────────────────────────────
// Evicts the way that was inserted earliest, regardless of access frequency.
class FIFOPolicy : public IReplacementPolicy {
public:
    explicit FIFOPolicy(uint8_t numWays) : ways(numWays) { reset(); }

    void onAccess(uint8_t way) override { /* no-op: FIFO ignores accesses */ }

    void onInsert(uint8_t way) override {
        insertOrder[way] = ++timer;
    }

    uint8_t getVictim() const override {
        uint8_t victim = 0;
        for (uint8_t i = 1; i < ways; i++) {
            if (insertOrder[i] < insertOrder[victim]) victim = i;
        }
        return victim;
    }

    void reset() override {
        insertOrder.assign(ways, 0);
        timer = 0;
    }

private:
    uint8_t ways;
    std::vector<uint64_t> insertOrder;
    uint64_t timer = 0;
};

// ─── Random Replacement ───────────────────────────────────────────────────────
class RandomPolicy : public IReplacementPolicy {
public:
    explicit RandomPolicy(uint8_t numWays) : ways(numWays) { std::srand(42); }

    void onAccess(uint8_t) override {}
    void onInsert(uint8_t) override {}
    uint8_t getVictim() const override { return std::rand() % ways; }
    void reset() override {}

private:
    uint8_t ways;
};
