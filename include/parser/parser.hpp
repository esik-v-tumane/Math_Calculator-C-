#include "lexer/lexer.hpp"
#include "parser/usel.hpp"

class Parser {
    Klassnij_Lexer lexer;
    Ya_Token current; // текущ токен

    void checkin(TokenType new_type, const std::string& ozhidaetsya); //проверяет тип текущего токена

    std::unique_ptr<Node> parsSlozh();
    std::unique_ptr<Node> parsUmnoz();
    std::unique_ptr<Node> parsStep();
    std::unique_ptr<Node> parsUnarn();
    std::unique_ptr<Node> parsOdnozeloe();


    public:
    Parser(const std::string& term_vvod);
    std::unique_ptr<Node> parse();


};
