#pragma once

#include <fstream>
#include "MyString.h"

struct HashEntry { 
    MyString lexeme;
    MyString type;
    int index;
    bool isOccupied; 

    HashEntry() : index(-1), isOccupied(false) {} 
};

class HashTable {
private:
    static const int TABLE_SIZE = 100;
    HashEntry table[TABLE_SIZE];
    int count; 

    int hashFunction(const MyString& str) const {
        unsigned int hash = 5381; 
        const char* cstr = str.c_str();
        for (size_t i = 0; i < str.length(); i++) {
            hash = ((hash << 5) + hash) + static_cast<unsigned char>(cstr[i]); 
        }
        return hash % TABLE_SIZE;
    }

public:
    HashTable() : count(0) {} 

    int insert(const MyString& lexeme, const MyString& type, std::ofstream& errOut, int line, int pos) {
        int startIdx = hashFunction(lexeme);
        int currIdx = startIdx;

        for (int i = 0; i < TABLE_SIZE; i++) {
            if (!table[currIdx].isOccupied) { 
                table[currIdx].lexeme = lexeme;
                table[currIdx].type = type;
                table[currIdx].index = currIdx;
                table[currIdx].isOccupied = true;
                count++;
                return currIdx;
            }
            if (table[currIdx].lexeme == lexeme) {
                return table[currIdx].index;
            }
            currIdx = (currIdx + 1) % TABLE_SIZE; 
        }

        errOut << "[Ошибка хеш-таблицы] Строка " << line << ", Позиция " << pos
            << ": Таблица переполнена '" << lexeme.c_str() << "'\n";
        return -1;
    }

    void print(std::ofstream& out) const {
        out << "Тип лексемы | Лексема | Индекс в хеш-таблице\n";
        out << "--------------------------------------------------\n";
        for (int i = 0; i < TABLE_SIZE; i++) {
            if (table[i].isOccupied) { 
                out << table[i].type.c_str() << " | "
                    << table[i].lexeme.c_str() << " | "
                    << table[i].index << "\n";
            }
        }
    }
};

