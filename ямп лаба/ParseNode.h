#pragma once

#include "MyString.h"


struct ParseNode {
    MyString name; 
    MyString lexeme; 
    bool isTerminal;
    bool isError; 
    int line;
    int pos;
    ParseNode** children; 
    int childCount; 
    int childCap;

    ParseNode(const char* n) : name(n), isTerminal(false), isError(false),
        line(0), pos(0), children(nullptr), childCount(0), childCap(0) {
    }

    ParseNode(const char* n, const MyString& lex, int l, int p) : name(n), lexeme(lex), isTerminal(true),
        isError(false), line(l), pos(p), children(nullptr), childCount(0), childCap(0) {
    }

    ~ParseNode() {
        for (int i = 0; i < childCount; i++) delete children[i];
        delete[] children; 

    }

    ParseNode(const ParseNode&) = delete;
    ParseNode& operator=(const ParseNode&) = delete;

    void addChild(ParseNode* c) {
        if (!c) return;
        if (childCount == childCap) { 
            int newCap = childCap == 0 ? 4 : childCap * 2;
            ParseNode** nc = new ParseNode * [newCap];
            for (int i = 0; i < childCount; i++) nc[i] = children[i];
            delete[] children;
            children = nc;
            childCap = newCap;
        }

        children[childCount++] = c; 

        if (line == 0 && c->line != 0) {
            line = c->line;
            pos = c->pos;
        }
    }
};

