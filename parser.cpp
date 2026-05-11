#include "parser.h"
#include <stdexcept>

using namespace std;

Parser::Parser(vector<Token> tokens)
    : tokens_(move(tokens)), pos_(0) {}

vector<StmtPtr> Parser::parse() {
    vector<StmtPtr> stmts;
    while (!isAtEnd()) {
        stmts.push_back(parseStatement());
    }
    return stmts;
}

// ── Token navigation ───────────────────────────────────────────────────────
const Token& Parser::current() const { return tokens_[pos_]; }

const Token& Parser::peek(int offset) const {
    int idx = pos_ + offset;
    if (idx >= (int)tokens_.size()) return tokens_.back();
    return tokens_[idx];
}

bool Parser::check(TokenType t) const { return current().type == t; }

bool Parser::match(TokenType t) {
    if (!check(t)) return false;
    pos_++;
    return true;
}

Token Parser::consume(TokenType t, const string& errMsg) {
    if (!check(t))
        throw ParseError(errMsg + " (got '" + current().lexeme + "')", current().line);
    return tokens_[pos_++];
}

bool Parser::isAtEnd() const { return current().type == TokenType::TOK_EOF; }

// ── Block parsers ──────────────────────────────────────────────────────────
vector<StmtPtr> Parser::parseBlock() {
    vector<StmtPtr> stmts;
    while (!isAtEnd()
        && !check(TokenType::TOK_END)
        && !check(TokenType::TOK_ELSE)
        && !check(TokenType::TOK_ELSEIF))
    {
        stmts.push_back(parseStatement());
    }
    return stmts;
}

vector<StmtPtr> Parser::parseFuncBlock() {
    vector<StmtPtr> stmts;
    while (!isAtEnd() && !check(TokenType::TOK_END)) {
        stmts.push_back(parseStatement());
    }
    return stmts;
}

// ── Type name parsing helper ───────────────────────────────────────────────
string Parser::parseTypeName() {
    if (match(TokenType::TOK_TYPE_INT))     return "int";
    if (match(TokenType::TOK_TYPE_BOOL))    return "bool";
    if (match(TokenType::TOK_TYPE_STRING))  return "string";
    if (match(TokenType::TOK_TYPE_NUMBER))  return "int";    // number → int
    if (match(TokenType::TOK_TYPE_BOOLEAN)) return "bool";   // boolean → bool
    if (match(TokenType::TOK_TYPE_VOID))    return "void";
    if (match(TokenType::TOK_LBRACE)) {
        string t = parseTypeName();
        consume(TokenType::TOK_RBRACE, "Expected '}' closing array type");
        return t + "[]";
    }
    if (check(TokenType::TOK_IDENT)) {
        return consume(TokenType::TOK_IDENT, "Expected type name").lexeme;
    }
    throw ParseError(
        "Expected type name ('int', 'bool', 'number', 'boolean', 'void', or custom type), got '" + current().lexeme + "'",
        current().line);
}

// ── Statement dispatcher ───────────────────────────────────────────────────
StmtPtr Parser::parseStatement() {
    if (check(TokenType::TOK_ERROR))
        throw ParseError(current().lexeme, current().line);

    // "local function ..." vs "local var ..."
    if (check(TokenType::TOK_LOCAL)) {
        if (peek(1).type == TokenType::TOK_FUNCTION) {
            pos_++; // consume 'local'
            pos_++; // consume 'function'
            return parseFuncDecl();
        }
        pos_++; // consume 'local'
        return parseLocalDecl();
    }

    if (match(TokenType::TOK_TYPE_KW)) return parseTypeDecl();
    if (match(TokenType::TOK_IF))      return parseIf();
    if (match(TokenType::TOK_WHILE))   return parseWhile();
    if (match(TokenType::TOK_FOR))     return parseForIn();
    if (match(TokenType::TOK_PRINT))   return parsePrint();
    if (match(TokenType::TOK_RETURN))  return parseReturn();

    if (match(TokenType::TOK_BREAK)) {
        auto s = make_unique<Stmt>();
        s->kind = StmtKind::Break;
        s->line = tokens_[pos_-1].line;
        return s;
    }

    // Expression statement (assignment, compound assignment, or function call)
    // We parse the LHS (or the standalone function call) using parsePrimary
    // to correctly capture `x`, `data.health`, or `foo()` before seeing `=` or `-=` or nothing.
    ExprPtr exprLeft = parsePrimary();

    if (exprLeft->kind == ExprKind::FuncCall) {
        // standalone function call
        auto s = make_unique<Stmt>();
        s->kind = StmtKind::Print; // Reuse Print internally to evaluate / we can make a Call stmt but this works
        s->printExpr = move(exprLeft);
        s->line = exprLeft->line;
        return s;
    }

    if (exprLeft->kind == ExprKind::Ident || 
        exprLeft->kind == ExprKind::MemberAccess || 
        exprLeft->kind == ExprKind::ArrayIndex) {
        int ln = exprLeft->line;
        if (match(TokenType::TOK_ASSIGN)) {
            ExprPtr val = parseExpr();
            auto s = make_unique<Stmt>();
            s->kind = StmtKind::Assign;
            s->targetExpr = move(exprLeft);
            s->initExpr = move(val);
            s->line = ln;
            return s;
        } else if (match(TokenType::TOK_MINUS_EQ) || match(TokenType::TOK_PLUS_EQ)) {
            string op = tokens_[pos_ - 1].lexeme;
            ExprPtr val = parseExpr();
            auto s = make_unique<Stmt>();
            s->kind = StmtKind::CompoundAssign;
            s->assignOp = op;
            s->targetExpr = move(exprLeft);
            s->initExpr = move(val);
            s->line = ln;
            return s;
        }
    }

    throw ParseError(
        "Unexpected token '" + current().lexeme + "' in statement", current().line);
}

