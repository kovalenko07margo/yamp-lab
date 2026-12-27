#pragma once

#include <fstream>
#include "MyString.h"
#include "Token.h"
#include "Lexer.h"
#include "ParseNode.h"


class SyntaxAnalyzer {
private:
    Lexer& lexer; 
    Token win[2];
    int cur; 
    bool eofReached; 
    int lexErrors; 
    std::ofstream& out;
    ParseNode* root;
    int errorCount;
    int lastErrorIndex; 
    bool failed;

    SyntaxAnalyzer(const SyntaxAnalyzer&) = delete;
    SyntaxAnalyzer& operator=(const SyntaxAnalyzer&) = delete;

    Token pullToken() {
        if (!eofReached) {
            while (true) {
                Token t = lexer.getNextToken();
                if (t.isEOF) {
                    eofReached = true;
                    t.type = "EOF";
                    return t;
                }
                if (t.isError) {
                    lexErrors++;
                    continue;
                }
                out << t.line << ":" << t.pos << " | " << t.type.c_str() << " | "
                    << t.lexeme.c_str() << " | " << t.hashIndex << "\n";
                return t;
            }
        }
        return win[1]; 
    }

    const Token& peek(int offset = 0) const { return win[offset]; } 
    bool atEnd() const { return win[0].isEOF; }
    void advance() {
        if (atEnd()) return;
        win[0] = win[1];
        win[1] = pullToken();
        cur++;
    }

    bool isDelim(const Token& t, const char* s) const { return t.type == "DELIMITER" && t.lexeme == s; }
    bool isOper(const Token& t, const char* s) const { return t.type == "OPERATOR" && t.lexeme == s; }
    bool isKw(const Token& t, const char* s) const { return t.type == "KEYWORD" && t.lexeme == s; }
    bool isId(const Token& t) const { return t.type == "IDENTIFIER"; }
    bool isIntConst(const Token& t) const { return t.type == "INT_CONST"; }
    bool isCharConst(const Token& t) const { return t.type == "CHAR_CONST"; }
    bool isTypeKw(const Token& t) const { return isKw(t, "int") || isKw(t, "char"); }
    bool isAddOp(const Token& t) const { return isOper(t, "+") || isOper(t, "-"); }

    bool startsDecl() const {
        return isTypeKw(peek()) || (isId(peek()) && isId(peek(1)));
    }

    ParseNode* takeTerminal() {
        const Token& t = peek();
        const char* nm;
        if (t.type == "IDENTIFIER") nm = "id_name";
        else if (t.type == "INT_CONST") nm = "int_num";
        else if (t.type == "CHAR_CONST") nm = "char_const";
        else nm = t.type.c_str();
        ParseNode* n = new ParseNode(nm, t.lexeme, t.line, t.pos);
        advance();
        return n;
    }

    void error(const char* expected) {
        failed = true;
        if (cur == lastErrorIndex) return; 
        lastErrorIndex = cur;
        errorCount++;
        const Token& t = peek();
        out << "[Синтаксическая ошибка] Строка " << t.line << ", Позиция " << t.pos
            << ": ожидается " << expected << ", найдено ";
        if (atEnd()) out << "конец файла";
        else out << "'" << t.lexeme.c_str() << "'";
        out << "\n";
    }

    bool expectDelim(ParseNode* parent, const char* s, const char* text, bool allowDeletion) {
        if (isDelim(peek(), s)) {
            parent->addChild(takeTerminal());
            return true;
        }
        error(text);
        if (allowDeletion && !atEnd() && isDelim(peek(1), s)) { 
            advance();
            parent->addChild(takeTerminal());
            return true;
        }
        return false;
    }

    void recoverStatement(ParseNode* node, bool idIsSync) {
        while (!atEnd()) {
            const Token& t = peek();
            if (isDelim(t, ";")) {
                if (node) node->addChild(takeTerminal()); 
                else advance();
                return;
            }
            if (isTypeKw(t) || isKw(t, "return") || isDelim(t, "}")) return; 
            if (idIsSync && isId(t)) return;
            advance();
        }
    }

