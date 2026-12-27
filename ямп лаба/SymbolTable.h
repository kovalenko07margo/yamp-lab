#pragma once

#include "MyString.h"

enum VarType {
    TYPE_UNKNOWN = 0,
    TYPE_INT = 1,
    TYPE_CHAR = 2
};

struct Symbol {
    MyString name;
    VarType type;
    int line; 
    int pos;
    Symbol* next; 

    Symbol() : type(TYPE_UNKNOWN), line(0), pos(0), next(nullptr) {}
};

class SymbolTable {
private:
    Symbol* head;

    SymbolTable(const SymbolTable&) = delete;
    SymbolTable& operator=(const SymbolTable&) = delete;

public:
    SymbolTable() : head(nullptr) {}

    ~SymbolTable() {
        while (head) {
            Symbol* n = head->next;
            delete head;
            head = n;
        }
    }

    const Symbol* find(const MyString& name) const {
        for (const Symbol* s = head; s; s = s->next) {
            if (s->name == name) return s;
        }
        return nullptr;
    }

    bool add(const MyString& name, VarType type, int line, int pos) {
        if (find(name)) return false;
        Symbol* s = new Symbol();
        s->name = name;
        s->type = type;
        s->line = line;
        s->pos = pos;
        s->next = head; 
        head = s;
        return true;
    }
};

