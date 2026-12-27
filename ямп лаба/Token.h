#pragma once

#include "MyString.h"

struct Token {
    MyString type;     
    MyString lexeme;    
    int line;          
    int pos;            
    int hashIndex;     
    bool isEOF;         
    bool isError;       
};