// ── type Name = { f: type } ───────────────────────────────────────────────
StmtPtr Parser::parseTypeDecl() {
    int ln = tokens_[pos_ - 1].line;
    Token name = consume(TokenType::TOK_IDENT, "Expected type name");
    consume(TokenType::TOK_ASSIGN, "Expected '=' after type name");
    consume(TokenType::TOK_LBRACE, "Expected '{' to start struct definition");

    vector<TypeField> fields;
    if (!check(TokenType::TOK_RBRACE)) {
        do {
            Token fname = consume(TokenType::TOK_IDENT, "Expected field name");
            consume(TokenType::TOK_COLON, "Expected ':' after field name");
            string ftype = parseTypeName();
            fields.push_back({fname.lexeme, ftype});
        } while (match(TokenType::TOK_COMMA));
    }
    consume(TokenType::TOK_RBRACE, "Expected '}' to close struct definition");

    auto s = make_unique<Stmt>();
    s->kind = StmtKind::TypeDecl;
    s->typeName = name.lexeme;
    s->typeFields = move(fields);
    s->line = ln;
    return s;
}

// ── local IDENT : type = expr ─────────────────────────────────────────────
StmtPtr Parser::parseLocalDecl() {
    int ln = tokens_[pos_ - 1].line;

    Token name = consume(TokenType::TOK_IDENT, "Expected variable name after 'local'");
    
    string typeName = ""; // empty means infer
    if (match(TokenType::TOK_COLON)) {
        typeName = parseTypeName();
    }
    
    consume(TokenType::TOK_ASSIGN, "Expected '=' after variable declaration");
    ExprPtr init = parseExpr();

    auto s = make_unique<Stmt>();
    s->kind = StmtKind::LocalDecl;
    s->varName = name.lexeme;
    s->declaredType = typeName;
    s->initExpr = move(init);
    s->line = ln;
    return s;
}

// (replaced inline by parsePrimary processing Assign)

// ── if expr then block {elseif expr then block} [else block] end ──────────
StmtPtr Parser::parseIf() {
    int ln = tokens_[pos_ - 1].line;
    auto s = make_unique<Stmt>();
    s->kind = StmtKind::If;
    s->line = ln;
    s->condition = parseExpr();
    consume(TokenType::TOK_THEN, "Expected 'then' after if condition");
    s->body = parseBlock();

    while (check(TokenType::TOK_ELSEIF) || check(TokenType::TOK_ELSE)) {
        Branch br;
        if (match(TokenType::TOK_ELSEIF)) {
            br.condition = parseExpr();
            consume(TokenType::TOK_THEN, "Expected 'then' after elseif condition");
        } else {
            match(TokenType::TOK_ELSE);
            br.condition = nullptr;
        }
        br.body = parseBlock();
        bool isElse = (br.condition == nullptr);
        s->branches.push_back(move(br));
        if (isElse) break;
    }

    consume(TokenType::TOK_END, "Expected 'end' to close 'if'");
    return s;
}

// ── while expr do block end ───────────────────────────────────────────────
StmtPtr Parser::parseWhile() {
    int ln = tokens_[pos_ - 1].line;
    auto s = make_unique<Stmt>();
    s->kind = StmtKind::While;
    s->line = ln;
    s->condition = parseExpr();
    consume(TokenType::TOK_DO, "Expected 'do' after while condition");
    s->body = parseBlock();
    consume(TokenType::TOK_END, "Expected 'end' to close 'while'");
    return s;
}

