#pragma once

#include <string>
#include <unordered_map>
#include <stdexcept>

struct StackSlot {
    int offset;
};

class StackFrame {
public: 
    int allocate(
        const std::string& name
    ){
        if (slots.count(name)){
            throw std::runtime_error(
                "SF: Variable already allocated: " + name
            );
        }

        currentOffset = -8;

        slots[name] = {
            currentOffset
        };

        return currentOffset;
    }

    int getOffset(
        const std::string& name
    ) const {
        auto it = slots.find(name);

        if (it == slots.end()){
            throw std::runtime_error(
                "SF: Unknown variable"
            );
        }

        return it->second.offset;
    }

private:
    std::unordered_map<std::string, StackSlot> slots;
    int currentOffset = 0;
};
