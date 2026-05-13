#include "reader.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "cfg_generator.hpp"
#include "dsl/dsl_parser.hpp"
#include "target_backend.hpp"
#include "printer.hpp"

#include <iostream>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: compiler <source.lang> <arch.dsl>\n";
        return 1;
    }

    try {
        std::string source = readFile(argv[1]);

        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        Parser parser(tokens);
        auto program = parser.parseProgram();

        CFGGenerator irgen;
        irgen.generate(program);

        std::cout << "IR/CFG:\n";
        irgen.print();

        std::string archSource = readFile(argv[2]);
        ArchitectureDescription architecture = parseArchitectureDescription(archSource);

        TargetBackend backend(architecture);

        std::cout << "\nasm for architecture '" << architecture.name << "':\n";

        backend.generate(irgen.getCFG());

        writeAssemblyToFile(irgen.getCFG(), architecture, argv[1]);

        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}