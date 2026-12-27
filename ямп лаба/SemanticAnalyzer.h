#pragma once

#include <fstream>
#include "MyString.h"
#include "ParseNode.h"
#include "SymbolTable.h"

class SemanticAnalyzer {
private:
    std::ofstream& out;
    SymbolTable symbols;
    int errorCount;
    VarType funcType;
    MyString funcName;

    std::ofstream* post;
    bool lineStart;

    SemanticAnalyzer(const SemanticAnalyzer&) = delete;
    SemanticAnalyzer& operator=(const SemanticAnalyzer&) = delete;

    std::ofstream& error(int line, int pos) {
        errorCount++;
        out << "[—емантическа€ ошибка] —трока " << line << ", ѕозици€ " << pos << ": ";
        return out;
    }

    static const char* typeName(VarType t) {
        if (t == TYPE_INT) return "int";
        if (t == TYPE_CHAR) return "char";
        return "?";
    }

    VarType typeOf(const ParseNode* typeNode) const {
        return (typeNode->children[0]->lexeme == "int") ? TYPE_INT : TYPE_CHAR;
    }

    const ParseNode* idLeaf(const ParseNode* idNode) const { return idNode->children[0]; }

    void analyzeBegin(const ParseNode* begin) {
        funcType = typeOf(begin->children[0]);
        funcName = idLeaf(begin->children[1]->children[0])->lexeme;
    }

    void analyzeDescr(const ParseNode* d) {
        VarType t = typeOf(d->children[0]);
        const ParseNode* vl = d->children[1];
        while (vl) { 
            const ParseNode* leaf = idLeaf(vl->children[0]);
            const Symbol* old = symbols.find(leaf->lexeme); 
            if (old) {
                error(leaf->line, leaf->pos) << "повторное объ€вление переменной '"
                    << leaf->lexeme.c_str() << "' (первое объ€вление: строка "
                    << old->line << ", позици€ " << old->pos << ")\n";
            }
            else {
                symbols.add(leaf->lexeme, t, leaf->line, leaf->pos);
            }
            vl = (vl->childCount == 3) ? vl->children[2] : nullptr;
        }
    }

    void analyzeDescriptions(const ParseNode* descs) {
        const ParseNode* node = descs;
        while (node) {
            analyzeDescr(node->children[0]);
            node = (node->childCount > 1) ? node->children[1] : nullptr;
        }
    }

    VarType analyzeSimpleNum(const ParseNode* s) {
        const ParseNode* c = s->children[0];
        if (c->name == "Id") {
            const ParseNode* leaf = idLeaf(c);
            const Symbol* sym = symbols.find(leaf->lexeme);
            if (!sym) {
                error(leaf->line, leaf->pos) << "переменна€ '" << leaf->lexeme.c_str()
                    << "' не объ€влена\n";
                return TYPE_UNKNOWN;
            }
            if (sym->type != TYPE_INT) { 
                error(leaf->line, leaf->pos) << "переменна€ '" << leaf->lexeme.c_str()
                    << "' имеет тип " << typeName(sym->type)
                    << " и не может использоватьс€ в числовом выражении"
                    << " (не€вные преобразовани€ типов не допускаютс€)\n";
                return TYPE_UNKNOWN;
            }
            return TYPE_INT;
        }
        if (c->name == "Const") return TYPE_INT;
        return analyzeNumExpr(s->children[1]); 
    }

    VarType analyzeNumExpr(const ParseNode* e) {
        VarType result = TYPE_INT;
        const ParseNode* cur = e;
        if (analyzeSimpleNum(cur->children[0]) == TYPE_UNKNOWN) result = TYPE_UNKNOWN;
        while (cur->childCount == 3) { 
            cur = cur->children[2]; 
            if (analyzeSimpleNum(cur->children[0]) == TYPE_UNKNOWN) result = TYPE_UNKNOWN;
        }
        return result;
    }

    void analyzeOp(const ParseNode* op) {
        const ParseNode* leaf = idLeaf(op->children[0]); 
        const ParseNode* expr = op->children[2]; 

        VarType left = TYPE_UNKNOWN;
        const Symbol* sym = symbols.find(leaf->lexeme); 
        if (!sym) {
            error(leaf->line, leaf->pos) << "переменна€ '" << leaf->lexeme.c_str()
                << "' не объ€влена\n";
        }
        else left = sym->type; 

        VarType right = (expr->name == "NumExpr") ? analyzeNumExpr(expr) : TYPE_CHAR; 

        if (left != TYPE_UNKNOWN && right != TYPE_UNKNOWN && left != right) {
            error(leaf->line, leaf->pos) << "несовместимые типы в присваивании: переменна€ '"
                << leaf->lexeme.c_str() << "' имеет тип " << typeName(left)
                << ", а выражение справа - тип " << typeName(right)
                << " (не€вные преобразовани€ типов не допускаютс€)\n";
        }
    }

