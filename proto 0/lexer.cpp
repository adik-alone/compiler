#include "lexer.hpp"

#include <cctype>

Lexer::Lexer(const std::string& source)
    : source(source) {}

char Lexer::peek() const {
    if (isAtEnd())
        return '\0';

    return source[position];
}

char Lexer::advance(){
    return source[position++];
}

bool Lexer::isAtEnd() const {
    return position >= source.size();
}

void Lexer::skipWhitespace(){
    // std::cout << "sW" << "\n";
    int i = 0;
    while(!isAtEnd() && (std::isspace(peek()))){
        advance();
    }
}

Token Lexer::identifier(int pos){
    size_t start = position;

    while(!isAtEnd() &&
        (std::isalnum(peek()) || peek() == '_')) {
            advance();
        }

    std::string text = source.substr(start, position - start);

    auto it = keywords.find(text);

    if (it != keywords.end()){
        return {it->second, text, pos};
    }

    return {TokenType::IDENTIFIER, text, pos};
}

Token Lexer::number(int pos){
    size_t start = position;

    while(!isAtEnd() && std::isdigit(peek()))
        advance();

    std::string text = source.substr(start, position - start);

    return {TokenType::NUMBER, text, pos};
}

std::vector<Token> Lexer::tokenize(){
    std::vector<Token> tokens;

    int i = 0;
    while (!isAtEnd()){
        i++;
        
        skipWhitespace();

        if (isAtEnd())
            break;

        char c = peek();

        //identifier / keywords
        if (std::isalpha(c) || c == '_') {
            tokens.push_back(identifier(i));
            continue;
        }

        //numbers 
        if (std::isdigit(c)){
            tokens.push_back(number(i));
            continue;
        }

        advance();

        switch(c){
            case '+':
                tokens.push_back({TokenType::PLUS, "+", i});
                break;
            case '-':
                tokens.push_back({TokenType::MINUS, "-", i});
                break;
            case '*':
                tokens.push_back({TokenType::STAR, "*", i});
                break;
            case '/':
                tokens.push_back({TokenType::SLASH, "/", i});
                break;
            case '=':
                if (!isAtEnd() && peek() == '='){
                    advance();
                    tokens.push_back({TokenType::CMP_EQUAL, "==", i});
                }else{
                    tokens.push_back({TokenType::EQUAL, "=", i});
                }
                break;
            case '(':
                tokens.push_back({TokenType::LPAREN, "(", i});
                break;
            case ')':
                tokens.push_back({TokenType::RPAREN, ")", i});
                break;
            case '{':
                tokens.push_back({TokenType::LBRACE, "{", i});
                break;
            case '}':
                tokens.push_back({TokenType::RBRACE, "}", i});
                break;
            case ';':
                tokens.push_back({TokenType::SEMICOLON, ";", i});
                break;
            case ',':
                tokens.push_back({TokenType::COMMA, ",", i});
                break;
            case '<':
                tokens.push_back({TokenType::CMP_LESS, "<", i});
                break;
            default:
                tokens.push_back({TokenType::INVALID
                                , std::string(1, c), i});
                break;
        }
    }
    tokens.push_back({TokenType::END_OF_FILE, "", i});
    return tokens;

}