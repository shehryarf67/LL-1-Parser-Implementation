#ifndef STACK_H
#define STACK_H

#include "tree.h"

#include <string>
#include <vector>

struct StackItem {
    std::string symbol;
    TreeNode *node;
};

class ParserStack {
public:
    void push(const StackItem &item);
    StackItem pop();
    StackItem &top();
    const StackItem &top() const;
    bool isEmpty() const;
    std::string toString() const;

private:
    std::vector<StackItem> items;
};

#endif
