#pragma once

#include <cctype>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

enum class DslTokenType {
    ARCH,
    WORD_SIZE,
    REGISTERS,
    INSTRUCTION,
    OPERANDS,
    TEMPLATE,
    MATCH,
    CALLING_CONVENTION,
    ARGS,
    RETURN,
    STACK_POINTER,
    RETURN_ADDRESS,

    IDENTIFIER,
    STRING,
    NUMBER,

    LBRACE,
    RBRACE,
    LPAREN,
    RPAREN,
    COMMA,
    ARROW,

    END_OF_FILE,
    INVALID
};

struct DslToken {
    DslTokenType type;
    std::string text;
    int line;
    int column;
};

class DslLexer {
public:
    explicit DslLexer(const std::string& source)
        : source(source) {}

    std::vector<DslToken> tokenize() {
        std::vector<DslToken> tokens;

        while (!isAtEnd()) {
            skipWhitespaceAndComments();

            if (isAtEnd()) {
                break;
            }

            int tokenLine = line;
            int tokenColumn = column;
            char c = peek();

            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                tokens.push_back(identifier(tokenLine, tokenColumn));
                continue;
            }

            if (std::isdigit(static_cast<unsigned char>(c))) {
                tokens.push_back(number(tokenLine, tokenColumn));
                continue;
            }

            if (c == '"') {
                tokens.push_back(stringLiteral(tokenLine, tokenColumn));
                continue;
            }

            advance();

            switch (c) {
                case '{':
                    tokens.push_back({DslTokenType::LBRACE, "{", tokenLine, tokenColumn});
                    break;

                case '}':
                    tokens.push_back({DslTokenType::RBRACE, "}", tokenLine, tokenColumn});
                    break;

                case '(':
                    tokens.push_back({DslTokenType::LPAREN, "(", tokenLine, tokenColumn});
                    break;

                case ')':
                    tokens.push_back({DslTokenType::RPAREN, ")", tokenLine, tokenColumn});
                    break;

                case ',':
                    tokens.push_back({DslTokenType::COMMA, ",", tokenLine, tokenColumn});
                    break;

                case '-':
                    if (!isAtEnd() && peek() == '>') {
                        advance();
                        tokens.push_back({DslTokenType::ARROW, "->", tokenLine, tokenColumn});
                    } else {
                        tokens.push_back({DslTokenType::INVALID, std::string(1, c), tokenLine, tokenColumn});
                    }
                    break;

                default:
                    tokens.push_back({DslTokenType::INVALID, std::string(1, c), tokenLine, tokenColumn});
                    break;
            }
        }

        tokens.push_back({DslTokenType::END_OF_FILE, "", line, column});
        return tokens;
    }

private:
    char peek() const {
        if (isAtEnd()) {
            return '\0';
        }

        return source[position];
    }

    char peekNext() const {
        if (position + 1 >= source.size()) {
            return '\0';
        }

        return source[position + 1];
    }

    char advance() {
        char c = source[position++];

        if (c == '\n') {
            ++line;
            column = 1;
        } else {
            ++column;
        }

        return c;
    }

    bool isAtEnd() const {
        return position >= source.size();
    }

    void skipWhitespaceAndComments() {
        while (!isAtEnd()) {
            char c = peek();

            if (std::isspace(static_cast<unsigned char>(c))) {
                advance();
                continue;
            }

            if (c == '/' && peekNext() == '/') {
                while (!isAtEnd() && peek() != '\n') {
                    advance();
                }
                continue;
            }

            if (c == '#') {
                while (!isAtEnd() && peek() != '\n') {
                    advance();
                }
                continue;
            }

            break;
        }
    }

    DslToken identifier(int tokenLine, int tokenColumn) {
        size_t start = position;

        while (!isAtEnd() &&
               (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
            advance();
        }

        std::string text = source.substr(start, position - start);

        auto it = keywords.find(text);
        if (it != keywords.end()) {
            return {it->second, text, tokenLine, tokenColumn};
        }

        return {DslTokenType::IDENTIFIER, text, tokenLine, tokenColumn};
    }

    DslToken number(int tokenLine, int tokenColumn) {
        size_t start = position;

        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
            advance();
        }

        return {
            DslTokenType::NUMBER,
            source.substr(start, position - start),
            tokenLine,
            tokenColumn
        };
    }

    DslToken stringLiteral(int tokenLine, int tokenColumn) {
        advance();

        std::string value;

        while (!isAtEnd() && peek() != '"') {
            char c = advance();

            if (c == '\n') {
                throw std::runtime_error(
                    location(tokenLine, tokenColumn) +
                    "DSL error: unterminated string literal"
                );
            }

            value.push_back(c);
        }

        if (isAtEnd()) {
            throw std::runtime_error(
                location(tokenLine, tokenColumn) +
                "DSL error: unterminated string literal"
            );
        }

        advance();

        return {DslTokenType::STRING, value, tokenLine, tokenColumn};
    }

    std::string location(int tokenLine, int tokenColumn) const {
        return "line " + std::to_string(tokenLine) +
               ", column " + std::to_string(tokenColumn) + ": ";
    }

private:
    std::string source;
    size_t position = 0;
    int line = 1;
    int column = 1;

    const std::unordered_map<std::string, DslTokenType> keywords = {
        {"arch", DslTokenType::ARCH},
        {"word_size", DslTokenType::WORD_SIZE},
        {"registers", DslTokenType::REGISTERS},
        {"instruction", DslTokenType::INSTRUCTION},
        {"operands", DslTokenType::OPERANDS},
        {"template", DslTokenType::TEMPLATE},
        {"match", DslTokenType::MATCH},
        {"calling_convention", DslTokenType::CALLING_CONVENTION},
        {"args", DslTokenType::ARGS},
        {"return", DslTokenType::RETURN},
        {"stack_pointer", DslTokenType::STACK_POINTER},
        {"return_address", DslTokenType::RETURN_ADDRESS}
    };
};