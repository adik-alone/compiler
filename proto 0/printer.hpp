#pragma once

#include "cfg_ir.hpp"
#include "dsl/dsl_ast.hpp"
#include "target_backend.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

void writeAssemblyToFile(
    CFG& cfg,
    const ArchitectureDescription& architecture,
    const std::string& outputPath
) {
    std::string path = outputPath + ".asm";
    std::ofstream out(path);

    if (!out.is_open()) {
        throw std::runtime_error(
            "output error: cannot open file '" + outputPath + "'"
        );
    }

    out << "# Generated assembly\n";
    out << "# Target architecture: " << architecture.name << "\n\n";

    TargetBackend backend(architecture);
    backend.generate(cfg, out);

    if (!out.good()) {
        throw std::runtime_error(
            "output error: failed to write file '" + outputPath + "'"
        );
    }
}