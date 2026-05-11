#pragma once
#include "token.h"
#include <string>
#include <vector>

using namespace std;

class Lexer {
public:
    explicit Lexer(const string& source);

    // Tokenize entire source, return all tokens (including EOF)
    vector<Token> tokenize();

private:
    string source_;
    int         start_;    // start of current lexeme
    int         current_;  // current scan position
    int         line_;     // current line number

    bool   isAtEnd() const;
    char   advance();
    char   peek() const;
    char   peekNext() const;
    bool   match(char expected);

    Token  makeToken(TokenType type) const;
    Token  errorToken(const string& msg) const;

    void   skipWhitespaceAndComments();
    Token  scanString();
    Token  scanNumber();
    Token  scanIdentifierOrKeyword();
};
