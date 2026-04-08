#include "lexer/lexer.hpp"
#include "errors/errors.hpp"
#include <cctype> 


Ya_Token Klassnij_Lexer::next(){
    while (k < dlinStr && isspace((unsigned char)stroka[k])){
        k++;
    }    
    
    if (k >= dlinStr){
        return Ya_Token(TokenType::End);
    }

    if(isdigit((unsigned char)stroka[k])){
        std::string tekNumber = "";

        while ( (k < dlinStr) && (isdigit((unsigned char)stroka[k])) ){
            tekNumber += stroka[k];
            k++;
        }

        if (tekNumber.size() > 1 && tekNumber[0] == '0'){
            throw LexerError("ведущие нули запрещены!");
        }

        if((k < dlinStr) && (stroka[k] == '.')){ //нашли точку
            tekNumber += stroka[k];
            k++;

            if ( (k >= dlinStr) || !isdigit((unsigned char)stroka[k]) ){
                throw LexerError("после точки должно стоять число");
            }

            while ( (k < dlinStr) && (isdigit((unsigned char)stroka[k])) ){
                tekNumber += stroka[k];
                k++;
            }
        }

        // научная запись e/E 
        if ( (k < dlinStr) && (stroka[k] == 'e' || stroka[k] == 'E') ){
            tekNumber += stroka[k];
            k++;

            if ( (k < dlinStr) && (stroka[k] == '+' || stroka[k] == '-') ){
                tekNumber += stroka[k];
                k++;
            }

            if ( (k >= dlinStr) || !isdigit((unsigned char)stroka[k]) ){
                throw LexerError("после 'e' в экспоненте должны стоять цифры");
            }

            while ( (k < dlinStr) && (isdigit((unsigned char)stroka[k])) ){
                tekNumber += stroka[k];
                k++;
            }
        }

        if ( (k < dlinStr) && ((isalpha((unsigned char)stroka[k])) || stroka[k] == '_') ){
            throw LexerError("после числа не может стоять буква или _");
        }


        return Ya_Token { TokenType::Number, tekNumber};
    }

    else if (isalpha((unsigned char)stroka[k]) || stroka[k] == '_'){
        std::string word = "";
        while ( (k < dlinStr) && (isalpha((unsigned char)stroka[k]) || isdigit((unsigned char)stroka[k]) || stroka[k] == '_') ){
            word += (char)tolower((unsigned char)stroka[k]);
            k++;
        }
        return Ya_Token {TokenType::Identifikator, word};
    }

    else if (stroka[k] == '+' ){
        k++;
        return Ya_Token {TokenType::Plus, "+"};
    }

    else if (stroka[k] == '-'){
        k++;
        return Ya_Token {TokenType::Minus, "-"};
    }

    else if (stroka[k] == '*'){
        k++;
        return Ya_Token {TokenType::Umnoz, "*"};
    }

    else if (stroka[k] == '/'){
        k++;
        return Ya_Token{ TokenType::Del, "/"};
    }

    else if (stroka[k] == '('){
        k++;
        return Ya_Token{ TokenType::LSkob, "("};
    }

    else if (stroka[k] == ')'){
        k++;
        return Ya_Token{ TokenType::RSkob, ")"};
    }

    else if (stroka[k] == '^'){
        k++;
        return Ya_Token{ TokenType::Stepen, "^"};
    }

    else if (stroka[k] == '['){
        k++;
        return Ya_Token{ TokenType::LBracket, "["};
    }

    else if (stroka[k] == ']'){
        k++;
        return Ya_Token{ TokenType::RBracket, "]"};
    }

    else if (stroka[k] == '{'){
        k++;
        return Ya_Token{ TokenType::LBrace, "{"};
    }

    else if (stroka[k] == '}'){
        k++;
        return Ya_Token{ TokenType::RBrace, "}"};
    }

    else { throw LexerError(std::string("недопустимый символ: '") + stroka[k] + "'");}

}
