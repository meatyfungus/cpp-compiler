#pragma once
#include "lexer.hpp"
#include "ast.hpp"
#include <stdexcept>

class Parser
{
public:
    explicit Parser(const std::vector<Token> &tokens) : tokens_(tokens), pos_(0) {}

    ASTPtr parse()
    {
        std::vector<ASTPtr> functions;
        while (!check(TokenType::END_OF_FILE))
        {
            functions.push_back(parseFunction());
        }
        return std::make_unique<Program>(std::move(functions));
    }

private:
    std::vector<Token> tokens_;
    size_t pos_;

    const Token &peek() const { return tokens_[pos_]; }
    const Token &previous() const { return tokens_[pos_ - 1]; }
    bool check(TokenType t) const { return peek().type == t; }
    bool isAtEnd() const { return check(TokenType::END_OF_FILE); }

    Token advance()
    {
        if (!isAtEnd())
            pos_++;
        return previous();
    }

    bool match(TokenType t)
    {
        if (check(t))
        {
            advance();
            return true;
        }
        return false;
    }

    Token expect(TokenType t, const std::string &msg)
    {
        if (check(t))
            return advance();
        throw std::runtime_error("Parse error at line " + std::to_string(peek().line) + ": " + msg);
    }

    ASTPtr parseFunction()
    {
        std::string returnType = expect(TokenType::INT, "Expected return type").value;
        std::string name = expect(TokenType::IDENTIFIER, "Expected function name").value;
        expect(TokenType::LPAREN, "Expected '('");

        std::vector<Parameter> params;
        if (!check(TokenType::RPAREN))
        {
            do
            {
                std::string ptype = expect(TokenType::INT, "Expected param type").value;
                std::string pname = expect(TokenType::IDENTIFIER, "Expected param name").value;
                params.push_back({ptype, pname});
            } while (match(TokenType::COMMA));
        }
        expect(TokenType::RPAREN, "Expected ')'");

        auto body = parseBlock();
        return std::make_unique<Function>(returnType, name, std::move(params), std::move(body));
    }

    ASTPtr parseBlock()
    {
        expect(TokenType::LBRACE, "Expected '{'");
        std::vector<ASTPtr> stmts;
        while (!check(TokenType::RBRACE) && !isAtEnd())
        {
            stmts.push_back(parseStatement());
        }
        expect(TokenType::RBRACE, "Expected '}'");
        return std::make_unique<Block>(std::move(stmts));
    }

    ASTPtr parseStatement()
    {
        if (match(TokenType::RETURN))
            return parseReturn();
        if (match(TokenType::IF))
            return parseIf();
        if (match(TokenType::WHILE))
            return parseWhile();
        if (match(TokenType::FOR))
            return parseFor();
        if (check(TokenType::LBRACE))
            return parseBlock();
        if (check(TokenType::INT))
            return parseVarDecl();
        return parseExpressionStatement();
    }

