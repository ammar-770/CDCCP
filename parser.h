#pragma once
#include "token.h"
#include "ast.h"
#include <vector>
#include <string>
#include <stdexcept>

using namespace std;

struct ParseError : public runtime_error {
    int line;
    ParseError(const string& msg, int ln)
        : runtime_error(msg), line(ln) {}
};

class Parser {
public:
    explicit Parser(vector<Token> tokens);
    vector<StmtPtr> parse();

private:
    vector<Token> tokens_;
    int           pos_;

    const Token& current() const;
    const Token& peek(int offset = 1) const;
    bool         check(TokenType t) const;
    bool         match(TokenType t);
    Token        consume(TokenType t, const string& errMsg);
    bool         isAtEnd() const;

    // Statement parsers
    StmtPtr parseStatement();
    StmtPtr parseTypeDecl();
    StmtPtr parseLocalDecl();
    StmtPtr parseAssign(ExprPtr targetExpr, int line);
    StmtPtr parseIf();
    StmtPtr parseWhile();
    StmtPtr parseForIn();
    StmtPtr parsePrint();
    StmtPtr parseFuncDecl();
    StmtPtr parseReturn();

    vector<StmtPtr> parseBlock();
    vector<StmtPtr> parseFuncBlock(); // for function bodies (stops at end)

    // Type parsing helper
    string parseTypeName();

    // Expression parsers (precedence climbing)
    ExprPtr parseExpr();
    ExprPtr parseLogical();
    ExprPtr parseComparison();
    ExprPtr parseTerm();
    ExprPtr parseFactor();
    ExprPtr parseUnary();
    ExprPtr parsePrimary();
};
