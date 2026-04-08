#include "parser/parser.hpp"
#include "errors/errors.hpp"
#include <set>

static const std::set<std::string> FUNKCII = {
    "sin", "cos", "tan", "asin", "acos", "atan", "exp", "log", "sqrt"
};

Parser::Parser(const std::string& term_vvod)
: lexer(term_vvod), 
current(lexer.next()) {}

void Parser::checkin(TokenType new_type, const std::string& ozhidaetsya){
    if (current.getType() != new_type){
        throw ParserError("ожидалось " + ozhidaetsya + ", найдено: '" + current.getText() + "'");
    }
    current = lexer.next();
}

std::unique_ptr<Node> Parser::parse(){
    auto result = parsSlozh();
    if (current.getType() != TokenType::End){
        throw ParserError("неожиданный токен: " + current.getText());
    }
    return result;
}

// + и - низший приоритет
std::unique_ptr<Node> Parser::parsSlozh(){
    auto left = parsUmnoz();

    while (current.getType() == TokenType::Plus || current.getType() == TokenType::Minus){
        char op = current.getText()[0];
        current = lexer.next();
        auto right = parsUmnoz();
        left = std::make_unique<BinarnOper>(op, std::move(left), std::move(right));
    }

    return left;
}

// умножение и деление
std::unique_ptr<Node> Parser::parsUmnoz(){
    auto left = parsUnarn();

    while (current.getType() == TokenType::Umnoz || current.getType() == TokenType::Del){
        char op = current.getText()[0];
        current = lexer.next();
        auto right = parsUnarn();
        left = std::make_unique<BinarnOper>(op, std::move(left), std::move(right));
    }

    return left;
}

// унарные + и -
std::unique_ptr<Node> Parser::parsUnarn(){
    if (current.getType() == TokenType::Plus){
        current = lexer.next();
        auto operand = parsUnarn();
        return std::make_unique<UnarnOper>('+', std::move(operand));
    }

    if (current.getType() == TokenType::Minus){
        current = lexer.next();
        auto operand = parsUnarn();
        return std::make_unique<UnarnOper>('-', std::move(operand));
    }

    return parsStep();
}

// степень 
std::unique_ptr<Node> Parser::parsStep(){
    auto base = parsOdnozeloe();

    if (current.getType() == TokenType::Stepen){
        current = lexer.next();
        auto exp = parsUnarn(); 
        return std::make_unique<BinarnOper>('^', std::move(base), std::move(exp));
    }

    return base;
}

// числа, переменные, функции  и скобки
std::unique_ptr<Node> Parser::parsOdnozeloe(){
    if (current.getType() == TokenType::Number){
        double znach = std::stod(current.getText());
        current = lexer.next();
        return std::make_unique<Number>(znach);
    }

    if (current.getType() == TokenType::Identifikator){
        std::string name = current.getText();
        current = lexer.next();

        if (FUNKCII.count(name)){
            checkin(TokenType::LSkob, "'('");
            auto arg = parsSlozh();
            checkin(TokenType::RSkob, "')'");
            return std::make_unique<Function>(name, std::move(arg));
        }

        return std::make_unique<Peremen>(name);
    }

    {
        TokenType openType = current.getType();
        if (openType == TokenType::LSkob || openType == TokenType::LBracket || openType == TokenType::LBrace){
            TokenType closeType;
            std::string closeStr;
            if (openType == TokenType::LSkob)     { closeType = TokenType::RSkob;    closeStr = "')'"; }
            else if (openType == TokenType::LBracket) { closeType = TokenType::RBracket; closeStr = "']'"; }
            else                                  { closeType = TokenType::RBrace;   closeStr = "'}'"; }

            current = lexer.next();
            auto result = parsSlozh();
            checkin(closeType, closeStr);
            return result;
        }
    }

    throw ParserError("ожидалось число, переменная или '(', '[', '{', найдено: '" + current.getText() + "'");
}
