#pragma once

#include <string>
#include <vector>
#include <unordered_map>

enum class TokenType {
    // keywords
    INT,
    RETURN,

    // identifiers + literals
    IDENTIFIER,
    NUMBER,

    // operators
    PLUS,
    MINUS,
    STAR,
    SLASH,
    EQUAL,

    //punctuation
    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,
    SEMICOLON,
    COMMA,

    //branches
    IF,
    ELSE,

    // compare
    CMP_LESS,
    CMP_EQUAL,

    // cycle
    WHILE,

    DEF,
    END_OF_FILE,
    INVALID
};

struct Token {
    TokenType type;
    std::string text;

    int pos;
};

class Lexer {
public:
    explicit Lexer(const std::string& source);

    std::vector<Token> tokenize();

private:
    char peek() const;
    char advance();
    bool isAtEnd() const;

    void skipWhitespace();

    Token identifier(int);
    Token number(int);

private:
    std::string source;
    size_t position = 0;

    std::unordered_map<std::string, TokenType> keywords{
        {"int", TokenType::INT},
        {"return", TokenType::RETURN},
        {"if", TokenType::IF},
        {"else", TokenType::ELSE},
        {"while", TokenType::WHILE},
        {"def:", TokenType::DEF}
    };
};