    ParseNode* parseIdNode() {
        ParseNode* id = new ParseNode("Id");
        if (isId(peek())) {
            id->addChild(takeTerminal());
            return id;
        }
        error("идентификатор");
        id->isError = true;
        if (!atEnd() && isId(peek(1))) { 
            advance();
            id->addChild(takeTerminal());
        }
        return id;
    }

    ParseNode* parseType() { 
        ParseNode* t = new ParseNode("Type");
        if (isTypeKw(peek())) {
            t->addChild(takeTerminal());
            return t;
        }
        error("тип (int или char)");
        t->isError = true;
        if (isId(peek()) && isId(peek(1))) 
            t->addChild(takeTerminal());
        return t;
    }

    ParseNode* parseBegin() { 
        ParseNode* b = new ParseNode("Begin");
        b->addChild(parseType());
        ParseNode* fn = new ParseNode("FunctionName");
        fn->addChild(parseIdNode());
        b->addChild(fn);
        expectDelim(b, "(", "'('", true);
        expectDelim(b, ")", "')'", true);
        expectDelim(b, "{", "'{'", true);
        return b;
    }

    ParseNode* parseVarList() { 
        ParseNode* rootList = new ParseNode("VarList");
        ParseNode* node = rootList;
        while (true) {
            node->addChild(parseIdNode());
            if (failed) break;
            if (isDelim(peek(), ",")) {
                node->addChild(takeTerminal());
                ParseNode* next = new ParseNode("VarList");
                node->addChild(next);
                node = next;
            }
            else break;
        }
        return rootList;
    }

    ParseNode* parseDescr() { 
        failed = false;
        ParseNode* d = new ParseNode("Descr");
        d->addChild(parseType());
        d->addChild(parseVarList());
        if (!failed) {
            if (isDelim(peek(), ";")) d->addChild(takeTerminal());
            else error("',' или ';'");
        }
        if (failed) {
            d->isError = true;
            recoverStatement(d, false);
        }
        return d;
    }

    ParseNode* parseDescriptions() { 
        ParseNode* rootList = new ParseNode("Descriptions");
        if (!startsDecl()) {
            error("описание переменных (int или char)");
            rootList->isError = true;
            while (!atEnd() && !startsDecl() && !isId(peek()) && !isKw(peek(), "return"))
                advance();
            if (!startsDecl()) return rootList;
        }
        ParseNode* node = rootList;
        while (true) {
            node->addChild(parseDescr());
            if (startsDecl()) {
                ParseNode* next = new ParseNode("Descriptions");
                node->addChild(next);
                node = next;
            }
            else break;
        }
        return rootList;
    }

    ParseNode* parseSimpleNumExpr() { 
        ParseNode* s = new ParseNode("SimpleNumExpr");
        const Token& t = peek();
        if (isId(t)) {
            s->addChild(parseIdNode());
        }
        else if (isIntConst(t)) {
            ParseNode* c = new ParseNode("Const");
            c->addChild(takeTerminal());
            s->addChild(c);
        }
        else if (isDelim(t, "(")) {
            s->addChild(takeTerminal());
            s->addChild(parseNumExpr());
            if (!failed) {
                if (isDelim(peek(), ")")) s->addChild(takeTerminal());
                else error("')'");
            }
        }
        else {
            error("идентификатор, целое число или '('");
            s->isError = true;
        }
        return s;
    }

    ParseNode* parseNumExpr() { 
        ParseNode* rootExpr = new ParseNode("NumExpr");
        ParseNode* node = rootExpr;
        while (true) {
            node->addChild(parseSimpleNumExpr());
            if (failed) break;
            if (isAddOp(peek())) {
                node->addChild(takeTerminal());
                ParseNode* next = new ParseNode("NumExpr");
                node->addChild(next);
                node = next;
            }
            else break;
        }
        return rootExpr;
    }

    ParseNode* parseStringExpr() { 
        ParseNode* rootExpr = new ParseNode("StringExpr");
        ParseNode* node = rootExpr;
        while (true) {
            ParseNode* s = new ParseNode("SimpleStringExpr");
            if (isCharConst(peek())) s->addChild(takeTerminal());
            else {
                error("строковая константа");
                s->isError = true;
            }
            node->addChild(s);
            if (failed) break;
            if (isOper(peek(), "+")) {
                node->addChild(takeTerminal());
                ParseNode* next = new ParseNode("StringExpr");
                node->addChild(next);
                node = next;
            }
            else break;
        }
        return rootExpr;
    }

