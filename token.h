#pragma once
#include <string>

using namespace std;

enum class TokenType {
    // Literals
    TOK_NUMBER,         // 42
    TOK_TRUE,           // true
    TOK_FALSE,          // false
    TOK_STRING,         // "hello"
    TOK_IDENT,          // variable names

    // Type keywords
    TOK_TYPE_INT,       // int
    TOK_TYPE_BOOL,      // bool
    TOK_TYPE_STRING,    // string
    TOK_TYPE_NUMBER,    // number (alias for int)
    TOK_TYPE_BOOLEAN,   // boolean (alias for bool)
    TOK_TYPE_VOID,      // void (for functions with no return)

    // Keywords
    TOK_TYPE_KW,        // type (for type aliases)
    TOK_LOCAL,          // local
    TOK_FUNCTION,       // function
    TOK_RETURN,         // return
    TOK_IF,             // if
    TOK_THEN,           // then
    TOK_ELSE,           // else
    TOK_ELSEIF,         // elseif
    TOK_END,            // end
    TOK_FOR,            // for
    TOK_IN,             // in
    TOK_WHILE,          // while
    TOK_DO,             // do
    TOK_AND,            // and
    TOK_OR,             // or
    TOK_NOT,            // not
    TOK_PRINT,          // print
    TOK_BREAK,          // break

    // Operators
    TOK_PLUS,           // +
    TOK_MINUS,          // -
    TOK_STAR,           // *
    TOK_SLASH,          // /
    TOK_MOD,            // %
    TOK_ASSIGN,         // =
    TOK_EQ,             // ==
    TOK_NEQ,            // ~=
    TOK_LT,             // <
    TOK_GT,             // >
    TOK_LE,             // <=
    TOK_GE,             // >=
    TOK_PLUS_EQ,        // +=
    TOK_MINUS_EQ,       // -=

    // Punctuation
    TOK_LPAREN,         // (
    TOK_RPAREN,         // )
    TOK_LBRACE,         // {
    TOK_RBRACE,         // }
    TOK_LBRACKET,       // [
    TOK_RBRACKET,       // ]
    TOK_COLON,          // :
    TOK_COMMA,          // ,
    TOK_DOT,            // .

    // Control
    TOK_EOF,
    TOK_ERROR
};

struct Token {
    TokenType   type;
    string lexeme;
    int         line;

    Token(TokenType t, string lex, int ln)
        : type(t), lexeme(move(lex)), line(ln) {}
};

inline string tokenTypeName(TokenType t) {
    switch (t) {
        case TokenType::TOK_NUMBER:       return "NUMBER";
        case TokenType::TOK_TRUE:         return "true";
        case TokenType::TOK_FALSE:        return "false";
        case TokenType::TOK_STRING:       return "STRING";
        case TokenType::TOK_IDENT:        return "IDENTIFIER";
        case TokenType::TOK_TYPE_INT:     return "int";
        case TokenType::TOK_TYPE_BOOL:    return "bool";
        case TokenType::TOK_TYPE_STRING:  return "string";
        case TokenType::TOK_TYPE_NUMBER:  return "number";
        case TokenType::TOK_TYPE_BOOLEAN: return "boolean";
        case TokenType::TOK_TYPE_VOID:    return "void";
        case TokenType::TOK_TYPE_KW:      return "type";
        case TokenType::TOK_LOCAL:        return "local";
        case TokenType::TOK_FUNCTION:     return "function";
        case TokenType::TOK_RETURN:       return "return";
        case TokenType::TOK_IF:           return "if";
        case TokenType::TOK_THEN:         return "then";
        case TokenType::TOK_ELSE:         return "else";
        case TokenType::TOK_ELSEIF:       return "elseif";
        case TokenType::TOK_END:          return "end";
        case TokenType::TOK_FOR:          return "for";
        case TokenType::TOK_IN:           return "in";
        case TokenType::TOK_WHILE:        return "while";
        case TokenType::TOK_DO:           return "do";
        case TokenType::TOK_AND:          return "and";
        case TokenType::TOK_OR:           return "or";
        case TokenType::TOK_NOT:          return "not";
        case TokenType::TOK_PRINT:        return "print";
        case TokenType::TOK_BREAK:        return "break";
        case TokenType::TOK_PLUS:         return "+";
        case TokenType::TOK_MINUS:        return "-";
        case TokenType::TOK_STAR:         return "*";
        case TokenType::TOK_SLASH:        return "/";
        case TokenType::TOK_MOD:          return "%";
        case TokenType::TOK_ASSIGN:       return "=";
        case TokenType::TOK_EQ:           return "==";
        case TokenType::TOK_NEQ:          return "~=";
        case TokenType::TOK_LT:           return "<";
        case TokenType::TOK_GT:           return ">";
        case TokenType::TOK_LE:           return "<=";
        case TokenType::TOK_GE:           return ">=";
        case TokenType::TOK_PLUS_EQ:      return "+=";
        case TokenType::TOK_MINUS_EQ:     return "-=";
        case TokenType::TOK_LPAREN:       return "(";
        case TokenType::TOK_RPAREN:       return ")";
        case TokenType::TOK_LBRACE:       return "{";
        case TokenType::TOK_RBRACE:       return "}";
        case TokenType::TOK_LBRACKET:     return "[";
        case TokenType::TOK_RBRACKET:     return "]";
        case TokenType::TOK_COLON:        return ":";
        case TokenType::TOK_COMMA:        return ",";
        case TokenType::TOK_DOT:          return ".";
        case TokenType::TOK_EOF:          return "EOF";
        case TokenType::TOK_ERROR:        return "ERROR";
        default:                          return "UNKNOWN";
    }
}