// ── for var1, var2 in expr do block end ───────────────────────────────────
StmtPtr Parser::parseForIn() {
    int ln = tokens_[pos_ - 1].line;
    Token v1 = consume(TokenType::TOK_IDENT, "Expected identifier after 'for'");
    string v2 = "";
    if (match(TokenType::TOK_COMMA)) {
        v2 = consume(TokenType::TOK_IDENT, "Expected identifier after comma in for loop").lexeme;
    }
    consume(TokenType::TOK_IN, "Expected 'in' after for loop variables");
    ExprPtr expr = parseExpr();
    consume(TokenType::TOK_DO, "Expected 'do' after iterable expression");
    vector<StmtPtr> body = parseBlock();
    consume(TokenType::TOK_END, "Expected 'end' to close 'for' loop");

    auto s = make_unique<Stmt>();
    s->kind = StmtKind::ForIn;
    s->forVar1 = v1.lexeme;
    s->forVar2 = v2;
    s->iterable = move(expr);
    s->body = move(body);
    s->line = ln;
    return s;
}

// ── print ( expr ) ────────────────────────────────────────────────────────
StmtPtr Parser::parsePrint() {
    int ln = tokens_[pos_ - 1].line;
    consume(TokenType::TOK_LPAREN, "Expected '(' after 'print'");
    ExprPtr e = parseExpr();
    consume(TokenType::TOK_RPAREN, "Expected ')' after print argument");
    auto s = make_unique<Stmt>();
    s->kind = StmtKind::Print;
    s->printExpr = move(e);
    s->line = ln;
    return s;
}

// ── local function name(params): retType ... end ──────────────────────────
StmtPtr Parser::parseFuncDecl() {
    int ln = tokens_[pos_ - 2].line; // line of 'local'

    Token fname = consume(TokenType::TOK_IDENT, "Expected function name");
    consume(TokenType::TOK_LPAREN, "Expected '(' after function name");

    // Parse parameter list
    vector<FuncParam> params;
    if (!check(TokenType::TOK_RPAREN)) {
        do {
            Token pname = consume(TokenType::TOK_IDENT, "Expected parameter name");
            consume(TokenType::TOK_COLON, "Expected ':' after parameter name");
            string ptype = parseTypeName();
            params.push_back({pname.lexeme, ptype});
        } while (match(TokenType::TOK_COMMA));
    }
    consume(TokenType::TOK_RPAREN, "Expected ')' after parameters");

    // Return type annotation: ): retType
    string retType = "void";
    if (match(TokenType::TOK_COLON)) {
        retType = parseTypeName();
    }

    // Function body
    vector<StmtPtr> body = parseFuncBlock();
    consume(TokenType::TOK_END, "Expected 'end' to close function");

    auto s = make_unique<Stmt>();
    s->kind = StmtKind::FuncDecl;
    s->funcName = fname.lexeme;
    s->params = move(params);
    s->returnType = retType;
    s->body = move(body);
    s->line = ln;
    return s;
}

// ── return [expr] ─────────────────────────────────────────────────────────
StmtPtr Parser::parseReturn() {
    int ln = tokens_[pos_ - 1].line;
    auto s = make_unique<Stmt>();
    s->kind = StmtKind::Return;
    s->line = ln;

    // If the next token is 'end' or EOF, it's a bare return
    if (!isAtEnd() && !check(TokenType::TOK_END)
        && !check(TokenType::TOK_ELSE) && !check(TokenType::TOK_ELSEIF)) {
        s->returnExpr = parseExpr();
    }
    return s;
}

// ══════════════════════════════════════════════════════════════════════════
//  EXPRESSION PARSERS
// ══════════════════════════════════════════════════════════════════════════

ExprPtr Parser::parseExpr()       { return parseLogical(); }

ExprPtr Parser::parseLogical() {
    ExprPtr left = parseComparison();
    while (check(TokenType::TOK_AND) || check(TokenType::TOK_OR)) {
        string op = current().lexeme;
        int ln = current().line;
        pos_++;
        ExprPtr right = parseComparison();
        left = Expr::makeBinary(op, move(left), move(right), ln);
    }
    return left;
}

ExprPtr Parser::parseComparison() {
    ExprPtr left = parseTerm();
    while (check(TokenType::TOK_EQ)  || check(TokenType::TOK_NEQ) ||
           check(TokenType::TOK_LT)  || check(TokenType::TOK_GT)  ||
           check(TokenType::TOK_LE)  || check(TokenType::TOK_GE))
    {
        string op = current().lexeme;
        int ln = current().line;
        pos_++;
        ExprPtr right = parseTerm();
        left = Expr::makeBinary(op, move(left), move(right), ln);
    }
    return left;
}

ExprPtr Parser::parseTerm() {
    ExprPtr left = parseFactor();
    while (check(TokenType::TOK_PLUS) || check(TokenType::TOK_MINUS)) {
        string op = current().lexeme;
        int ln = current().line;
        pos_++;
        ExprPtr right = parseFactor();
        left = Expr::makeBinary(op, move(left), move(right), ln);
    }
    return left;
}

