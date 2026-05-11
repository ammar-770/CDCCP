#include "semantic.h"
#include <iostream>

using namespace std;

void SemanticAnalyzer::analyze(const vector<StmtPtr>& program) {
    pushScope();
    currentFuncReturnType_ = "";
    for (const auto& stmt : program) checkStmt(stmt);
    popScope();
}

void SemanticAnalyzer::pushScope() { scopes_.push_back({}); }
void SemanticAnalyzer::popScope()  { scopes_.pop_back(); }

void SemanticAnalyzer::declareVar(const string& name,
                                   const string& type, int line) {
    auto& top = scopes_.back();
    if (top.count(name))
        throw SemanticError(
            "Variable '" + name + "' already declared in this scope", line);
    top[name] = {name, type, line};
}

const Symbol& SemanticAnalyzer::lookupVar(const string& name, int line) const {
    for (int i = (int)scopes_.size() - 1; i >= 0; i--) {
        auto it = scopes_[i].find(name);
        if (it != scopes_[i].end()) return it->second;
    }
    throw SemanticError("Undeclared variable '" + name + "'", line);
}

bool SemanticAnalyzer::varExists(const string& name) const {
    for (int i = (int)scopes_.size() - 1; i >= 0; i--)
        if (scopes_[i].count(name)) return true;
    return false;
}

// ══════════════════════════════════════════════════════════════════════════
//  STATEMENT CHECKS
// ══════════════════════════════════════════════════════════════════════════
void SemanticAnalyzer::checkStmt(const StmtPtr& stmt) {
    switch (stmt->kind) {

    case StmtKind::TypeDecl: {
        cout << "  [TypeCheck] TypeDecl: registering custom type '" << stmt->typeName << "'\n";
        StructType st;
        st.name = stmt->typeName;
        for (const auto& f : stmt->typeFields) {
            st.fields[f.name] = f.type;
        }
        structs_[st.name] = st;
        break;
    }

    case StmtKind::LocalDecl: {
        string exprType = checkExpr(*stmt->initExpr);
        string finalType = stmt->declaredType.empty() ? exprType : stmt->declaredType;

        if (stmt->declaredType.empty()) {
            cout << "  [TypeCheck] LocalDecl: inferring '" << stmt->varName << "' as type '" << exprType << "'\n";
        } else {
            cout << "  [TypeCheck] LocalDecl: validating '" << stmt->varName << "' with expression type '" << exprType << "'\n";

            if (exprType != stmt->declaredType)
                throw SemanticError(
                    "Type mismatch in declaration of '" + stmt->varName +
                    "': declared as '" + stmt->declaredType +
                    "' but got '" + exprType + "'",
                    stmt->line);
        }

        declareVar(stmt->varName, finalType, stmt->line);
        cout << "  [SymbolTable] Added '" << stmt->varName << "' of type '" << finalType << "'\n";
        break;
    }

    case StmtKind::Assign: {
        string targetType = checkExpr(*stmt->targetExpr);
        string exprType = checkExpr(*stmt->initExpr);
        string tName = "(member)";
        if (stmt->targetExpr->kind == ExprKind::Ident) tName = stmt->targetExpr->name;
        else if (stmt->targetExpr->kind == ExprKind::ArrayIndex) tName = "(array index)";
        
        cout << "  [TypeCheck] Assign: validating '" << tName << "' (type " << targetType << ") with expression type '" << exprType << "'\n";

        if (exprType != targetType)
            throw SemanticError(
                "Type mismatch: cannot assign '" + exprType +
                "' to '" + tName + "' of type '" + targetType + "'",
                stmt->line);
        break;
    }

    case StmtKind::CompoundAssign: {
        string targetType = checkExpr(*stmt->targetExpr);
        string exprType = checkExpr(*stmt->initExpr);
        string tName = "(member)";
        if (stmt->targetExpr->kind == ExprKind::Ident) tName = stmt->targetExpr->name;
        else if (stmt->targetExpr->kind == ExprKind::ArrayIndex) tName = "(array index)";
        
        cout << "  [TypeCheck] CompoundAssign: '" << stmt->assignOp << "' on '" << tName << "' expects int, got '" << exprType << "'\n";
        
        if (targetType != "int" || exprType != "int")
            throw SemanticError(
                "Compound assignment requires 'int' operands",
                stmt->line);
        break;
    }

    case StmtKind::If: {
        string condType = checkExpr(*stmt->condition);
        if (condType != "bool")
            throw SemanticError(
                "If condition must be 'bool', got '" + condType + "'",
                stmt->line);

        pushScope();
        for (const auto& s : stmt->body) checkStmt(s);
        popScope();

        for (const auto& branch : stmt->branches) {
            if (branch.condition) {
                string bt = checkExpr(*branch.condition);
                if (bt != "bool")
                    throw SemanticError(
                        "Elseif condition must be 'bool', got '" + bt + "'",
                        stmt->line);
            }
            pushScope();
            for (const auto& s : branch.body) checkStmt(s);
            popScope();
        }
        break;
    }

    case StmtKind::While: {
        string condType = checkExpr(*stmt->condition);
        if (condType != "bool")
            throw SemanticError(
                "While condition must be 'bool', got '" + condType + "'",
                stmt->line);

        pushScope();
        for (const auto& s : stmt->body) checkStmt(s);
        popScope();
        break;
    }

    case StmtKind::ForIn: {
        string iterType = checkExpr(*stmt->iterable);
        if (iterType.length() < 2 || iterType.substr(iterType.length()-2) != "[]")
            throw SemanticError("Can only iterate over arrays, got '" + iterType + "'", stmt->line);
        string elemType = iterType.substr(0, iterType.length()-2);

        cout << "  [TypeCheck] ForIn: array elements inferred as '" << elemType << "'\n";

        pushScope();
        declareVar(stmt->forVar1, "int", stmt->line); // _ or index
        if (!stmt->forVar2.empty()) {
            declareVar(stmt->forVar2, elemType, stmt->line); // value
        }
        for (const auto& s : stmt->body) checkStmt(s);
        popScope();
        break;
    }

    case StmtKind::Print:
        checkExpr(*stmt->printExpr);
        break;

    case StmtKind::FuncDecl: {
        cout << "  [FuncDecl] Declaring function '" << stmt->funcName << "' returning '" << stmt->returnType << "'\n";

        // Register function signature
        FuncSignature sig;
        sig.returnType = stmt->returnType;
        for (const auto& p : stmt->params) {
            sig.paramTypes.push_back(p.type);
            sig.paramNames.push_back(p.name);
        }
        functions_[stmt->funcName] = sig;

        // Register function as a variable with type "function"
        declareVar(stmt->funcName, "function", stmt->line);

        // Type-check the body
        pushScope();
        string prevRetType = currentFuncReturnType_;
        currentFuncReturnType_ = stmt->returnType;

        for (const auto& p : stmt->params) {
            declareVar(p.name, p.type, stmt->line);
            cout << "  [SymbolTable] Param '" << p.name << "' of type '" << p.type << "'\n";
        }

        for (const auto& s : stmt->body) checkStmt(s);

        currentFuncReturnType_ = prevRetType;
        popScope();
        break;
    }

    case StmtKind::Return: {
        if (currentFuncReturnType_.empty())
            throw SemanticError("'return' outside of a function", stmt->line);

        if (stmt->returnExpr) {
            string retType = checkExpr(*stmt->returnExpr);
            cout << "  [TypeCheck] Return: expected '" << currentFuncReturnType_ << "', got '" << retType << "'\n";
            if (retType != currentFuncReturnType_)
                throw SemanticError(
                    "Return type mismatch: function expects '" + currentFuncReturnType_ +
                    "' but got '" + retType + "'",
                    stmt->line);
        } else {
            if (currentFuncReturnType_ != "void")
                throw SemanticError(
                    "Function expects return of type '" + currentFuncReturnType_ +
                    "' but got bare 'return'",
                    stmt->line);
        }
        break;
    }

    case StmtKind::Break:
        // Ideally check if inside loop, but for now just pass
        break;

    } // switch
}

