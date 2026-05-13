#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <stdexcept>


struct Symbol {
    std::string name;
};



class SymbolTable {
public:
    SymbolTable(){
        pushScope();
    }


    //
    //  Scopes
    //
    void pushScope(){
        scopes.emplace_back();
    }

    void popScope(){
        if (scopes.empty()){
            throw std::runtime_error(
                "No scope to pop"
            );
        }
        scopes.pop_back();
    }

    //
    //  Symbols
    //

    void declare(const std::string& name){
        auto& symbols = scopes.back();

        if (symbols.count(name)){
            throw std::runtime_error(
                "Variable already declare in the scope: " + name
            );
        }
        symbols[name] = {name};
    }

    void require(
        const std::string& name
    ) const {
        if (!exists(name)){
            throw std::runtime_error(
                "Undefined variable: " + name
            );
        }

    }

    bool exists(const std::string& name) const {
        for (
            auto it = scopes.rbegin()
            ; it != scopes.rend()
            ; ++it){
                if (it->count(name)){
                    return true;
                }
            }
        return false;
    }

private:
    using Scope = std::unordered_map<std::string, Symbol>;
    // std::unordered_map<std::string
                    // , Symbol> symbols;
    
    std::vector<Scope> scopes;

};