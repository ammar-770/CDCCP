#include "codegen.h"

using namespace std;

vector<IRInstr> CodeGen::generate(const vector<StmtPtr>& program) {
    code_.clear();
    labelCounter_ = 0;
    for (const auto& s : program) genStmt(*s);
    emit("HALT");
    return code_;
}

string CodeGen::freshLabel(const string& prefix) {
    return prefix + "_" + to_string(labelCounter_++);
}

void CodeGen::emit(const string& op, const string& arg) {
    code_.emplace_back(op, arg);
}

// ══════════════════════════════════════════════════════════════════════════
//  STATEMENT CODE GENERATION
// ══════════════════════════════════════════════════════════════════════════
void CodeGen::genStmt(const Stmt& stmt) {
    switch (stmt.kind) {

    case StmtKind::TypeDecl:
        // No IR generated for struct layout in this simple model
        break;

    case StmtKind::LocalDecl:
        genExpr(*stmt.initExpr);
        emit("STORE", stmt.varName);
        break;

    case StmtKind::Assign:
        genExpr(*stmt.initExpr);
        if (stmt.targetExpr->kind == ExprKind::Ident) {
            emit("STORE", stmt.targetExpr->name);
        } else if (stmt.targetExpr->kind == ExprKind::MemberAccess) {
            genExpr(*stmt.targetExpr->operand);
            emit("STORE_FIELD", stmt.targetExpr->propertyName);
        } else if (stmt.targetExpr->kind == ExprKind::ArrayIndex) {
            genExpr(*stmt.targetExpr->operand);
            genExpr(*stmt.targetExpr->indexExpr);
            emit("STORE_INDEX");
        }
        break;

    case StmtKind::CompoundAssign:
        genExpr(*stmt.targetExpr);
        genExpr(*stmt.initExpr);
        if (stmt.assignOp == "-=") emit("SUB");
        else if (stmt.assignOp == "+=") emit("ADD");

        if (stmt.targetExpr->kind == ExprKind::Ident) {
            emit("STORE", stmt.targetExpr->name);
        } else if (stmt.targetExpr->kind == ExprKind::MemberAccess) {
            genExpr(*stmt.targetExpr->operand);
            emit("STORE_FIELD", stmt.targetExpr->propertyName);
        } else if (stmt.targetExpr->kind == ExprKind::ArrayIndex) {
            genExpr(*stmt.targetExpr->operand);
            genExpr(*stmt.targetExpr->indexExpr);
            emit("STORE_INDEX");
        }
        break;

    case StmtKind::If: {
        string endLabel = freshLabel("if_end");

        string nextLabel = freshLabel("if_next");
        genExpr(*stmt.condition);
        emit("JUMPF", nextLabel);
        for (const auto& s : stmt.body) genStmt(*s);
        emit("JUMP", endLabel);
        emit("LABEL", nextLabel);

        for (const auto& branch : stmt.branches) {
            if (branch.condition) {
                string brNext = freshLabel("if_next");
                genExpr(*branch.condition);
                emit("JUMPF", brNext);
                for (const auto& s : branch.body) genStmt(*s);
                emit("JUMP", endLabel);
                emit("LABEL", brNext);
            } else {
                for (const auto& s : branch.body) genStmt(*s);
            }
        }

        emit("LABEL", endLabel);
        break;
    }

    case StmtKind::While: {
        string loopStart = freshLabel("while_start");
        string loopEnd   = freshLabel("while_end");

        emit("LABEL", loopStart);
        genExpr(*stmt.condition);
        emit("JUMPF", loopEnd);
        
        loopStack_.push_back(loopEnd);
        for (const auto& s : stmt.body) genStmt(*s);
        loopStack_.pop_back();

        emit("JUMP", loopStart);
        emit("LABEL", loopEnd);
        break;
    }

    case StmtKind::ForIn: {
        genExpr(*stmt.iterable);
        emit("ITER_INIT");
        string loopStart = freshLabel("for_start");
        string loopEnd   = freshLabel("for_end");

        emit("LABEL", loopStart);
        emit("ITER_NEXT", loopEnd);
        emit("STORE", stmt.forVar1);
        if (!stmt.forVar2.empty()) emit("STORE", stmt.forVar2);

        loopStack_.push_back(loopEnd);
        for (const auto& s : stmt.body) genStmt(*s);
        loopStack_.pop_back();
        
        emit("JUMP", loopStart);
        emit("LABEL", loopEnd);
        break;
    }

    case StmtKind::Print:
        genExpr(*stmt.printExpr);
        emit("PRINT");
        break;

    case StmtKind::FuncDecl: {
        // Generate: JUMP past function body, LABEL func_name, body, RET, LABEL func_end
        string funcEnd = freshLabel("func_end");
        emit("JUMP", funcEnd);  // skip function body in normal flow
        emit("LABEL", stmt.funcName);

        // Function body
        for (const auto& s : stmt.body) genStmt(*s);

        // Implicit return for void functions
        emit("RET");
        emit("LABEL", funcEnd);
        break;
    }

    case StmtKind::Return:
        if (stmt.returnExpr) {
            genExpr(*stmt.returnExpr);
        }
        emit("RET");
        break;

    case StmtKind::Break:
        if (!loopStack_.empty()) {
            emit("JUMP", loopStack_.back());
        }
        break;

    } // switch
}

