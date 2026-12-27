#include <iostream>
#include <fstream>
#include <clocale>
#include "MyString.h"
#include "HashTable.h"
#include "Token.h"
#include "Lexer.h"
#include "ParseNode.h"
#include "SyntaxAnalyzer.h"
#include "SymbolTable.h"
#include "SemanticAnalyzer.h"

int main() {
    setlocale(LC_ALL, "Russian");

    std::ifstream inFile("input.txt");
    std::ofstream outFile("output.txt");

    if (!inFile.is_open()) {
        std::cerr << "Не удалось открыть входной файл input.txt!\n";
        return 1;
    }
    if (!outFile.is_open()) {
        std::cerr << "Не удалось создать выходной файл output.txt!\n";
        return 1;
    }

    HashTable hashTable;
    Lexer lexer(inFile, outFile, hashTable);

    outFile << "     Лексический и синтаксический анализ (токены и ошибки в порядке обнаружения)\n";
    outFile << "Строка:Позиция | Тип токена | Лексема | Индекс в хэш - таблице\n";
    outFile << "--------------------------------------------------------------\n";

    SyntaxAnalyzer syntax(lexer, outFile);
    syntax.parse();

    inFile.close();

    outFile << "\nЛексических ошибок: " << syntax.getLexErrorCount() << "\n";
    outFile << "Синтаксических ошибок: " << syntax.getErrorCount() << "\n";

    outFile << "\n     Хэш - таблица\n";
    hashTable.print(outFile);

    outFile << "\n     Дерево разбора\n";
    syntax.printTree(outFile);

    outFile << "\n     Семантический анализ (ошибки)\n";
    if (syntax.getLexErrorCount() == 0 && syntax.getErrorCount() == 0) {
        SemanticAnalyzer semantic(outFile);
        semantic.analyze(syntax.getTree());
        outFile << "Семантических ошибок: " << semantic.getErrorCount() << "\n";

        outFile << "\n     Постфиксная запись\n";
        semantic.printPostfix(syntax.getTree(), outFile);
       
    }
    else {
        outFile << "Семантический анализ не выполнялся: в программе есть лексические"
            << " или синтаксические ошибки.\n";
        outFile << "\n     Постфиксная запись\n";
        outFile << "Не построена.\n";
    }

    outFile.close();

    return 0;
}