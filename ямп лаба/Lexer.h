#pragma once

#include <fstream>
#include "MyString.h"
#include "HashTable.h"
#include "Token.h"

enum State {
    S_START,
    S_ID_OR_KW,
    S_INT,
    S_STRING
};

class Lexer {
private:
    std::ifstream& inFile;
    std::ofstream& outFile;
    HashTable& hashTable;

    char currentChar;
    int line;
    int pos;
    bool eofReached;

    void advance() {
        if (inFile.get(currentChar)) { 
            if (currentChar == '\n') {
                line++;
                pos = 0;
            }
            else {
                pos++; 
            }
        }
        else {
            eofReached = true;
            currentChar = '\0';
        }
    }

    bool isLetter(char c) const {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    bool isDigit(char c) const {
        return (c >= '0' && c <= '9');
    }

    bool isWhitespace(char c) const {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }

    bool isKeyword(const MyString& word) const {
        return (word == "int" || word == "char" || word == "return");
    }

public:
    Lexer(std::ifstream& in, std::ofstream& out, HashTable& ht)
        : inFile(in), outFile(out), hashTable(ht), line(1), pos(0), eofReached(false) {
        advance(); 
    }

    Token getNextToken() {
        State state = S_START;
        MyString buffer;
        int startLine = line;
        int startPos = pos;

        while (true) { 
            switch (state) {
            case S_START:
                if (eofReached) { 
                    return { "EOF", "EOF", line, pos, -1, true, false };
                }
                if (isWhitespace(currentChar)) {
                    advance();
                    startLine = line;
                    startPos = pos;
                    break;
                }

                startLine = line; 
                startPos = pos;

                if (isLetter(currentChar)) {
                    buffer.append(currentChar);
                    advance();
                    state = S_ID_OR_KW;
                }
                else if (isDigit(currentChar)) {
                    buffer.append(currentChar);
                    advance();
                    state = S_INT;
                }
                else if (currentChar == '"') {
                    buffer.append(currentChar);
                    advance();
                    state = S_STRING;
                }
                else if (currentChar == '=' || currentChar == '+' || currentChar == '-') {
                    buffer.append(currentChar);
                    advance();
                    int idx = hashTable.insert(buffer, "OPERATOR", outFile, startLine, startPos);
                    return { "OPERATOR", buffer, startLine, startPos, idx, false, false };
                }
                else if (currentChar == ';' || currentChar == ',' ||
                    currentChar == '(' || currentChar == ')' ||
                    currentChar == '{' || currentChar == '}') {
                    buffer.append(currentChar);
                    advance();
                    int idx = hashTable.insert(buffer, "DELIMITER", outFile, startLine, startPos);
                    return { "DELIMITER", buffer, startLine, startPos, idx, false, false };
                }
                else {
                    buffer.append(currentChar);
                    advance();
                    outFile << "[Лексическая ошибка] Строка " << startLine << ", Позиция " << startPos
                        << ": Недопустимый символ '" << buffer.c_str() << "'\n";
                    return { "ERROR", buffer, startLine, startPos, -1, false, true };
                }
                break;

            case S_ID_OR_KW:
                if (!eofReached && isLetter(currentChar)) {
                    buffer.append(currentChar);
                    advance();
                }
                else if (!eofReached && isDigit(currentChar)) {
                    while (!eofReached && (isLetter(currentChar) || isDigit(currentChar))) {
                        buffer.append(currentChar);
                        advance();
                    }
                    outFile << "[Лексическая ошибка] Строка " << startLine << ", Позиция " << startPos
                        << ": Некорректный идентификатор (цифры запрещены) '" << buffer.c_str() << "'\n";
                    return { "ERROR", buffer, startLine, startPos, -1, false, true };
                }
                else {
                    MyString tokenType = isKeyword(buffer) ? "KEYWORD" : "IDENTIFIER";
                    int idx = hashTable.insert(buffer, tokenType, outFile, startLine, startPos);
                    return { tokenType, buffer, startLine, startPos, idx, false, false };
                }
                break;

            case S_INT:
                if (!eofReached && isDigit(currentChar)) {
                    if (!eofReached && isDigit(currentChar)) {
                        if (buffer.length() == 1 && buffer == "0") {
                            while (!eofReached && isDigit(currentChar)) {
                                buffer.append(currentChar);
                                advance();
                            }
                            outFile << "[Лексическая ошибка] Строка " << startLine << ", Позиция " << startPos
                                << ": Некорректная константа (начало с 0) '" << buffer.c_str() << "'\n";
                            return { "ERROR", buffer, startLine, startPos, -1, false, true };
                        }
                        buffer.append(currentChar);
                        advance();
                    }
                }
                else if (!eofReached && (isLetter(currentChar) || currentChar == '.')) {
                    while (!eofReached && (isLetter(currentChar) || isDigit(currentChar) || currentChar == '.')) {
                        buffer.append(currentChar);
                        advance();
                    }
                    outFile << "[Лексическая ошибка] Строка " << startLine << ", Позиция " << startPos
                        << ": Некорректная числовая константа '" << buffer.c_str() << "'\n";
                    return { "ERROR", buffer, startLine, startPos, -1, false, true };
                }
                else {
                    int idx = hashTable.insert(buffer, "INT_CONST", outFile, startLine, startPos);
                    return { "INT_CONST", buffer, startLine, startPos, idx, false, false };
                }
                break;

            case S_STRING:
                if (eofReached || currentChar == '\n') {
                    outFile << "[Лексическая ошибка] Строка " << startLine << ", Позиция " << startPos
                        << ": Незакрытая строковая константа '" << buffer.c_str() << "'\n";
                    return { "ERROR", buffer, startLine, startPos, -1, false, true };
                }
                if (currentChar == '"') {
                    buffer.append(currentChar);
                    advance();
                    int idx = hashTable.insert(buffer, "CHAR_CONST", outFile, startLine, startPos);
                    return { "CHAR_CONST", buffer, startLine, startPos, idx, false, false };
                }
                if (isLetter(currentChar) || isDigit(currentChar)) {
                    buffer.append(currentChar);
                    advance();
                }
                else {
                    while (!eofReached && currentChar != '"' && currentChar != '\n') {
                        buffer.append(currentChar);
                        advance();
                    }
                    if (!eofReached && currentChar == '"') {
                        buffer.append(currentChar);
                        advance();
                    }
                    outFile << "[Лексическая ошибка] Строка " << startLine << ", Позиция " << startPos
                        << ": Недопустимые символы в строковой константе '" << buffer.c_str() << "'\n";
                    return { "ERROR", buffer, startLine, startPos, -1, false, true };
                }
                break;
            }
        }
    }
};

