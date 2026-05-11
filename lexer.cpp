#include "lexer.h"
#include <cctype>
#include <unordered_map>

using namespace std;

static const unordered_map<string, TokenType> KEYWORDS = {
    {"local",    TokenType::TOK_LOCAL},
    {"function", TokenType::TOK_FUNCTION},
    {"return",   TokenType::TOK_RETURN},
    {"if",       TokenType::TOK_IF},
    {"then",     TokenType::TOK_THEN},
    {"else",     TokenType::TOK_ELSE},
    {"elseif",   TokenType::TOK_ELSEIF},
    {"end",      TokenType::TOK_END},
    {"for",      TokenType::TOK_FOR},
    {"in",       TokenType::TOK_IN},
    {"while",    TokenType::TOK_WHILE},
    {"do",       TokenType::TOK_DO},
    {"and",      TokenType::TOK_AND},
    {"or",       TokenType::TOK_OR},
    {"not",      TokenType::TOK_NOT},
    {"print",    TokenType::TOK_PRINT},
    {"break",    TokenType::TOK_BREAK},
    {"true",     TokenType::TOK_TRUE},
    {"false",    TokenType::TOK_FALSE},
    // Type keywords — both Luau-original and common aliases
    {"type",     TokenType::TOK_TYPE_KW},
    {"int",      TokenType::TOK_TYPE_INT},
    {"bool",     TokenType::TOK_TYPE_BOOL},
    {"string",   TokenType::TOK_TYPE_STRING},
    {"number",   TokenType::TOK_TYPE_NUMBER},
    {"boolean",  TokenType::TOK_TYPE_BOOLEAN},
    {"void",     TokenType::TOK_TYPE_VOID},
};

Lexer::Lexer(const string& source)
    : source_(source), start_(0), current_(0), line_(1) {}

vector<Token> Lexer::tokenize() {
    vector<Token> tokens;

    while (true) {
        skipWhitespaceAndComments();
        start_ = current_;

        if (isAtEnd()) {
            tokens.emplace_back(TokenType::TOK_EOF, "EOF", line_);
            break;
        }

        char c = advance();

        switch (c) {
            case '+': 
                tokens.push_back(makeToken(match('=') ? TokenType::TOK_PLUS_EQ : TokenType::TOK_PLUS));
                continue;
            case '-':
                tokens.push_back(makeToken(match('=') ? TokenType::TOK_MINUS_EQ : TokenType::TOK_MINUS));
                continue;
            case '*': tokens.push_back(makeToken(TokenType::TOK_STAR));   continue;
            case '/': tokens.push_back(makeToken(TokenType::TOK_SLASH));  continue;
            case '%': tokens.push_back(makeToken(TokenType::TOK_MOD));    continue;
            case '(': tokens.push_back(makeToken(TokenType::TOK_LPAREN)); continue;
            case ')': tokens.push_back(makeToken(TokenType::TOK_RPAREN)); continue;
            case '{': tokens.push_back(makeToken(TokenType::TOK_LBRACE)); continue;
            case '}': tokens.push_back(makeToken(TokenType::TOK_RBRACE)); continue;
            case '[': tokens.push_back(makeToken(TokenType::TOK_LBRACKET)); continue;
            case ']': tokens.push_back(makeToken(TokenType::TOK_RBRACKET)); continue;
            case ':': tokens.push_back(makeToken(TokenType::TOK_COLON));  continue;
            case ',': tokens.push_back(makeToken(TokenType::TOK_COMMA));  continue;
            case '.': tokens.push_back(makeToken(TokenType::TOK_DOT));    continue;
            case '"': tokens.push_back(scanString()); continue;

            case '=':
                tokens.push_back(makeToken(
                    match('=') ? TokenType::TOK_EQ : TokenType::TOK_ASSIGN));
                continue;

            case '~':
                if (match('=')) { tokens.push_back(makeToken(TokenType::TOK_NEQ)); continue; }
                tokens.push_back(errorToken("Expected '=' after '~'"));
                continue;

            case '<':
                tokens.push_back(makeToken(
                    match('=') ? TokenType::TOK_LE : TokenType::TOK_LT));
                continue;

            case '>':
                tokens.push_back(makeToken(
                    match('=') ? TokenType::TOK_GE : TokenType::TOK_GT));
                continue;

            default: break;
        }

        if (isdigit(c)) { tokens.push_back(scanNumber());              continue; }
        if (isalpha(c) || c == '_') { tokens.push_back(scanIdentifierOrKeyword()); continue; }

        tokens.push_back(errorToken(string("Unexpected character '") + c + "'"));
    }

    return tokens;
}

bool  Lexer::isAtEnd()  const { return current_ >= (int)source_.size(); }
char  Lexer::advance()        { return source_[current_++]; }
char  Lexer::peek()     const { return isAtEnd() ? '\0' : source_[current_]; }
char  Lexer::peekNext() const { return (current_+1 >= (int)source_.size()) ? '\0' : source_[current_+1]; }

bool Lexer::match(char expected) {
    if (isAtEnd() || source_[current_] != expected) return false;
    current_++;
    return true;
}

Token Lexer::makeToken(TokenType type) const {
    return Token(type, source_.substr(start_, current_ - start_), line_);
}

Token Lexer::errorToken(const string& msg) const {
    return Token(TokenType::TOK_ERROR, msg, line_);
}

void Lexer::skipWhitespaceAndComments() {
    while (!isAtEnd()) {
        char c = peek();
        if      (c == ' ' || c == '\r' || c == '\t') { advance(); }
        else if (c == '\n') { line_++; advance(); }
        else if (c == '-' && peekNext() == '-') {
            // Single-line comment: skip to end of line
            while (!isAtEnd() && peek() != '\n') advance();
        }
        else break;
    }
}

Token Lexer::scanNumber() {
    while (!isAtEnd() && isdigit(peek())) advance();
    // Allow floats: scan them but treat as int (truncate) 
    if (!isAtEnd() && peek() == '.') {
        advance(); // consume '.'
        while (!isAtEnd() && isdigit(peek())) advance();
        // Return the integer part only (truncate float to int)
        string raw = source_.substr(start_, current_ - start_);
        // Find the dot and just take integer part
        size_t dot = raw.find('.');
        string intPart = raw.substr(0, dot);
        return Token(TokenType::TOK_NUMBER, intPart, line_);
    }
    return makeToken(TokenType::TOK_NUMBER);
}

Token Lexer::scanString() {
    while (!isAtEnd() && peek() != '"') {
        if (peek() == '\n') line_++;
        if (peek() == '\\' && peekNext() != '\0') {
            advance(); // skip escape char, keep escape sequence intact in raw text
        }
        advance();
    }

    if (isAtEnd()) return errorToken("Unterminated string literal");

    // Consume closing quote
    advance();
    string raw = source_.substr(start_ + 1, current_ - start_ - 2);
    return Token(TokenType::TOK_STRING, raw, line_);
}

Token Lexer::scanIdentifierOrKeyword() {
    while (!isAtEnd() && (isalnum(peek()) || peek() == '_')) advance();
    string word = source_.substr(start_, current_ - start_);
    auto it = KEYWORDS.find(word);
    if (it != KEYWORDS.end()) return Token(it->second, word, line_);
    return Token(TokenType::TOK_IDENT, word, line_);
}