    void analyzeOperators(const ParseNode* ops) {
        const ParseNode* node = ops;
        while (node) {
            analyzeOp(node->children[0]);
            node = (node->childCount > 1) ? node->children[1] : nullptr;
        }
    }

    void analyzeEnd(const ParseNode* end) {
        const ParseNode* leaf = idLeaf(end->children[1]);
        const Symbol* sym = symbols.find(leaf->lexeme);
        if (!sym) {
            error(leaf->line, leaf->pos) << "переменна€ '" << leaf->lexeme.c_str()
                << "' в операторе return не объ€влена\n";
        }
        else if (sym->type != funcType) {
            error(leaf->line, leaf->pos) << "тип возвращаемого значени€ '" << leaf->lexeme.c_str()
                << "' (" << typeName(sym->type) << ") не соответствует типу функции '"
                << funcName.c_str() << "' (" << typeName(funcType) << ")\n";
        }
    }

    void emit(const char* tok) {
        if (!lineStart) *post << ' ';
        *post << tok;
        lineStart = false;
    }
    void endLine() {
        *post << '\n';
        lineStart = true;
    }

    void postSimpleNum(const ParseNode* s) {
        const ParseNode* c = s->children[0];
        if (c->name == "Id") emit(idLeaf(c)->lexeme.c_str());
        else if (c->name == "Const") emit(c->children[0]->lexeme.c_str());
        else postNumExpr(s->children[1]); 
    }

    void postNumExpr(const ParseNode* e) {
        const ParseNode* cur = e;
        postSimpleNum(cur->children[0]);
        while (cur->childCount == 3) {
            const ParseNode* opNode = cur->children[1];
            cur = cur->children[2];
            postSimpleNum(cur->children[0]);
            emit(opNode->lexeme.c_str());
        }
    }
     
    void postStringExpr(const ParseNode* e) {
        const ParseNode* cur = e;
        emit(cur->children[0]->children[0]->lexeme.c_str());
        while (cur->childCount == 3) {
            const ParseNode* opNode = cur->children[1];
            cur = cur->children[2];
            emit(cur->children[0]->children[0]->lexeme.c_str());
            emit(opNode->lexeme.c_str());
        }
    }

    void postDescr(const ParseNode* d) {
        const ParseNode* vl = d->children[1];
        while (vl) {
            emit(idLeaf(vl->children[0])->lexeme.c_str());
            vl = (vl->childCount == 3) ? vl->children[2] : nullptr;
        }
        emit(d->children[0]->children[0]->lexeme.c_str()); 
        emit("DECL");
        endLine();
    }

    void postOp(const ParseNode* op) {
        const ParseNode* expr = op->children[2];
        emit(idLeaf(op->children[0])->lexeme.c_str());
        if (expr->name == "NumExpr") postNumExpr(expr);
        else postStringExpr(expr);
        emit("=");
        endLine();
    }

public:
    SemanticAnalyzer(std::ofstream& o)
        : out(o), errorCount(0), funcType(TYPE_UNKNOWN), post(nullptr), lineStart(true) {
    }

    void analyze(const ParseNode* root) {
        if (!root || root->childCount != 4) return;
        analyzeBegin(root->children[0]);
        analyzeDescriptions(root->children[1]);
        analyzeOperators(root->children[2]);
        analyzeEnd(root->children[3]);
    }

    int getErrorCount() const { return errorCount; }

    void printPostfix(const ParseNode* root, std::ofstream& o) {
        if (!root || root->childCount != 4) return;
        post = &o;
        lineStart = true;

        const ParseNode* begin = root->children[0]; 
        emit(idLeaf(begin->children[1]->children[0])->lexeme.c_str());
        emit(begin->children[0]->children[0]->lexeme.c_str());
        emit("FUNC_BEGIN");
        endLine();

        const ParseNode* node = root->children[1]; 
        while (node) {
            postDescr(node->children[0]);
            node = (node->childCount > 1) ? node->children[1] : nullptr;
        }

        node = root->children[2]; 
        while (node) {
            postOp(node->children[0]);
            node = (node->childCount > 1) ? node->children[1] : nullptr;
        }

        emit(idLeaf(root->children[3]->children[1])->lexeme.c_str());
        emit("RETURN");
        endLine();
        emit("FUNC_END");
        endLine();
        post = nullptr;
    }
};

