#pragma once
#include <string>
#include <vector>
#include <memory>
#include <cstdlib>
#include <sstream>

using namespace std;

#if __cplusplus < 201402L
namespace std {
    template<typename T, typename... Args>
    unique_ptr<T> make_unique(Args&&... args) {
        return unique_ptr<T>(new T(forward<Args>(args)...));
    }
}
#endif

namespace std {
    template <typename T>
    inline string to_string(const T& val) {
        ostringstream os;
        os << val;
        return os.str();
    }
    inline int stoi(const string& str) {
        int result = 0;
        istringstream(str) >> result;
        return result;
    }
}

// ── Forward declarations ───────────────────────────────────────────────────
struct Expr;
struct Stmt;
using ExprPtr = unique_ptr<Expr>;
using StmtPtr = unique_ptr<Stmt>;

// ══════════════════════════════════════════════════════════════════════════
//  EXPRESSIONS
// ══════════════════════════════════════════════════════════════════════════

enum class ExprKind {
    Number,     // 42
    BoolLit,    // true / false
    StringLit,  // "hello"
    Ident,      // x
    Unary,      // -x  /  not x
    Binary,     // x + y, x == y, x and y
    FuncCall,   // foo(a, b)
    MemberAccess,// data.health
    ArrayLiteral,// {1, 2, 3}
    ArrayIndex,  // array[0]
    StructLiteral // { x: 1, y: 2 }
};

struct Expr {
    ExprKind    kind;
    string      resolvedType;   // filled in by semantic analyser
    int         line;

    // Number literal
    int         numValue  = 0;

    // Bool literal
    bool        boolValue = false;

    // String literal
    string      stringValue;

    // Identifier / FuncCall name
    string name;

    // Unary  (op + operand)
    string  op;
    ExprPtr operand;

    // MemberAccess property name
    string  propertyName;

    // Binary (op + left + right)
    ExprPtr left;
    ExprPtr right;

    // FuncCall arguments
    vector<ExprPtr> args;

    // Array elements/index
    vector<ExprPtr> elements;
    ExprPtr         indexExpr;

    // Struct fields
    vector<string>  fieldNames;
    vector<ExprPtr> fieldValues;

    // ── Factories ──────────────────────────────────────────────────────────
    static ExprPtr makeNumber(int v, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::Number; e->numValue = v; e->line = ln;
        return e;
    }
    static ExprPtr makeBool(bool v, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::BoolLit; e->boolValue = v; e->line = ln;
        return e;
    }
    static ExprPtr makeString(const string& s, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::StringLit; e->stringValue = s; e->line = ln;
        return e;
    }
    static ExprPtr makeIdent(const string& n, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::Ident; e->name = n; e->line = ln;
        return e;
    }
    static ExprPtr makeUnary(const string& o, ExprPtr operand, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::Unary; e->op = o;
        e->operand = move(operand); e->line = ln;
        return e;
    }
    static ExprPtr makeBinary(const string& o, ExprPtr l, ExprPtr r, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::Binary; e->op = o;
        e->left = move(l); e->right = move(r); e->line = ln;
        return e;
    }
    static ExprPtr makeFuncCall(const string& name, vector<ExprPtr> args, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::FuncCall; e->name = name;
        e->args = move(args); e->line = ln;
        return e;
    }
    static ExprPtr makeMemberAccess(ExprPtr obj, const string& prop, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::MemberAccess; e->operand = move(obj);
        e->propertyName = prop; e->line = ln;
        return e;
    }
    static ExprPtr makeArrayLiteral(vector<ExprPtr> elements, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::ArrayLiteral; e->elements = move(elements);
        e->line = ln;
        return e;
    }
    static ExprPtr makeArrayIndex(ExprPtr array, ExprPtr index, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::ArrayIndex; e->operand = move(array);
        e->indexExpr = move(index); e->line = ln;
        return e;
    }
    static ExprPtr makeStructLiteral(vector<string> names, vector<ExprPtr> values, int ln) {
        auto e = make_unique<Expr>();
        e->kind = ExprKind::StructLiteral;
        e->fieldNames = move(names);
        e->fieldValues = move(values);
        e->line = ln;
        return e;
    }
};

// ══════════════════════════════════════════════════════════════════════════
//  TYPES
// ══════════════════════════════════════════════════════════════════════════
struct TypeField {
    string name;
    string type;
};

// ══════════════════════════════════════════════════════════════════════════
//  FUNCTION PARAMETER
// ══════════════════════════════════════════════════════════════════════════
struct FuncParam {
    string name;
    string type;   // "int" or "bool"
};

// ══════════════════════════════════════════════════════════════════════════
//  STATEMENTS
// ══════════════════════════════════════════════════════════════════════════

enum class StmtKind {
    TypeDecl,   // type Name = { f: type }
    LocalDecl,  // local x : int = expr
    Assign,     // expr = expr (e.g. x = 10, data.health = 5)
    CompoundAssign, // expr -= expr
    If,         // if expr then ... elseif ... else ... end
    While,      // while expr do ... end
    ForIn,      // for k, v in expr do ... end
    Print,      // print(expr)
    FuncDecl,   // local function name(params): retType ... end
    Return,     // return expr
    Break       // break
};

// Represents one elseif or else branch
struct Branch {
    ExprPtr         condition;   // nullptr for 'else'
    vector<StmtPtr> body;
};

struct Stmt {
    StmtKind    kind;
    int         line;

    // LocalDecl
    string varName;
    string declaredType;   // "int" or "bool"
    ExprPtr     initExpr;

    // Assign / CompoundAssign
    ExprPtr targetExpr;   // replaces varName
    string  assignOp;     // "-=" for CompoundAssign

    // TypeDecl
    string typeName;
    vector<TypeField> typeFields;

    // If / While / ForIn
    ExprPtr               condition;
    vector<StmtPtr>       body;
    vector<Branch>        branches;   // elseif / else for If
    
    string forVar1;
    string forVar2;
    ExprPtr iterable;

    // Print
    ExprPtr printExpr;

    // FuncDecl
    string              funcName;
    vector<FuncParam>   params;
    string              returnType;   // "int", "bool", or "void"
    // body is reused for the function body

    // Return
    ExprPtr returnExpr;   // nullptr for bare "return"
};
