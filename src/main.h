#pragma once

#include <vector>
#include <string>

struct menuNode {
    menuNode* parent = nullptr;
    std::vector<menuNode*> children;
    std::vector<char> title;
    void (*action)() = nullptr;

    void addChild(const char* t) {
        auto child = new menuNode(t);
        child->parent = this;
        children.push_back(child);
    }

    menuNode(const char* t) {
        title.assign(t, t + strlen(t));
        title.push_back('\0');
    }
};

extern menuNode* menuCurrentNode;