    ParseNode* parseOp() { 
        failed = false;
        ParseNode* op = new ParseNode("Op");
        op->addChild(parseIdNode()); 
        if (isOper(peek(), "=")) op->addChild(takeTerminal());
        else error("'='");

        bool isString = false;
        if (!failed) {
            if (isCharConst(peek())) {
                isString = true;
                op->addChild(parseStringExpr());
            }
            else op->addChild(parseNumExpr());
        }
        if (!failed) {
            if (isDelim(peek(), ";")) op->addChild(takeTerminal());
            else error(isString ? "'+' или ';'" : "'+', '-' или ';'");
        }
        if (failed) {
            op->isError = true;
            recoverStatement(op, true);
        }
        return op;
    }

    ParseNode* parseOperators() { 
        ParseNode* rootList = new ParseNode("Operators");
        if (!isId(peek())) {
            error("оператор присваивания (идентификатор)");
            rootList->isError = true;
            while (!atEnd() && !isId(peek()) && !isKw(peek(), "return")) advance();
            if (!isId(peek())) return rootList;
        }
        ParseNode* node = rootList;
        while (true) {
            node->addChild(parseOp());

            if (!atEnd() && !isId(peek()) && !isKw(peek(), "return")) {
                error("оператор присваивания или 'return'");
                if (isTypeKw(peek())) { 
                    advance();
                    while (!atEnd() && !isDelim(peek(), ";") && !isKw(peek(), "return")) advance();
                    if (isDelim(peek(), ";")) advance();
                }
                else {
                    while (!atEnd() && !isId(peek()) && !isKw(peek(), "return")) advance();
                }
            }
            if (isId(peek())) {
                ParseNode* next = new ParseNode("Operators");
                node->addChild(next);
                node = next;
            }
            else break;
        }
        return rootList;
    }

    ParseNode* parseEnd() { 
        ParseNode* e = new ParseNode("End");
        if (isKw(peek(), "return")) e->addChild(takeTerminal());
        else {
            error("'return'");
            if (!atEnd() && isKw(peek(1), "return")) {
                advance();
                e->addChild(takeTerminal());
            }
        }
        e->addChild(parseIdNode());
        expectDelim(e, ";", "';'", true);
        expectDelim(e, "}", "'}'", true);
        return e;
    }

    ParseNode* parseFunction() {
        ParseNode* f = new ParseNode("Function");
        f->addChild(parseBegin());
        f->addChild(parseDescriptions());
        f->addChild(parseOperators());
        f->addChild(parseEnd());
        if (!atEnd()) {
            error("конец файла (после '}' ничего не должно быть)");
            while (!atEnd()) advance(); 
        }
        return f;
    }

    void printNode(std::ofstream& o, const ParseNode* n, int depth) const {
        for (int i = 0; i < depth; i++) o << "  "; 
        if (n->isTerminal) {
            o << n->name.c_str() << " '" << n->lexeme.c_str() << "'";  
        }
        else {
            o << n->name.c_str(); 
            if (n->isError) o << "   <-- ошибка"; 
        }
        o << "\n";
        for (int i = 0; i < n->childCount; i++) printNode(o, n->children[i], depth + 1); 
    }

public:
    SyntaxAnalyzer(Lexer& lx, std::ofstream& o)
        : lexer(lx), win(), cur(0), eofReached(false), lexErrors(0), out(o), root(nullptr),
        errorCount(0), lastErrorIndex(-1), failed(false) {
        win[0] = pullToken(); 
        win[1] = pullToken();
    }

    ~SyntaxAnalyzer() { delete root; }

    void parse() {
        delete root;
        root = parseFunction(); 
    }

    const ParseNode* getTree() const { return root; } 
    int getErrorCount() const { return errorCount; } 
    int getLexErrorCount() const { return lexErrors; } 

    void printTree(std::ofstream& o) const {
        if (root) printNode(o, root, 0);
    }
};


