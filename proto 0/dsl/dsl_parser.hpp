#pragma once

#include "dsl_ast.hpp"
#include "dsl_lexer.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

class DslParser {
public:
    explicit DslParser(const std::vector<DslToken>& tokens)
        : tokens(tokens) {}

    ArchitectureDescription parse() {
        ArchitectureDescription arch;

        consume(DslTokenType::ARCH, "expected 'arch'");
        arch.name = consume(DslTokenType::IDENTIFIER, "expected architecture name").text;
        consume(DslTokenType::LBRACE, "expected '{' after architecture name");

        while (!check(DslTokenType::RBRACE) && !check(DslTokenType::END_OF_FILE)) {
            if (match(DslTokenType::WORD_SIZE)) {
                parseWordSize(arch);
            } else if (match(DslTokenType::REGISTERS)) {
                parseRegisters(arch);
            } else if (match(DslTokenType::INSTRUCTION)) {
                parseInstruction(arch);
            } else if (match(DslTokenType::MATCH)) {
                parseMatchRule(arch);
            } else if (match(DslTokenType::CALLING_CONVENTION)) {
                parseCallingConvention(arch);
            } else {
                error("unexpected token '" + peek().text + "' in architecture description");
            }
        }

        consume(DslTokenType::RBRACE, "expected '}' at the end of architecture description");
        consume(DslTokenType::END_OF_FILE, "unexpected tokens after architecture description");

        validate(arch);
        return arch;
    }

private:
    void parseWordSize(ArchitectureDescription& arch) {
        DslToken sizeToken = consume(DslTokenType::NUMBER, "expected number after 'word_size'");
        arch.wordSize = std::stoi(sizeToken.text);

        if (arch.wordSize <= 0) {
            errorAt(sizeToken, "word_size must be positive");
        }
    }

    void parseRegisters(ArchitectureDescription& arch) {
        consume(DslTokenType::LBRACE, "expected '{' after 'registers'");

        while (!check(DslTokenType::RBRACE) && !check(DslTokenType::END_OF_FILE)) {
            DslToken nameToken = consume(DslTokenType::IDENTIFIER, "expected register name");

            RegisterInfo info;
            info.name = nameToken.text;

            int declarationLine = nameToken.line;

            while (check(DslTokenType::IDENTIFIER) && peek().line == declarationLine) {
                info.roles.push_back(advance().text);
            }

            if (info.roles.empty()) {
                errorAt(nameToken, "register '" + info.name + "' must have at least one role");
            }

            if (arch.registers.count(info.name)) {
                errorAt(nameToken, "duplicate register '" + info.name + "'");
            }

            arch.registerOrder.push_back(info.name);
            arch.registers[info.name] = std::move(info);
        }

        consume(DslTokenType::RBRACE, "expected '}' after registers section");
    }

    void parseInstruction(ArchitectureDescription& arch) {
        DslToken nameToken = consume(DslTokenType::IDENTIFIER, "expected instruction name");

        InstructionInfo info;
        info.name = nameToken.text;

        consume(DslTokenType::LBRACE, "expected '{' after instruction name");

        bool hasOperands = false;

        while (!check(DslTokenType::RBRACE) && !check(DslTokenType::END_OF_FILE)) {
            if (match(DslTokenType::OPERANDS)) {
                if (hasOperands) {
                    error("duplicate operands section in instruction '" + info.name + "'");
                }

                hasOperands = true;
                info.operands = parseIdentifierListOnLine(previous().line);
            } else if (match(DslTokenType::TEMPLATE)) {
                DslToken templ = consume(DslTokenType::STRING, "expected string after 'template'");
                info.templates.push_back(templ.text);
            } else {
                error("unexpected token '" + peek().text +
                      "' in instruction '" + info.name + "'");
            }
        }

        consume(DslTokenType::RBRACE, "expected '}' after instruction");

        if (!hasOperands) {
            errorAt(nameToken, "instruction '" + info.name + "' must contain operands section");
        }

        if (info.templates.empty()) {
            errorAt(nameToken, "instruction '" + info.name +
                              "' must contain at least one template");
        }

        if (arch.instructions.count(info.name)) {
            errorAt(nameToken, "duplicate instruction '" + info.name + "'");
        }

        arch.instructions[info.name] = std::move(info);
    }

