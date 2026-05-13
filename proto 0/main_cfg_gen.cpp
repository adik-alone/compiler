#include "reader.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "cfg_generator.hpp"
#include "riscv_backend.hpp"

int main(int argc, char** argv){
    if (argc < 2){
        std::cerr << "Usage: compiler <file>\n";
        return 1;
    }

    try {
        std::string source = readFile(argv[1]);

        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        Parser parser(tokens);
        auto program = parser.parseProgram();
        std::cout << "Parsing successful\n";
        std::cout << "\n";

        CFGGenerator irgen;

        irgen.generate(program);
        irgen.print();

        RISCVBackend backend;

        std::cout << "\n";
        std::cout << "\n";
        std::cout << "\n";
        std::cout << "\n";
        std::cout << "asm: \n";

        backend.generate(irgen.getCFG());

    }
    
    catch(const std::exception& e) {
        std::cerr
        << "Error: "
        << e.what()
        << "\n";

        return 1; 
    }
    return 0;
}