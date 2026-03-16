#ifndef TREE_H
#define TREE_H

#include <string>
#include <vector>

struct TreeNode {
    std::string symbol;
    std::vector<TreeNode *> children;

    explicit TreeNode(const std::string &symbol);
    ~TreeNode();
};

TreeNode *createNode(const std::string &symbol);
std::string renderTree(const TreeNode *root, int depth = 0);

#endif
