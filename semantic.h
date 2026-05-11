#pragma once
#include "ast.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>

using namespace std;

struct SemanticError : public runtime_error {
    int line;
    SemanticError(const string& msg, int ln)
        : runtime_error(msg), line(ln) {}
};

struct Symbol {
    string name;
    string type;    // "int", "bool", or function signature
    int    declLine;
};

// Function signature stored in the symbol table
struct FuncSignature {
    string              returnType;
    vector<string>      paramTypes;
    vector<string>      paramNames;
};

struct StructType {
    string name;
    unordered_map<string, string> fields;
};

class SemanticAnalyzer {
public:
    void analyze(const vector<StmtPtr>& program);

private:
    vector<unordered_map<string, Symbol>> scopes_;
    unordered_map<string, FuncSignature>  functions_;
    unordered_map<string, StructType>     structs_;
    string currentFuncReturnType_;  // tracks expected return type during function body check

    void pushScope();
    void popScope();
    void declareVar(const string& name, const string& type, int line);
    const Symbol& lookupVar(const string& name, int line) const;
    bool varExists(const string& name) const;

    void        checkStmt(const StmtPtr& stmt);
    string      checkExpr(Expr& expr);
};
