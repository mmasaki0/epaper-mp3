#pragma once

#include <vector>
#include <string>
#include <map>
#include <tuple>

typedef enum {
    menuButton,
    menuSong
} menuNodeType;

struct menuNode {
    menuNodeType type = menuButton;
    std::vector<char> path = {'\0'};
    menuNode* parent = nullptr;
    menuNode* child = nullptr;
    menuNode* previous = nullptr;
    menuNode* next = nullptr;
    std::vector<char> title = {'\0'};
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

    void addChild(menuNode* n) {
        if(!n) return;

        n->parent = this;
        n->previous = nullptr;
        n->next = nullptr;

        if(!child) {
            //does not have child
            child = n;
        } else {
            menuNode* current = child;
            while(current->next) {
                current = current->next;
            }

            current->next = n;
            n->previous = current;
        }
    }

    void setPath(const char* p) {
        type = menuSong;
        path.assign(p, p + strlen(p));
        path.push_back('\0');
    }

    char* getPath() {
        if(type == menuSong) {
            return path.data();
        }
    }

    menuNode(const char* t) {
        title.clear();
        title.assign(t, t + strlen(t));
        title.push_back('\0');
    }

    menuNode(const char* t, menuNode* par) {
        title.clear();
        title.assign(t, t + strlen(t));
        title.push_back('\0');
        parent = par;
    }
};

extern std::vector<menuNode*> menuVisibleNodes;
extern uint8_t menuFocusedIndex;

extern int controlFocusedPosition[9][2];
extern int controlFocusedIndex;