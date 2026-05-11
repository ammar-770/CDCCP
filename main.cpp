#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "codegen.h"

using namespace std;

static void printIndent(int indent) {
    for (int i = 0; i < indent; i++) cout << "  ";
}

static void printAstExpr(const Expr& expr, int indent) {
    printIndent(indent);
    switch (expr.kind) {
        case ExprKind::Number:  cout << "[Expr: Number] " << expr.numValue << "\n"; break;
        case ExprKind::BoolLit: cout << "[Expr: Bool] " << (expr.boolValue ? "true" : "false") << "\n"; break;
        case ExprKind::StringLit: cout << "[Expr: String] " << expr.stringValue << "\n"; break;
        case ExprKind::Ident:   cout << "[Expr: Ident] " << expr.name << "\n"; break;
        case ExprKind::Unary:
            cout << "[Expr: Unary] " << expr.op << "\n";
            printAstExpr(*expr.operand, indent + 1);
            break;
        case ExprKind::Binary:
            cout << "[Expr: Binary] " << expr.op << "\n";
            printAstExpr(*expr.left, indent + 1);
            printAstExpr(*expr.right, indent + 1);
            break;
        case ExprKind::FuncCall:
            cout << "[Expr: FuncCall] " << expr.name << " (" << expr.args.size() << " args)\n";
            for (const auto& a : expr.args) printAstExpr(*a, indent + 1);
            break;
        case ExprKind::MemberAccess:
            cout << "[Expr: MemberAccess] ." << expr.propertyName << "\n";
            printAstExpr(*expr.operand, indent + 1);
            break;
        case ExprKind::ArrayLiteral:
            cout << "[Expr: ArrayLiteral] (" << expr.elements.size() << " elements)\n";
            for (const auto& el : expr.elements) printAstExpr(*el, indent + 1);
            break;
        case ExprKind::ArrayIndex:
            cout << "[Expr: ArrayIndex]\n";
            printIndent(indent+1); cout << "Array:\n";
            printAstExpr(*expr.operand, indent + 2);
            printIndent(indent+1); cout << "Index:\n";
            printAstExpr(*expr.indexExpr, indent + 2);
            break;
        case ExprKind::StructLiteral:
            cout << "[Expr: StructLiteral] (" << expr.fieldNames.size() << " fields)\n";
            for (size_t i = 0; i < expr.fieldNames.size(); i++) {
                printIndent(indent + 1);
                cout << "." << expr.fieldNames[i] << ":\n";
                printAstExpr(*expr.fieldValues[i], indent + 2);
            }
            break;
    }
}

static void printAstStmt(const Stmt& stmt, int indent) {
    printIndent(indent);
    switch (stmt.kind) {
        case StmtKind::TypeDecl:
            cout << "[Stmt: TypeDecl] " << stmt.typeName << " = {";
            for (size_t i = 0; i < stmt.typeFields.size(); i++) {
                if (i > 0) cout << ", ";
                cout << stmt.typeFields[i].name << ": " << stmt.typeFields[i].type;
            }
            cout << "}\n";
            break;
        case StmtKind::LocalDecl:
            cout << "[Stmt: LocalDecl] " << stmt.varName;
            if (stmt.declaredType.empty()) cout << " (type inferred)";
            else cout << " : " << stmt.declaredType;
            cout << "\n";
            printAstExpr(*stmt.initExpr, indent + 1);
            break;
        case StmtKind::Assign:
            cout << "[Stmt: Assign]\n";
            printAstExpr(*stmt.targetExpr, indent + 1);
            printAstExpr(*stmt.initExpr, indent + 1);
            break;
        case StmtKind::CompoundAssign:
            cout << "[Stmt: CompoundAssign] " << stmt.assignOp << "\n";
            printAstExpr(*stmt.targetExpr, indent + 1);
            printAstExpr(*stmt.initExpr, indent + 1);
            break;
        case StmtKind::If:
            cout << "[Stmt: If]\n";
            printIndent(indent+1); cout << "Condition:\n";
            printAstExpr(*stmt.condition, indent + 2);
            printIndent(indent+1); cout << "Then branch:\n";
            for (const auto& s : stmt.body) printAstStmt(*s, indent + 2);
            for (const auto& br : stmt.branches) {
                if (br.condition) {
                    printIndent(indent+1); cout << "ElseIf branch:\n";
                    printAstExpr(*br.condition, indent + 2);
                } else {
                    printIndent(indent+1); cout << "Else branch:\n";
                }
                for (const auto& s : br.body) printAstStmt(*s, indent + 2);
            }
            break;
        case StmtKind::While:
            cout << "[Stmt: While]\n";
            printIndent(indent+1); cout << "Condition:\n";
            printAstExpr(*stmt.condition, indent + 2);
            printIndent(indent+1); cout << "Body:\n";
            for (const auto& s : stmt.body) printAstStmt(*s, indent + 2);
            break;
        case StmtKind::ForIn:
            cout << "[Stmt: ForIn] " << stmt.forVar1;
            if (!stmt.forVar2.empty()) cout << ", " << stmt.forVar2;
            cout << " in\n";
            printIndent(indent+1); cout << "Iterable:\n";
            printAstExpr(*stmt.iterable, indent + 2);
            printIndent(indent+1); cout << "Body:\n";
            for (const auto& s : stmt.body) printAstStmt(*s, indent + 2);
            break;
        case StmtKind::Print:
            cout << "[Stmt: Print]\n";
            printAstExpr(*stmt.printExpr, indent + 1);
            break;
        case StmtKind::FuncDecl:
            cout << "[Stmt: FuncDecl] " << stmt.funcName << "(";
            for (int i = 0; i < (int)stmt.params.size(); i++) {
                if (i > 0) cout << ", ";
                cout << stmt.params[i].name << ":" << stmt.params[i].type;
            }
            cout << ") : " << stmt.returnType << "\n";
            printIndent(indent+1); cout << "Body:\n";
            for (const auto& s : stmt.body) printAstStmt(*s, indent + 2);
            break;
        case StmtKind::Return:
            cout << "[Stmt: Return]\n";
            if (stmt.returnExpr) printAstExpr(*stmt.returnExpr, indent + 1);
            break;
        case StmtKind::Break:
            cout << "[Stmt: Break]\n";
            break;
    }
}

