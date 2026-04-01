#pragma once
#include <memory>
#include <vector>
#include <string>

// Forward declarations
struct ASTVisitor;

// Base AST Node
struct ASTNode
{
    virtual ~ASTNode() = default;
    virtual void accept(ASTVisitor &visitor) = 0;
};

using ASTPtr = std::unique_ptr<ASTNode>;

// Expression nodes
struct IntLiteral : ASTNode
{
    int value;
    explicit IntLiteral(int v) : value(v) {}
    void accept(ASTVisitor &visitor) override;
};

struct Identifier : ASTNode
{
    std::string name;
    explicit Identifier(const std::string &n) : name(n) {}
    void accept(ASTVisitor &visitor) override;
};

struct BinaryOp : ASTNode
{
    std::string op;
    ASTPtr left, right;
    BinaryOp(const std::string &o, ASTPtr l, ASTPtr r)
        : op(o), left(std::move(l)), right(std::move(r)) {}
    void accept(ASTVisitor &visitor) override;
};

struct UnaryOp : ASTNode
{
    std::string op;
    ASTPtr operand;
    UnaryOp(const std::string &o, ASTPtr e) : op(o), operand(std::move(e)) {}
    void accept(ASTVisitor &visitor) override;
};

struct FunctionCall : ASTNode
{
    std::string name;
    std::vector<ASTPtr> args;
    FunctionCall(const std::string &n, std::vector<ASTPtr> a)
        : name(n), args(std::move(a)) {}
    void accept(ASTVisitor &visitor) override;
};

// Statement nodes
struct ReturnStmt : ASTNode
{
    ASTPtr expr;
    explicit ReturnStmt(ASTPtr e) : expr(std::move(e)) {}
    void accept(ASTVisitor &visitor) override;
};

struct VarDecl : ASTNode
{
    std::string type;
    std::string name;
    ASTPtr init;
    VarDecl(const std::string &t, const std::string &n, ASTPtr i = nullptr)
        : type(t), name(n), init(std::move(i)) {}
    void accept(ASTVisitor &visitor) override;
};

struct Assignment : ASTNode
{
    std::string name;
    ASTPtr value;
    Assignment(const std::string &n, ASTPtr v) : name(n), value(std::move(v)) {}
    void accept(ASTVisitor &visitor) override;
};

struct IfStmt : ASTNode
{
    ASTPtr condition;
    ASTPtr thenBranch;
    ASTPtr elseBranch;
    IfStmt(ASTPtr c, ASTPtr t, ASTPtr e = nullptr)
        : condition(std::move(c)), thenBranch(std::move(t)), elseBranch(std::move(e)) {}
    void accept(ASTVisitor &visitor) override;
};

struct WhileStmt : ASTNode
{
    ASTPtr condition;
    ASTPtr body;
    WhileStmt(ASTPtr c, ASTPtr b) : condition(std::move(c)), body(std::move(b)) {}
    void accept(ASTVisitor &visitor) override;
};

struct Block : ASTNode
{
    std::vector<ASTPtr> statements;
    explicit Block(std::vector<ASTPtr> s) : statements(std::move(s)) {}
    void accept(ASTVisitor &visitor) override;
};

struct ExprStmt : ASTNode
{
    ASTPtr expr;
    explicit ExprStmt(ASTPtr e) : expr(std::move(e)) {}
    void accept(ASTVisitor &visitor) override;
};

// Function and Program
struct Parameter
{
    std::string type;
    std::string name;
};

struct Function : ASTNode
{
    std::string returnType;
    std::string name;
    std::vector<Parameter> params;
    ASTPtr body;
    Function(const std::string &rt, const std::string &n, std::vector<Parameter> p, ASTPtr b)
        : returnType(rt), name(n), params(std::move(p)), body(std::move(b)) {}
    void accept(ASTVisitor &visitor) override;
};

struct Program : ASTNode
{
    std::vector<ASTPtr> functions;
    explicit Program(std::vector<ASTPtr> f) : functions(std::move(f)) {}
    void accept(ASTVisitor &visitor) override;
};

// Visitor pattern for AST traversal
struct ASTVisitor
{
    virtual ~ASTVisitor() = default;
    virtual void visit(IntLiteral &node) = 0;
    virtual void visit(Identifier &node) = 0;
    virtual void visit(BinaryOp &node) = 0;
    virtual void visit(UnaryOp &node) = 0;
    virtual void visit(FunctionCall &node) = 0;
    virtual void visit(ReturnStmt &node) = 0;
    virtual void visit(VarDecl &node) = 0;
    virtual void visit(Assignment &node) = 0;
    virtual void visit(IfStmt &node) = 0;
    virtual void visit(WhileStmt &node) = 0;
    virtual void visit(Block &node) = 0;
    virtual void visit(ExprStmt &node) = 0;
    virtual void visit(Function &node) = 0;
    virtual void visit(Program &node) = 0;
};

// Implement accept methods
inline void IntLiteral::accept(ASTVisitor &v) { v.visit(*this); }
inline void Identifier::accept(ASTVisitor &v) { v.visit(*this); }
inline void BinaryOp::accept(ASTVisitor &v) { v.visit(*this); }
inline void UnaryOp::accept(ASTVisitor &v) { v.visit(*this); }
inline void FunctionCall::accept(ASTVisitor &v) { v.visit(*this); }
inline void ReturnStmt::accept(ASTVisitor &v) { v.visit(*this); }
inline void VarDecl::accept(ASTVisitor &v) { v.visit(*this); }
inline void Assignment::accept(ASTVisitor &v) { v.visit(*this); }
inline void IfStmt::accept(ASTVisitor &v) { v.visit(*this); }
inline void WhileStmt::accept(ASTVisitor &v) { v.visit(*this); }
inline void Block::accept(ASTVisitor &v) { v.visit(*this); }
inline void ExprStmt::accept(ASTVisitor &v) { v.visit(*this); }
inline void Function::accept(ASTVisitor &v) { v.visit(*this); }
inline void Program::accept(ASTVisitor &v) { v.visit(*this); }
