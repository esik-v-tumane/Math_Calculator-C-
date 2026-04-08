#pragma once


#include <string>
#include "token.hpp"

class Klassnij_Lexer{
    size_t k; //текущ. позиция в строке
    size_t dlinStr;
    std::string stroka;

    public:
    Klassnij_Lexer(const std::string& s)
    : k(0),
    dlinStr(s.size()),
    stroka(s) {};

    Ya_Token next();


};