// ══════════════════════════════════════════════════════════════════════════
//  EXPRESSION TYPE RESOLVER
// ══════════════════════════════════════════════════════════════════════════
string SemanticAnalyzer::checkExpr(Expr& expr) {
    string t;

    switch (expr.kind) {

    case ExprKind::Number:
        t = "int";
        break;

    case ExprKind::BoolLit:
        t = "bool";
        break;

    case ExprKind::StringLit:
        t = "string";
        break;

    case ExprKind::Ident: {
        const Symbol& sym = lookupVar(expr.name, expr.line);
        t = sym.type;
        break;
    }

    case ExprKind::MemberAccess: {
        string objType = checkExpr(*expr.operand);
        auto it = structs_.find(objType);
        if (it == structs_.end())
            throw SemanticError("Cannot access property '" + expr.propertyName + "' on non-struct type '" + objType + "'", expr.line);
        
        auto fit = it->second.fields.find(expr.propertyName);
        if (fit == it->second.fields.end())
            throw SemanticError("Struct '" + objType + "' has no field '" + expr.propertyName + "'", expr.line);
        
        t = fit->second;
        break;
    }

    case ExprKind::StructLiteral: {
        // 1. Resolve field types
        unordered_map<string, string> literalFields;
        for (size_t i = 0; i < expr.fieldNames.size(); ++i) {
            literalFields[expr.fieldNames[i]] = checkExpr(*expr.fieldValues[i]);
        }

        // 2. Try to find a matching defined struct
        string matchedType = "";
        for (const auto& pair : structs_) {
            const StructType& st = pair.second;
            if (st.fields.size() != literalFields.size()) continue;
            
            bool match = true;
            for (const auto& f : st.fields) {
                auto it = literalFields.find(f.first);
                if (it == literalFields.end() || it->second != f.second) {
                    match = false;
                    break;
                }
            }
            if (match) {
                matchedType = st.name;
                break;
            }
        }

        if (matchedType == "") {
            throw SemanticError("No defined struct type matches this initializer", expr.line);
        }
        t = matchedType;
        break;
    }

    case ExprKind::ArrayLiteral: {
        if (expr.elements.empty()) {
            t = "int[]"; // default fallback for empty array
        } else {
            string firstType = checkExpr(*expr.elements[0]);
            for (size_t i = 1; i < expr.elements.size(); ++i) {
                string currentType = checkExpr(*expr.elements[i]);
                if (currentType != firstType) {
                    throw SemanticError("Array literal contains mismatched types: '" + firstType + "' and '" + currentType + "'", expr.line);
                }
            }
            t = firstType + "[]";
        }
        break;
    }

    case ExprKind::ArrayIndex: {
        string arrayType = checkExpr(*expr.operand);
        string idxType = checkExpr(*expr.indexExpr);

        if (arrayType.length() < 2 || arrayType.substr(arrayType.length() - 2) != "[]") {
            throw SemanticError("Cannot index non-array type '" + arrayType + "'", expr.line);
        }
        if (idxType != "int") {
            throw SemanticError("Array index must be 'int', got '" + idxType + "'", expr.line);
        }
        t = arrayType.substr(0, arrayType.length() - 2);
        break;
    }

    case ExprKind::Unary: {
        string ot = checkExpr(*expr.operand);
        if (expr.op == "-") {
            if (ot != "int")
                throw SemanticError(
                    "Unary '-' requires 'int', got '" + ot + "'", expr.line);
            t = "int";
        } else {
            if (ot != "bool")
                throw SemanticError(
                    "Unary 'not' requires 'bool', got '" + ot + "'", expr.line);
            t = "bool";
        }
        break;
    }

    case ExprKind::Binary: {
        string lt = checkExpr(*expr.left);
        string rt = checkExpr(*expr.right);
        const string& op = expr.op;

        if (op=="+" || op=="-" || op=="*" || op=="/" || op=="%") {
            cout << "  [TypeCheck] Binary '" << op << "': ensuring operands '" << lt << "' and '" << rt << "' are 'int'\n";
            if (lt != "int" || rt != "int")
                throw SemanticError(
                    "Arithmetic operator '" + op +
                    "' requires 'int' operands, got '" + lt + "' and '" + rt + "'",
                    expr.line);
            t = "int";
        }
        else if (op=="<" || op==">" || op=="<=" || op==">=") {
            if (lt != "int" || rt != "int")
                throw SemanticError(
                    "Comparison '" + op +
                    "' requires 'int' operands, got '" + lt + "' and '" + rt + "'",
                    expr.line);
            t = "bool";
        }
        else if (op=="==" || op=="~=") {
            if (lt != rt)
                throw SemanticError(
                    "Cannot compare '" + lt + "' and '" + rt +
                    "' with '" + op + "' (types must match)",
                    expr.line);
            t = "bool";
        }
        else if (op=="and" || op=="or") {
            if (lt != "bool" || rt != "bool")
                throw SemanticError(
                    "Logical '" + op +
                    "' requires 'bool' operands, got '" + lt + "' and '" + rt + "'",
                    expr.line);
            t = "bool";
        }
        break;
    }

    case ExprKind::FuncCall: {
        auto it = functions_.find(expr.name);
        if (it == functions_.end())
            throw SemanticError("Undeclared function '" + expr.name + "'", expr.line);

        const FuncSignature& sig = it->second;
        cout << "  [TypeCheck] FuncCall: '" << expr.name << "' expects " << sig.paramTypes.size() << " arg(s)\n";

        if (expr.args.size() != sig.paramTypes.size())
            throw SemanticError(
                "Function '" + expr.name + "' expects " + to_string(sig.paramTypes.size()) +
                " argument(s) but got " + to_string(expr.args.size()),
                expr.line);

        for (int i = 0; i < (int)expr.args.size(); i++) {
            string argType = checkExpr(*expr.args[i]);
            if (argType != sig.paramTypes[i])
                throw SemanticError(
                    "Argument " + to_string(i+1) + " of '" + expr.name +
                    "' expects '" + sig.paramTypes[i] + "' but got '" + argType + "'",
                    expr.line);
        }

        t = sig.returnType;
        break;
    }

    } // switch

    expr.resolvedType = t;
    return t;
}
