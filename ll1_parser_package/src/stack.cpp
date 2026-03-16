#include "stack.h"

#include <sstream>
#include <stdexcept>

void ParserStack::push(const StackItem &item) {
    items.push_back(item);
}

StackItem ParserStack::pop() {
    if (items.empty()) {
        throw std::runtime_error("Attempted to pop from an empty stack.");
    }
    StackItem item = items.back();
    items.pop_back();
    return item;
}

StackItem &ParserStack::top() {
    if (items.empty()) {
        throw std::runtime_error("Attempted to access the top of an empty stack.");
    }
    return items.back();
}

const StackItem &ParserStack::top() const {
    if (items.empty()) {
        throw std::runtime_error("Attempted to access the top of an empty stack.");
    }
    return items.back();
}

bool ParserStack::isEmpty() const {
    return items.empty();
}

std::string ParserStack::toString() const {
    std::ostringstream output;
    for (std::size_t i = 0; i < items.size(); ++i) {
        output << items[i].symbol;
        if (i + 1 < items.size()) {
            output << ' ';
        }
    }
    return output.str();
}
