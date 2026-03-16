#include "tree.h"

#include <sstream>

TreeNode::TreeNode(const std::string &symbol) : symbol(symbol) {}

TreeNode::~TreeNode() {
    for (TreeNode *child : children) {
        delete child;
    }
}

TreeNode *createNode(const std::string &symbol) {
    return new TreeNode(symbol);
}

std::string renderTree(const TreeNode *root, int depth) {
    if (root == nullptr) {
        return "";
    }

    std::ostringstream output;
    output << std::string(static_cast<std::size_t>(depth) * 2, ' ') << root->symbol << '\n';
    for (const TreeNode *child : root->children) {
        output << renderTree(child, depth + 1);
    }
    return output.str();
}
