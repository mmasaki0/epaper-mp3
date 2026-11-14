#pragma once

#include <vector>
#include <string>

struct menuNode {
    menuNode* parent = nullptr;
    std::vector<menuNode*> children;
    std::string title;
    void (*action)() = nullptr;

    void addChild(std::string t) {
        auto child = new menuNode(t);
        child->parent = this;
        children.push_back(child);
    }

    menuNode(std::string t) {
        title = t;
    }
};