// ══════════════════════════════════════════════════════════════════════════
//  EXPRESSION CODE GENERATION
// ══════════════════════════════════════════════════════════════════════════
void CodeGen::genExpr(const Expr& expr) {
    switch (expr.kind) {

    case ExprKind::Number:
        emit("PUSH_INT", to_string(expr.numValue));
        break;

    case ExprKind::BoolLit:
        emit("PUSH_BOOL", expr.boolValue ? "1" : "0");
        break;

    case ExprKind::StringLit:
        emit("PUSH_STRING", expr.stringValue);
        break;

    case ExprKind::Ident:
        emit("LOAD", expr.name);
        break;

    case ExprKind::MemberAccess:
        genExpr(*expr.operand);
        emit("LOAD_FIELD", expr.propertyName);
        break;

    case ExprKind::ArrayLiteral:
        for (const auto& el : expr.elements) genExpr(*el);
        emit("NEW_ARRAY", to_string(expr.elements.size()));
        break;

    case ExprKind::StructLiteral:
        // Push values in order
        for (size_t i = 0; i < expr.fieldNames.size(); ++i) {
            genExpr(*expr.fieldValues[i]);
        }
        // Emit NEW_STRUCT with the type name so the VM knows the field mapping
        emit("NEW_STRUCT", expr.resolvedType);
        break;

    case ExprKind::ArrayIndex:
        genExpr(*expr.operand);
        genExpr(*expr.indexExpr);
        emit("LOAD_INDEX");
        break;

    case ExprKind::Unary:
        genExpr(*expr.operand);
        if      (expr.op == "-")   emit("NEG");
        else if (expr.op == "not") emit("NOT");
        break;

    case ExprKind::Binary:
        genExpr(*expr.left);
        genExpr(*expr.right);
        if      (expr.op == "+")   emit("ADD");
        else if (expr.op == "-")   emit("SUB");
        else if (expr.op == "*")   emit("MUL");
        else if (expr.op == "/")   emit("DIV");
        else if (expr.op == "%")   emit("MOD");
        else if (expr.op == "==")  emit("EQ");
        else if (expr.op == "~=")  emit("NEQ");
        else if (expr.op == "<")   emit("LT");
        else if (expr.op == ">")   emit("GT");
        else if (expr.op == "<=")  emit("LE");
        else if (expr.op == ">=")  emit("GE");
        else if (expr.op == "and") emit("AND");
        else if (expr.op == "or")  emit("OR");
        break;

    case ExprKind::FuncCall:
        // Push arguments onto the stack
        for (const auto& arg : expr.args) {
            genExpr(*arg);
        }
        emit("CALL", expr.name);
        break;
    }
}
