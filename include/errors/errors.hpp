#pragma once

#include <stdexcept>

class LexerError : public std::runtime_error { //наследование. все публичные члены класса runtime_error остаются публичными в наследнике LexerError
public:
    using std::runtime_error::runtime_error; //наследование конструктора 
};

class ParserError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class VichislitError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
