#pragma once
#include "ast.h"
#include <string>
#include <vector>

using namespace std;

// ── One IR instruction ─────────────────────────────────────────────────────
struct IRInstr {
    string op;      // e.g. "PUSH_INT", "LOAD", "ADD"
    string arg;     // optional argument

    IRInstr(string o, string a = "")
        : op(move(o)), arg(move(a)) {}

    string toString() const {
        return arg.empty() ? op : op + "  " + arg;
    }
};

// ── Code generator ─────────────────────────────────────────────────────────
class CodeGen {
public:
    vector<IRInstr> generate(const vector<StmtPtr>& program);

private:
    vector<IRInstr> code_;
    int                  labelCounter_ = 0;
    vector<string>       loopStack_; // Stack of break targets

    string freshLabel(const string& prefix);
    void emit(const string& op, const string& arg = "");

    void genStmt(const Stmt& stmt);
    void genExpr(const Expr& expr);
};
