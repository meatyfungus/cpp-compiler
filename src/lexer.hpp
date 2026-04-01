#pragma once
/*
 * Lexer - Tokenizes C source code
 *
 * Basically a state machine that reads characters and emits tokens.
 * Handles: integers, identifiers, keywords, operators, comments
 *
 * Known limitations:
 *   - No string literals yet
 *   - No character literals
 *   - No preprocessor directives (#include, #define)
 */
#include <string>
#include <vector>
#include <cctype>
#include <unordered_map>

enum class TokenType
{
    // Literals
    INT_LITERAL,
    IDENTIFIER,
    // Keywords
    INT,
    RETURN,
    IF,
    ELSE,
    WHILE,
    FOR,
    // Operators
    PLUS,
    MINUS,
    STAR,
    SLASH,
    PERCENT,
    ASSIGN,
    EQ,
    NEQ,
    LT,
    GT,
    LTE,
    GTE,
    AND,
    OR,
    NOT,
    // Delimiters
    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,
    SEMICOLON,
    COMMA,
    // Special
    END_OF_FILE
};

struct Token
{
    TokenType type;
    std::string value;
    int line;
    int column;
};

class Lexer
{
public:
    explicit Lexer(const std::string &source) : source_(source), pos_(0), line_(1), column_(1)
    {
        keywords_["int"] = TokenType::INT;
        keywords_["return"] = TokenType::RETURN;
        keywords_["if"] = TokenType::IF;
        keywords_["else"] = TokenType::ELSE;
        keywords_["while"] = TokenType::WHILE;
        keywords_["for"] = TokenType::FOR;
    }

    std::vector<Token> tokenize()
    {
        std::vector<Token> tokens;
        while (pos_ < source_.size())
        {
            skipWhitespace();
            if (pos_ >= source_.size())
                break;
            tokens.push_back(nextToken());
        }
        tokens.push_back({TokenType::END_OF_FILE, "", line_, column_});
        return tokens;
    }

private:
    std::string source_;
    size_t pos_;
    int line_, column_;
    std::unordered_map<std::string, TokenType> keywords_;

    char peek(int offset = 0) const
    {
        return (pos_ + offset < source_.size()) ? source_[pos_ + offset] : '\0';
    }

    char advance()
    {
        char c = source_[pos_++];
        if (c == '\n')
        {
            line_++;
            column_ = 1;
        }
        else
        {
            column_++;
        }
        return c;
    }

    void skipWhitespace()
    {
        while (pos_ < source_.size() && std::isspace(peek()))
            advance();
        // Skip comments
        if (peek() == '/' && peek(1) == '/')
        {
            while (pos_ < source_.size() && peek() != '\n')
                advance();
            skipWhitespace();
        }
        if (peek() == '/' && peek(1) == '*')
        {
            advance();
            advance();
            while (pos_ < source_.size() && !(peek() == '*' && peek(1) == '/'))
                advance();
            if (pos_ < source_.size())
            {
                advance();
                advance();
            }
            skipWhitespace();
        }
    }

    Token nextToken()
    {
        int startLine = line_, startCol = column_;
        char c = peek();

        // Numbers
        if (std::isdigit(c))
        {
            std::string num;
            while (std::isdigit(peek()))
                num += advance();
            return {TokenType::INT_LITERAL, num, startLine, startCol};
        }

        // Identifiers and keywords
        if (std::isalpha(c) || c == '_')
        {
            std::string id;
            while (std::isalnum(peek()) || peek() == '_')
                id += advance();
            auto it = keywords_.find(id);
            return {it != keywords_.end() ? it->second : TokenType::IDENTIFIER, id, startLine, startCol};
        }

        // Operators and delimiters
        advance();
        switch (c)
        {
        case '+':
            return {TokenType::PLUS, "+", startLine, startCol};
        case '-':
            return {TokenType::MINUS, "-", startLine, startCol};
        case '*':
            return {TokenType::STAR, "*", startLine, startCol};
        case '/':
            return {TokenType::SLASH, "/", startLine, startCol};
        case '%':
            return {TokenType::PERCENT, "%", startLine, startCol};
        case '(':
            return {TokenType::LPAREN, "(", startLine, startCol};
        case ')':
            return {TokenType::RPAREN, ")", startLine, startCol};
        case '{':
            return {TokenType::LBRACE, "{", startLine, startCol};
        case '}':
            return {TokenType::RBRACE, "}", startLine, startCol};
        case ';':
            return {TokenType::SEMICOLON, ";", startLine, startCol};
        case ',':
            return {TokenType::COMMA, ",", startLine, startCol};
        case '=':
            if (peek() == '=')
            {
                advance();
                return {TokenType::EQ, "==", startLine, startCol};
            }
            return {TokenType::ASSIGN, "=", startLine, startCol};
        case '!':
            if (peek() == '=')
            {
                advance();
                return {TokenType::NEQ, "!=", startLine, startCol};
            }
            return {TokenType::NOT, "!", startLine, startCol};
        case '<':
            if (peek() == '=')
            {
                advance();
                return {TokenType::LTE, "<=", startLine, startCol};
            }
            return {TokenType::LT, "<", startLine, startCol};
        case '>':
            if (peek() == '=')
            {
                advance();
                return {TokenType::GTE, ">=", startLine, startCol};
            }
            return {TokenType::GT, ">", startLine, startCol};
        case '&':
            if (peek() == '&')
            {
                advance();
                return {TokenType::AND, "&&", startLine, startCol};
            }
            break;
        case '|':
            if (peek() == '|')
            {
                advance();
                return {TokenType::OR, "||", startLine, startCol};
            }
            break;
        }
        throw std::runtime_error("Unexpected character: " + std::string(1, c));
    }
};