ExprPtr Parser::parseFactor() {
    ExprPtr left = parseUnary();
    while (check(TokenType::TOK_STAR) || check(TokenType::TOK_SLASH) || check(TokenType::TOK_MOD)) {
        string op = current().lexeme;
        int ln = current().line;
        pos_++;
        ExprPtr right = parseUnary();
        left = Expr::makeBinary(op, move(left), move(right), ln);
    }
    return left;
}

ExprPtr Parser::parseUnary() {
    if (check(TokenType::TOK_MINUS)) {
        int ln = current().line; pos_++;
        return Expr::makeUnary("-", parseUnary(), ln);
    }
    if (check(TokenType::TOK_NOT)) {
        int ln = current().line; pos_++;
        return Expr::makeUnary("not", parseUnary(), ln);
    }
    return parsePrimary();
}

ExprPtr Parser::parsePrimary() {
    // Number literal
    if (check(TokenType::TOK_NUMBER)) {
        int val = stoi(current().lexeme);
        int ln  = current().line;
        pos_++;
        return Expr::makeNumber(val, ln);
    }
    // Bool literals
    if (match(TokenType::TOK_TRUE))  return Expr::makeBool(true,  tokens_[pos_-1].line);
    if (match(TokenType::TOK_FALSE)) return Expr::makeBool(false, tokens_[pos_-1].line);
    if (match(TokenType::TOK_STRING)) return Expr::makeString(tokens_[pos_-1].lexeme, tokens_[pos_-1].line);

    // Identifier or function call
    if (check(TokenType::TOK_IDENT)) {
        string n = current().lexeme;
        int ln = current().line;
        pos_++;

        ExprPtr expr = Expr::makeIdent(n, ln);

        // Parse postfix operations: function calls `(...)` or member access `.prop`
        while (true) {
            if (check(TokenType::TOK_LPAREN)) {
                if (expr->kind != ExprKind::Ident && expr->kind != ExprKind::MemberAccess)
                    throw ParseError("Invalid function call base", current().line);
                pos_++; // consume '('
                vector<ExprPtr> args;
                if (!check(TokenType::TOK_RPAREN)) {
                    args.push_back(parseExpr());
                    while (match(TokenType::TOK_COMMA)) {
                        args.push_back(parseExpr());
                    }
                }
                consume(TokenType::TOK_RPAREN, "Expected ')' after arguments");
                // The name would technically be wrong here if calling `data.method()`, 
                // but since it's a subset without methods, we only allow `ident()`
                if (expr->kind == ExprKind::Ident) {
                    expr = Expr::makeFuncCall(expr->name, move(args), ln);
                } else {
                    throw ParseError("Method calls not supported in subset", current().line);
                }
            } else if (match(TokenType::TOK_DOT)) {
                Token prop = consume(TokenType::TOK_IDENT, "Expected property name after '.'");
                expr = Expr::makeMemberAccess(move(expr), prop.lexeme, current().line);
            } else if (match(TokenType::TOK_LBRACKET)) {
                ExprPtr idx = parseExpr();
                consume(TokenType::TOK_RBRACKET, "Expected ']' after array index");
                expr = Expr::makeArrayIndex(move(expr), move(idx), current().line);
            } else {
                break;
            }
        }
        return expr;
    }
    // Array or Struct literal
    if (match(TokenType::TOK_LBRACE)) {
        int ln = tokens_[pos_-1].line;
        
        // Empty literal
        if (check(TokenType::TOK_RBRACE)) {
            pos_++;
            return Expr::makeArrayLiteral({}, ln);
        }

        // Peek to see if it's a struct literal: { ident : ... }
        if (check(TokenType::TOK_IDENT) && peek(1).type == TokenType::TOK_COLON) {
            vector<string> names;
            vector<ExprPtr> values;
            do {
                names.push_back(consume(TokenType::TOK_IDENT, "Expected field name").lexeme);
                consume(TokenType::TOK_COLON, "Expected ':' after field name");
                values.push_back(parseExpr());
            } while (match(TokenType::TOK_COMMA));
            consume(TokenType::TOK_RBRACE, "Expected '}' closing struct literal");
            return Expr::makeStructLiteral(move(names), move(values), ln);
        } else {
            // Array literal
            vector<ExprPtr> elements;
            do {
                elements.push_back(parseExpr());
            } while (match(TokenType::TOK_COMMA));
            consume(TokenType::TOK_RBRACE, "Expected '}' closing array literal");
            return Expr::makeArrayLiteral(move(elements), ln);
        }
    }
    // Grouped expression
    if (match(TokenType::TOK_LPAREN)) {
        ExprPtr e = parseExpr();
        consume(TokenType::TOK_RPAREN, "Expected ')' after expression");
        return e;
    }

    throw ParseError(
        "Expected expression, got '" + current().lexeme + "'", current().line);
}