    void parseMatchRule(ArchitectureDescription& arch) {
        DslToken irToken = consume(DslTokenType::IDENTIFIER, "expected IR operation after 'match'");
        consume(DslTokenType::ARROW, "expected '->' in match rule");

        DslToken instructionToken =
            consume(DslTokenType::IDENTIFIER, "expected instruction name in match rule");

        consume(DslTokenType::LPAREN, "expected '(' after instruction name in match rule");

        MatchRule rule;
        rule.irOp = irToken.text;
        rule.instruction = instructionToken.text;

        if (!check(DslTokenType::RPAREN)) {
            rule.operandMapping = parseIdentifierListUntil(DslTokenType::RPAREN);
        }

        consume(DslTokenType::RPAREN, "expected ')' after match operands");

        if (arch.rules.count(rule.irOp)) {
            errorAt(irToken, "duplicate match rule for IR operation '" + rule.irOp + "'");
        }

        arch.rules[rule.irOp] = std::move(rule);
    }

    void parseCallingConvention(ArchitectureDescription& arch) {
        consume(DslTokenType::LBRACE, "expected '{' after 'calling_convention'");

        while (!check(DslTokenType::RBRACE) && !check(DslTokenType::END_OF_FILE)) {
            if (match(DslTokenType::ARGS)) {
                arch.callingConvention.argRegisters = parseIdentifierListOnLine(previous().line);
            } else if (match(DslTokenType::RETURN)) {
                arch.callingConvention.returnRegister =
                    consume(DslTokenType::IDENTIFIER, "expected return register").text;
            } else if (match(DslTokenType::STACK_POINTER)) {
                arch.callingConvention.stackPointer =
                    consume(DslTokenType::IDENTIFIER, "expected stack pointer register").text;
            } else if (match(DslTokenType::RETURN_ADDRESS)) {
                arch.callingConvention.returnAddress =
                    consume(DslTokenType::IDENTIFIER, "expected return address register").text;
            } else {
                error("unexpected token '" + peek().text + "' in calling_convention");
            }
        }

        consume(DslTokenType::RBRACE, "expected '}' after calling_convention");
    }

    std::vector<std::string> parseIdentifierListOnLine(int line) {
        std::vector<std::string> result;

        while (check(DslTokenType::IDENTIFIER) && peek().line == line) {
            result.push_back(advance().text);

            if (check(DslTokenType::COMMA) && peek().line == line) {
                advance();
            } else if (check(DslTokenType::IDENTIFIER) && peek().line == line) {
                continue;
            } else {
                break;
            }
        }

        return result;
    }

    std::vector<std::string> parseIdentifierListUntil(DslTokenType endToken) {
        std::vector<std::string> result;

        while (!check(endToken) && !check(DslTokenType::END_OF_FILE)) {
            result.push_back(
                consume(DslTokenType::IDENTIFIER, "expected identifier in list").text
            );

            if (!match(DslTokenType::COMMA)) {
                break;
            }
        }

        return result;
    }