    ASTPtr parseReturn()
    {
        ASTPtr expr = nullptr;
        if (!check(TokenType::SEMICOLON))
        {
            expr = parseExpression();
        }
        expect(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<ReturnStmt>(std::move(expr));
    }

    ASTPtr parseIf()
    {
        expect(TokenType::LPAREN, "Expected '('");
        auto cond = parseExpression();
        expect(TokenType::RPAREN, "Expected ')'");
        auto thenBranch = parseStatement();
        ASTPtr elseBranch = nullptr;
        if (match(TokenType::ELSE))
        {
            elseBranch = parseStatement();
        }
        return std::make_unique<IfStmt>(std::move(cond), std::move(thenBranch), std::move(elseBranch));
    }

    ASTPtr parseWhile()
    {
        expect(TokenType::LPAREN, "Expected '('");
        auto cond = parseExpression();
        expect(TokenType::RPAREN, "Expected ')'");
        auto body = parseStatement();
        return std::make_unique<WhileStmt>(std::move(cond), std::move(body));
    }

    ASTPtr parseFor()
    {
        expect(TokenType::LPAREN, "Expected '('");
        // Simplify: for(init; cond; incr) body -> { init; while(cond) { body; incr; } }
        ASTPtr init = nullptr;
        if (check(TokenType::INT))
        {
            init = parseVarDecl();
        }
        else if (!check(TokenType::SEMICOLON))
        {
            init = parseExpression();
            expect(TokenType::SEMICOLON, "Expected ';'");
        }
        else
        {
            expect(TokenType::SEMICOLON, "Expected ';'");
        }

        ASTPtr cond = nullptr;
        if (!check(TokenType::SEMICOLON))
        {
            cond = parseExpression();
        }
        else
        {
            cond = std::make_unique<IntLiteral>(1); // infinite loop condition
        }
        expect(TokenType::SEMICOLON, "Expected ';'");

        ASTPtr incr = nullptr;
        if (!check(TokenType::RPAREN))
        {
            incr = parseExpression();
        }
        expect(TokenType::RPAREN, "Expected ')'");

        auto body = parseStatement();

        // Desugar to while loop
        std::vector<ASTPtr> whileBody;
        whileBody.push_back(std::move(body));
        if (incr)
            whileBody.push_back(std::make_unique<ExprStmt>(std::move(incr)));
        auto whileBlock = std::make_unique<Block>(std::move(whileBody));
        auto whileStmt = std::make_unique<WhileStmt>(std::move(cond), std::move(whileBlock));

        std::vector<ASTPtr> outerStmts;
        if (init)
            outerStmts.push_back(std::move(init));
        outerStmts.push_back(std::move(whileStmt));
        return std::make_unique<Block>(std::move(outerStmts));
    }

    ASTPtr parseVarDecl()
    {
        std::string type = expect(TokenType::INT, "Expected type").value;
        std::string name = expect(TokenType::IDENTIFIER, "Expected variable name").value;
        ASTPtr init = nullptr;
        if (match(TokenType::ASSIGN))
        {
            init = parseExpression();
        }
        expect(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<VarDecl>(type, name, std::move(init));
    }

    ASTPtr parseExpressionStatement()
    {
        auto expr = parseExpression();
        expect(TokenType::SEMICOLON, "Expected ';'");
        return std::make_unique<ExprStmt>(std::move(expr));
    }

    ASTPtr parseExpression() { return parseAssignment(); }

    ASTPtr parseAssignment()
    {
        auto expr = parseOr();
        if (match(TokenType::ASSIGN))
        {
            if (auto *id = dynamic_cast<Identifier *>(expr.get()))
            {
                std::string name = id->name;
                auto value = parseAssignment();
                return std::make_unique<Assignment>(name, std::move(value));
            }
            throw std::runtime_error("Invalid assignment target");
        }
        return expr;
    }

    ASTPtr parseOr()
    {
        auto left = parseAnd();
        while (match(TokenType::OR))
        {
            auto right = parseAnd();
            left = std::make_unique<BinaryOp>("||", std::move(left), std::move(right));
        }
        return left;
    }

    ASTPtr parseAnd()
    {
        auto left = parseEquality();
        while (match(TokenType::AND))
        {
            auto right = parseEquality();
            left = std::make_unique<BinaryOp>("&&", std::move(left), std::move(right));
        }
        return left;
    }

    ASTPtr parseEquality()
    {
        auto left = parseComparison();
        while (true)
        {
            if (match(TokenType::EQ))
            {
                auto right = parseComparison();
                left = std::make_unique<BinaryOp>("==", std::move(left), std::move(right));
            }
            else if (match(TokenType::NEQ))
            {
                auto right = parseComparison();
                left = std::make_unique<BinaryOp>("!=", std::move(left), std::move(right));
            }
            else
                break;
        }
        return left;
    }

    ASTPtr parseComparison()
    {
        auto left = parseAdditive();
        while (true)
        {
            std::string op;
            if (match(TokenType::LT))
                op = "<";
            else if (match(TokenType::GT))
                op = ">";
            else if (match(TokenType::LTE))
                op = "<=";
            else if (match(TokenType::GTE))
                op = ">=";
            else
                break;
            auto right = parseAdditive();
            left = std::make_unique<BinaryOp>(op, std::move(left), std::move(right));
        }
        return left;
    }

    ASTPtr parseAdditive()
    {
        auto left = parseMultiplicative();
        while (true)
        {
            std::string op;
            if (match(TokenType::PLUS))
                op = "+";
            else if (match(TokenType::MINUS))
                op = "-";
            else
                break;
            auto right = parseMultiplicative();
            left = std::make_unique<BinaryOp>(op, std::move(left), std::move(right));
        }
        return left;
    }

    ASTPtr parseMultiplicative()
    {
        auto left = parseUnary();
        while (true)
        {
            std::string op;
            if (match(TokenType::STAR))
                op = "*";
            else if (match(TokenType::SLASH))
                op = "/";
            else if (match(TokenType::PERCENT))
                op = "%";
            else
                break;
            auto right = parseUnary();
            left = std::make_unique<BinaryOp>(op, std::move(left), std::move(right));
        }
        return left;
    }

    ASTPtr parseUnary()
    {
        if (match(TokenType::MINUS))
        {
            auto operand = parseUnary();
            return std::make_unique<UnaryOp>("-", std::move(operand));
        }
        if (match(TokenType::NOT))
        {
            auto operand = parseUnary();
            return std::make_unique<UnaryOp>("!", std::move(operand));
        }
        return parsePrimary();
    }

    ASTPtr parsePrimary()
    {
        if (match(TokenType::INT_LITERAL))
        {
            return std::make_unique<IntLiteral>(std::stoi(previous().value));
        }
        if (check(TokenType::IDENTIFIER))
        {
            std::string name = advance().value;
            if (match(TokenType::LPAREN))
            {
                // Function call
                std::vector<ASTPtr> args;
                if (!check(TokenType::RPAREN))
                {
                    do
                    {
                        args.push_back(parseExpression());
                    } while (match(TokenType::COMMA));
                }
                expect(TokenType::RPAREN, "Expected ')'");
                return std::make_unique<FunctionCall>(name, std::move(args));
            }
            return std::make_unique<Identifier>(name);
        }
        if (match(TokenType::LPAREN))
        {
            auto expr = parseExpression();
            expect(TokenType::RPAREN, "Expected ')'");
            return expr;
        }
        throw std::runtime_error("Unexpected token at line " + std::to_string(peek().line));
    }
};
