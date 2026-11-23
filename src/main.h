#pragma once

#include <vector>
#include <string>

struct menuNode {
    menuNode* parent = nullptr;
    menuNode* child = nullptr;
    menuNode* previous = nullptr;
    menuNode* next = nullptr;
    std::vector<char> title;
    void (*action)() = nullptr;

    void addChild(const char* t) {
        menuNode* newChild = new menuNode(t);
        newChild->parent = this;

        if(child == nullptr) {
            //does not have child
            child = newChild;
        } else {
            menuNode* current = child;
            while(current->next != nullptr) {
                current = current->next;
            }

            current->next = newChild;
            newChild->previous = current;
        }
        
    }

    menuNode(const char* t) {
        title.assign(t, t + strlen(t));
        title.push_back('\0');
    }

    menuNode(const char* t, menuNode* par) {
        title.assign(t, t + strlen(t));
        title.push_back('\0');
        parent = par;
    }
};

extern std::vector<menuNode*> menuVisibleNodes;
extern uint8_t menuFocusedIndex;