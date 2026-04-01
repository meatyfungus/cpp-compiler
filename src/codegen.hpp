#pragma once
#include "ast.hpp"
#include <sstream>
#include <unordered_map>

class X86CodeGen : public ASTVisitor
{
public:
    std::string generate(ASTNode &ast)
    {
        ast.accept(*this);
        return output_.str();
    }

private:
    std::stringstream output_;
    std::unordered_map<std::string, int> localVars_;
    int stackOffset_ = 0;
    int labelCounter_ = 0;

    std::string newLabel(const std::string &prefix = "L")
    {
        return prefix + std::to_string(labelCounter_++);
    }

    int allocateLocal(const std::string &name)
    {
        stackOffset_ += 4;
        localVars_[name] = stackOffset_;
        return stackOffset_;
    }

    int getLocalOffset(const std::string &name)
    {
        return localVars_.at(name);
    }

    void emit(const std::string &line)
    {
        output_ << "    " << line << "\n";
    }

    void emitLabel(const std::string &label)
    {
        output_ << label << ":\n";
    }

    void visit(Program &node) override
    {
        output_ << ".intel_syntax noprefix\n";
        output_ << ".section .text\n";
        for (auto &func : node.functions)
        {
            func->accept(*this);
        }
    }

    void visit(Function &node) override
    {
        localVars_.clear();
        stackOffset_ = 0;

        output_ << ".globl " << node.name << "\n";
        output_ << node.name << ":\n";

        // Prologue
        emit("push rbp");
        emit("mov rbp, rsp");

        // Allocate space for params (passed in registers on x86-64)
        const char *argRegs[] = {"edi", "esi", "edx", "ecx", "r8d", "r9d"};
        for (size_t i = 0; i < node.params.size() && i < 6; i++)
        {
            int offset = allocateLocal(node.params[i].name);
            emit("sub rsp, 4");
            emit("mov DWORD PTR [rbp-" + std::to_string(offset) + "], " + argRegs[i]);
        }

        // Generate body
        node.body->accept(*this);

        // Default return 0 if no return statement
        emit("mov eax, 0");
        emit("mov rsp, rbp");
        emit("pop rbp");
        emit("ret");
        output_ << "\n";
    }

    void visit(Block &node) override
    {
        for (auto &stmt : node.statements)
        {
            stmt->accept(*this);
        }
    }

    void visit(ReturnStmt &node) override
    {
        if (node.expr)
        {
            node.expr->accept(*this);
        }
        else
        {
            emit("mov eax, 0");
        }
        emit("mov rsp, rbp");
        emit("pop rbp");
        emit("ret");
    }

    void visit(VarDecl &node) override
    {
        int offset = allocateLocal(node.name);
        emit("sub rsp, 4");
        if (node.init)
        {
            node.init->accept(*this);
            emit("mov DWORD PTR [rbp-" + std::to_string(offset) + "], eax");
        }
    }

    void visit(Assignment &node) override
    {
        node.value->accept(*this);
        int offset = getLocalOffset(node.name);
        emit("mov DWORD PTR [rbp-" + std::to_string(offset) + "], eax");
    }

    void visit(IfStmt &node) override
    {
        std::string elseLabel = newLabel("else");
        std::string endLabel = newLabel("endif");

        node.condition->accept(*this);
        emit("cmp eax, 0");
        emit("je " + (node.elseBranch ? elseLabel : endLabel));

        node.thenBranch->accept(*this);
        if (node.elseBranch)
        {
            emit("jmp " + endLabel);
            emitLabel(elseLabel);
            node.elseBranch->accept(*this);
        }
        emitLabel(endLabel);
    }

    void visit(WhileStmt &node) override
    {
        std::string startLabel = newLabel("while_start");
        std::string endLabel = newLabel("while_end");

        emitLabel(startLabel);
        node.condition->accept(*this);
        emit("cmp eax, 0");
        emit("je " + endLabel);
        node.body->accept(*this);
        emit("jmp " + startLabel);
        emitLabel(endLabel);
    }

    void visit(ExprStmt &node) override
    {
        if (node.expr)
            node.expr->accept(*this);
    }

    void visit(IntLiteral &node) override
    {
        emit("mov eax, " + std::to_string(node.value));
    }

    void visit(Identifier &node) override
    {
        int offset = getLocalOffset(node.name);
        emit("mov eax, DWORD PTR [rbp-" + std::to_string(offset) + "]");
    }

    void visit(BinaryOp &node) override
    {
        // Evaluate right first, push, then left into eax
        node.right->accept(*this);
        emit("push rax");
        node.left->accept(*this);
        emit("pop rcx"); // rcx = right, eax = left

        if (node.op == "+")
        {
            emit("add eax, ecx");
        }
        else if (node.op == "-")
        {
            emit("sub eax, ecx");
        }
        else if (node.op == "*")
        {
            emit("imul eax, ecx");
        }
        else if (node.op == "/")
        {
            emit("cdq");
            emit("idiv ecx");
        }
        else if (node.op == "%")
        {
            emit("cdq");
            emit("idiv ecx");
            emit("mov eax, edx");
        }
        else if (node.op == "==" || node.op == "!=" ||
                 node.op == "<" || node.op == ">" ||
                 node.op == "<=" || node.op == ">=")
        {
            emit("cmp eax, ecx");
            std::string setInstr;
            if (node.op == "==")
                setInstr = "sete";
            else if (node.op == "!=")
                setInstr = "setne";
            else if (node.op == "<")
                setInstr = "setl";
            else if (node.op == ">")
                setInstr = "setg";
            else if (node.op == "<=")
                setInstr = "setle";
            else if (node.op == ">=")
                setInstr = "setge";
            emit(setInstr + " al");
            emit("movzx eax, al");
        }
        else if (node.op == "&&")
        {
            emit("test eax, eax");
            emit("setne al");
            emit("test ecx, ecx");
            emit("setne cl");
            emit("and al, cl");
            emit("movzx eax, al");
        }
        else if (node.op == "||")
        {
            emit("or eax, ecx");
            emit("setne al");
            emit("movzx eax, al");
        }
    }

    void visit(UnaryOp &node) override
    {
        node.operand->accept(*this);
        if (node.op == "-")
        {
            emit("neg eax");
        }
        else if (node.op == "!")
        {
            emit("cmp eax, 0");
            emit("sete al");
            emit("movzx eax, al");
        }
    }

    void visit(FunctionCall &node) override
    {
        const char *argRegs[] = {"edi", "esi", "edx", "ecx", "r8d", "r9d"};

        // Evaluate args right-to-left for stack safety
        for (int i = node.args.size() - 1; i >= 0; i--)
        {
            node.args[i]->accept(*this);
            emit("push rax");
        }

        // Pop into argument registers
        for (size_t i = 0; i < node.args.size() && i < 6; i++)
        {
            emit("pop rax");
            emit("mov " + std::string(argRegs[i]) + ", eax");
        }

        // Align stack to 16 bytes before call
        emit("call " + node.name);
    }
};
