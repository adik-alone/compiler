#pragma once

#include <stdexcept>
#include <string>
#include <unordered_map>

struct StackSlot {
    int offset;
};

class StackFrame {
public:
    explicit StackFrame(int wordSize = 8)
        : wordSize(wordSize) {}

    int allocate(const std::string& name) {
        auto it = slots.find(name);

        if (it != slots.end()) {
            return it->second.offset;
        }

        currentOffset -= wordSize;
        slots[name] = { currentOffset };

        return currentOffset;
    }

    bool contains(const std::string& name) const {
        return slots.find(name) != slots.end();
    }

    int getOffset(const std::string& name) const {
        auto it = slots.find(name);

        if (it == slots.end()) {
            throw std::runtime_error("SF: unknown variable: " + name);
        }

        return it->second.offset;
    }

    int localSize() const {
        return -currentOffset;
    }

    int frameSize(int alignment = 16) const {
        int size = localSize() + wordSize;
        int remainder = size % alignment;

        if (remainder != 0) {
            size += alignment - remainder;
        }

        return size;
    }

private:
    std::unordered_map<std::string, StackSlot> slots;
    int currentOffset = 0;
    int wordSize = 8;
};