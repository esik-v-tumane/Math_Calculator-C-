#pragma once

#include <string>
#include "tokenType.hpp"

struct Ya_Token {
    private:
    TokenType type;
    std::string text;
    double value;

    public:
    Ya_Token (TokenType new_type)
    : type(new_type),
    text(""),
    value(0.0)
    {}

    Ya_Token (TokenType new_type, std::string new_text)
    : type(new_type),   
    text(new_text),
    value(0.0) {}

    TokenType getType() const { return type; }
    const std::string& getText() const { return text; }

    std::string view() const {
        return text;
    }
};
