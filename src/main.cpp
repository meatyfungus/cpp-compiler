/*
 * Simple C Compiler - Main Entry Point
 *
 * This started as a weekend project to understand how compilers work.
 * Supports a subset of C: functions, if/else, while, for, basic arithmetic.
 *
 * TODO: add proper error recovery instead of just bailing out
 * TODO: implement type checking (currently everything is int)
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include "lexer.hpp"
#include "parser.hpp"
#include "codegen.hpp"

std::string readFile(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Cannot open file: " + path);

    // probably not the most efficient way but it works
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void writeFile(const std::string &path, const std::string &content)
{
    std::ofstream file(path);
    if (!file)
        throw std::runtime_error("Cannot write file: " + path);
    file << content;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <source.c> [-o output]\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = "output.s";

    // simple arg parsing - should probably use getopt but this works for now
    for (int i = 2; i < argc; i++)
    {
        if (std::string(argv[i]) == "-o" && i + 1 < argc)
        {
            outputPath = argv[++i];
        }
    }

    try
    {
        std::string source = readFile(inputPath);

        // Phase 1: Lexing - break source into tokens
        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        // Phase 2: Parsing - build the AST
        Parser parser(tokens);
        auto ast = parser.parse();

        // Phase 3: Code gen - emit x86-64 assembly
        // might add an IR phase later for optimization
        X86CodeGen codegen;
        std::string assembly = codegen.generate(*ast);

        writeFile(outputPath, assembly);
        std::cout << "Compiled successfully: " << outputPath << "\n";

        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
