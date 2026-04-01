# C Compiler in C++

A simple C compiler that generates x86-64 assembly, built from scratch to understand how compilers work.

## Features

- **Lexer**: Tokenizes source into ~25 token types
- **Parser**: Recursive descent, produces AST
- **CodeGen**: Direct x86-64 Intel syntax (System V ABI)

Supports:

- Functions (up to 6 params via registers)
- Control flow: if/else, while, for
- Arithmetic, comparison, logical operators
- Recursion (factorial, fibonacci work)

## Build & Run

```bash
make
./ccompiler test.c -o test.s
gcc test.s -o test
./test
echo $?  # prints return value
```

## Example

```c
int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    return factorial(5);  // returns 120
}
```

## Architecture

```
Source → [Lexer] → Tokens → [Parser] → AST → [CodeGen] → x86-64 Assembly
```

## What I'd Improve

- Add LLVM IR backend for portability
- Implement register allocation (currently stack-based)
- Add type checking phase