static string readFile(const string& path) {
    ifstream f(path);
    if (!f.is_open()) {
        cerr << "Error: Cannot open file '" << path << "'\n";
        exit(1);
    }
    ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static void printBanner(const string& title) {
    cout << "\n";
    cout << "╔══════════════════════════════════════════╗\n";
    cout << "║  " << left << setw(41) << title << "║\n";
    cout << "╚══════════════════════════════════════════╝\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: luauc <file.luau>\n";
        return 1;
    }

    string source = readFile(argv[1]);

    cout << "Luau Subset Compiler  |  ABC Tech Embedded Systems\n";

    // ── Phase 1: Lexer ─────────────────────────────────────────────────────
    printBanner("Phase 1: Lexical Analysis");
    Lexer lexer(source);
    vector<Token> tokens;
    try {
        tokens = lexer.tokenize();
    } catch (...) {
        cerr << "[LEXER] Unexpected failure\n";
        return 1;
    }

    // Check for lexer errors
    for (const auto& tok : tokens) {
        if (tok.type == TokenType::TOK_ERROR) {
            cerr << "[LEXER ERROR] Line " << tok.line
                      << ": " << tok.lexeme << "\n";
            return 1;
        }
    }

    // Print token stream
    for (const auto& tok : tokens) {
        if (tok.type == TokenType::TOK_EOF) break;
        cout << "  [" << left << setw(14)
                  << tokenTypeName(tok.type) << "]  '"
                  << tok.lexeme << "'  (line " << tok.line << ")\n";
    }

    // ── Phase 2: Parser ────────────────────────────────────────────────────
    printBanner("Phase 2: Parsing (AST)");
    vector<StmtPtr> ast;
    try {
        Parser parser(tokens);
        ast = parser.parse();
        cout << "  Parse successful — " << ast.size() << " top-level statement(s)\n";
        cout << "\n  --- Abstract Syntax Tree (AST) --- \n";
        for (const auto& s : ast) {
            printAstStmt(*s, 2);
        }
        cout << "  ---------------------------------- \n";
    } catch (const ParseError& e) {
        cerr << "[SYNTAX ERROR] Line " << e.line << ": " << e.what() << "\n";
        return 1;
    }

    // ── Phase 3: Semantic Analysis + Type Checking ─────────────────────────
    printBanner("Phase 3: Semantic + Type Checking");
    try {
        SemanticAnalyzer sem;
        sem.analyze(ast);
        cout << "  All type checks passed\n";
    } catch (const SemanticError& e) {
        cerr << "[TYPE ERROR] Line " << e.line << ": " << e.what() << "\n";
        return 1;
    }

    // ── Phase 4: IR Code Generation ────────────────────────────────────────
    printBanner("Phase 4: IR Code Generation");
    CodeGen cg;
    auto ir = cg.generate(ast);

    cout << "  Generated " << ir.size() << " instruction(s):\n\n";
    for (int i = 0; i < (int)ir.size(); i++) {
        // LABEL lines get no line number prefix for readability
        if (ir[i].op == "LABEL") {
            cout << "  " << ir[i].arg << ":\n";
        } else {
            cout << "  " << setw(4) << i << "  "
                      << ir[i].toString() << "\n";
        }
    }

    cout << "\nCompilation successful.\n";
    return 0;
}