    void validate(const ArchitectureDescription& arch) const {
        if (arch.name.empty()) {
            throw std::runtime_error("DSL error: architecture name is empty");
        }

        if (arch.wordSize <= 0) {
            throw std::runtime_error("DSL error: word_size must be positive");
        }

        if (arch.tempRegisters().empty()) {
            throw std::runtime_error(
                "DSL error: at least one register with role 'temp' is required"
            );
        }

        validateRegisterReference(arch, arch.callingConvention.returnRegister, "return register");
        validateRegisterReference(arch, arch.callingConvention.stackPointer, "stack pointer");
        validateRegisterReference(arch, arch.callingConvention.returnAddress,
                                  "return address register");

        for (const auto& reg : arch.callingConvention.argRegisters) {
            validateRegisterReference(arch, reg, "argument register");
        }

        const std::unordered_set<std::string> supportedIrOps = {
            "LoadConst",
            "Add",
            "Sub",
            "Mul",
            "Div",
            "Jump",
            "BranchIfZero",
            "CmpL",
            "CmpEQ",
            "Load",
            "Store",
            "Call",
            "Return"
        };

        for (const auto& [irOp, rule] : arch.rules) {
            if (!supportedIrOps.count(irOp)) {
                throw std::runtime_error(
                    "DSL error: unsupported IR operation in match rule: '" + irOp + "'"
                );
            }

            if (!arch.hasInstruction(rule.instruction)) {
                throw std::runtime_error(
                    "DSL error: match rule for '" + irOp +
                    "' refers to unknown instruction '" + rule.instruction + "'"
                );
            }

            const auto& instruction = arch.getInstruction(rule.instruction);

            if (instruction.operands.size() != rule.operandMapping.size()) {
                throw std::runtime_error(
                    "DSL error: match rule for '" + irOp +
                    "' has " + std::to_string(rule.operandMapping.size()) +
                    " operands, but instruction '" + rule.instruction +
                    "' expects " + std::to_string(instruction.operands.size())
                );
            }

            for (const auto& mapped : rule.operandMapping) {
                if (!isAllowedIrOperandName(mapped) && !arch.hasRegister(mapped)) {
                    throw std::runtime_error(
                        "DSL error: unknown operand '" + mapped +
                        "' in match rule for '" + irOp + "'"
                    );
                }
            }
        }

        for (const auto& [name, instruction] : arch.instructions) {
            validateInstructionTemplates(instruction);
        }
    }

    void validateRegisterReference(const ArchitectureDescription& arch,
                                   const std::string& reg,
                                   const std::string& role) const {
        if (reg.empty()) {
            throw std::runtime_error("DSL error: missing " + role + " in calling convention");
        }

        if (!arch.hasRegister(reg)) {
            throw std::runtime_error(
                "DSL error: unknown register '" + reg + "' used as " + role
            );
        }
    }

    bool isAllowedIrOperandName(const std::string& name) const {
        static const std::unordered_set<std::string> names = {
            "dst",
            "lhs",
            "rhs",
            "target",
            "targetFalse"
        };

        return names.count(name) != 0;
    }

    void validateInstructionTemplates(const InstructionInfo& instruction) const {
        std::unordered_set<std::string> declaredOperands(
            instruction.operands.begin(),
            instruction.operands.end()
        );

        for (const auto& templ : instruction.templates) {
            size_t pos = 0;

            while ((pos = templ.find('{', pos)) != std::string::npos) {
                size_t end = templ.find('}', pos + 1);

                if (end == std::string::npos) {
                    throw std::runtime_error(
                        "DSL error: unclosed placeholder in template of instruction '" +
                        instruction.name + "'"
                    );
                }

                std::string placeholder = templ.substr(pos + 1, end - pos - 1);

                if (!declaredOperands.count(placeholder)) {
                    throw std::runtime_error(
                        "DSL error: unknown placeholder '{" + placeholder +
                        "}' in template of instruction '" + instruction.name + "'"
                    );
                }

                pos = end + 1;
            }
        }
    }

private:
    const DslToken& peek() const {
        return tokens[position];
    }

    const DslToken& previous() const {
        return tokens[position - 1];
    }

    const DslToken& advance() {
        if (!check(DslTokenType::END_OF_FILE)) {
            ++position;
        }

        return tokens[position - 1];
    }

    bool check(DslTokenType type) const {
        return tokens[position].type == type;
    }

    bool match(DslTokenType type) {
        if (check(type)) {
            advance();
            return true;
        }

        return false;
    }

    DslToken consume(DslTokenType type, const std::string& message) {
        if (!check(type)) {
            error(message);
        }

        return advance();
    }

    [[noreturn]] void error(const std::string& message) const {
        errorAt(peek(), message);
    }

    [[noreturn]] void errorAt(const DslToken& token, const std::string& message) const {
        throw std::runtime_error(
            "DSL error at line " + std::to_string(token.line) +
            ", column " + std::to_string(token.column) + ": " + message
        );
    }

private:
    const std::vector<DslToken>& tokens;
    size_t position = 0;
};

inline ArchitectureDescription parseArchitectureDescription(const std::string& source) {
    DslLexer lexer(source);
    auto tokens = lexer.tokenize();

    DslParser parser(tokens);
    return parser.parse();
}