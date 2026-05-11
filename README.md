# Luau Subset Compiler — `luauc`

> A multi-phase compiler for a statically-typed subset of Luau (Roblox's Lua variant), built in C++ with a browser-based GUI playground.
> Developed at **ABC Tech Embedded Systems**.

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Project Structure](#project-structure)
- [Compiler Pipeline](#compiler-pipeline)
- [Supported Language Features](#supported-language-features)
- [Building the Compiler](#building-the-compiler)
- [Usage](#usage)
- [Web GUI](#web-gui)
- [Example Programs](#example-programs)
- [Error Handling](#error-handling)
- [Test Suite](#test-suite)
- [Dependencies](#dependencies)

---

## Overview

`luauc` is a four-phase compiler that processes a statically-typed subset of the **Luau** language — the scripting language used by Roblox. It takes `.luau` source files through lexical analysis, parsing, semantic/type checking, and finally intermediate representation (IR) code generation.

The project also ships a **browser-based GUI** (served via a lightweight Python HTTP server) that lets users write and compile Luau code interactively in their browser, powered by the Monaco Editor.

---

## Features

- ✅ Full **4-phase compiler pipeline** (Lexer → Parser → Semantic Analyzer → IR Code Generator)
- ✅ **Static type checking** with type inference and explicit annotations
- ✅ Support for **struct/record types** (`type` declarations)
- ✅ **Arrays** with index access and literal syntax
- ✅ **Functions** with typed parameters and return types
- ✅ **Control flow**: `if/elseif/else`, `while`, `for...in`, `break`
- ✅ **Compound assignment operators** (`+=`, `-=`)
- ✅ Detailed **error messages** with line numbers for all phases
- ✅ Pretty-printed **AST output** for debugging
- ✅ **IR instruction listing** for the generated code
- ✅ **Browser-based GUI** with Monaco Editor and live terminal output

---

## Project Structure

```
.
├── main.cpp              # Entry point; orchestrates all compiler phases
├── token.h               # Token types and Token struct
├── lexer.h / lexer.cpp   # Phase 1 — Lexical Analysis
├── parser.h / parser.cpp # Phase 2 — Parsing & AST Construction
├── ast.h                 # AST node definitions (Expr, Stmt, etc.)
├── semantic.h / semantic.cpp  # Phase 3 — Semantic Analysis & Type Checking
├── codegen.h / codegen.cpp    # Phase 4 — IR Code Generation
├── Makefile              # Build configuration
├── server.py             # Python HTTP server for the GUI
├── requirements.txt      # Python dependencies
├── gui/
│   ├── index.html        # Browser-based compiler playground
│   ├── script.js         # Frontend logic (Monaco Editor integration)
│   └── style.css         # Styling (glassmorphism dark theme)
├── luauc.exe             # Pre-built Windows binary
└── *.luau                # Sample and test source files
```

---

## Compiler Pipeline

```
Source (.luau)
     │
     ▼
┌─────────────────────┐
│  Phase 1: Lexer     │  Tokenizes source into a stream of Tokens
│  (lexer.cpp)        │  Detects: identifiers, keywords, literals,
└────────┬────────────┘  operators, punctuation
         │
         ▼
┌─────────────────────┐
│  Phase 2: Parser    │  Builds an Abstract Syntax Tree (AST)
│  (parser.cpp)       │  from the token stream using recursive
└────────┬────────────┘  descent parsing
         │
         ▼
┌────────────────────────────┐
│  Phase 3: Semantic         │  Resolves names, checks types,
│  Analyzer (semantic.cpp)   │  enforces scoping rules, validates
└────────┬───────────────────┘  function signatures and struct fields
         │
         ▼
┌─────────────────────┐
│  Phase 4: IR Code   │  Generates a stack-based intermediate
│  Generator          │  representation (IR) instruction list
│  (codegen.cpp)      │
└─────────────────────┘
```

Each phase prints its output to the terminal so you can inspect every stage of compilation.

---

## Supported Language Features

### Types
| Type | Aliases |
|------|---------|
| `int` | `number` |
| `bool` | `boolean` |
| `string` | — |
| `void` | (for functions with no return value) |
| Custom struct types | declared with `type Name = { field: type, ... }` |

### Statements
- **Variable declarations**: `local x : int = 10`
- **Function declarations**: `local function f(a: int, b: bool): int ... end`
- **Assignment**: `x = expr`
- **Compound assignment**: `x += expr`, `x -= expr`
- **If / elseif / else**: `if cond then ... elseif cond then ... else ... end`
- **While loop**: `while cond do ... end`
- **For-in loop**: `for k, v in array do ... end`
- **Print**: `print(expr)`
- **Return**: `return expr`
- **Break**: `break`
- **Type declarations**: `type Player = { health: int, score: int }`

### Expressions
- Numeric literals, boolean literals (`true` / `false`), string literals
- Identifiers, binary operators (`+`, `-`, `*`, `/`, `%`, `==`, `~=`, `<`, `>`, `<=`, `>=`)
- Logical operators (`and`, `or`, `not`)
- Unary negation (`-`)
- Function calls: `f(a, b)`
- Member access: `p.health`
- Array literals: `{1, 2, 3}`
- Array indexing: `arr[i]`
- Struct literals: `{ health: 100, score: 0 }`

---

## Building the Compiler

### Prerequisites
- **C++17** compatible compiler (e.g., `g++`)
- **Make**

### Build

```bash
make
```

This compiles all `.cpp` source files and produces the `luauc` executable.

### Clean

```bash
make clean
```

---

## Usage

```bash
./luauc <file.luau>
```

**Example:**

```bash
./luauc full_user_example_correct.luau
```

The compiler will print output for all four phases:

```
Luau Subset Compiler  |  ABC Tech Embedded Systems

╔══════════════════════════════════════════╗
║  Phase 1: Lexical Analysis               ║
╚══════════════════════════════════════════╝
  [LOCAL        ]  'local'  (line 1)
  [IDENTIFIER   ]  'x'  (line 1)
  ...

╔══════════════════════════════════════════╗
║  Phase 2: Parsing (AST)                  ║
╚══════════════════════════════════════════╝
  Parse successful — 5 top-level statement(s)
  --- Abstract Syntax Tree (AST) ---
  ...

╔══════════════════════════════════════════╗
║  Phase 3: Semantic + Type Checking       ║
╚══════════════════════════════════════════╝
  All type checks passed

╔══════════════════════════════════════════╗
║  Phase 4: IR Code Generation             ║
╚══════════════════════════════════════════╝
  Generated 42 instruction(s):
  ...

Compilation successful.
```

---

## Web GUI

The project includes a browser-based playground powered by the **Monaco Editor** (the same editor used in VS Code).

### Starting the GUI Server

```bash
python server.py
```

Then open your browser at:

```
http://localhost:8080
```

The GUI lets you:
- Write Luau code in a syntax-highlighted Monaco editor
- Click **Compile Code** to run the compiler backend
- View full terminal output (tokens, AST, IR, errors) in the output panel

> **Note:** The server calls `luauc.exe` (Windows binary). On Linux/macOS, rebuild with `make` and update the subprocess path in `server.py` to `./luauc`.

---

## Example Programs

### Basic Types and Control Flow

```luau
local x : int = 42
local flag : bool = true

if x > 10 then
    print(x)
else
    print(flag)
end
```

### Structs and Functions

```luau
type Player = {
    health: int,
    score: int
}

local function take_damage(p: Player, amount: int): Player
    p.health -= amount
    return p
end

local p: Player = { health: 100, score: 0 }
local i: int = 0

while i < 3 do
    if p.health > 10 then
        p = take_damage(p, 20)
        print(p.health)
    else
        print("Dead")
    end
    i += 1
end
```

---

## Error Handling

The compiler produces precise, line-numbered error messages at each phase:

| Phase | Error Type | Example |
|-------|-----------|---------|
| Lexer | `[LEXER ERROR]` | Floating-point literals not supported |
| Parser | `[SYNTAX ERROR]` | Expected `:` for type annotation |
| Semantic | `[TYPE ERROR]` | Type mismatch: expected `int`, got `bool` |

**Example errors detected:**
- Undeclared variable usage
- Type mismatch in assignment or function call
- Arithmetic on boolean values
- Non-boolean condition in `if` or `while`
- Comparing values of mismatched types
- Using `not` on a non-boolean
- Missing type annotations
- Reassigning a variable with the wrong type

---

## Test Suite

Run the full automated test suite with:

```bash
make test-all
```

The suite covers 16 test cases validating both successful compilation and correct error detection:

| ID | Description |
|----|-------------|
| T01 | Demo program compiles successfully |
| T02 | Arithmetic expressions |
| T03 | Logical operators |
| T04 | Nested `if` inside `while` |
| T05 | Float literal rejected |
| T06 | Missing type annotation |
| T07 | Undeclared variable in expression |
| T08 | Undeclared variable in bare assignment |
| T09 | `int = bool` type mismatch |
| T10 | Arithmetic on boolean |
| T11 | `while` condition is `int` (not `bool`) |
| T12 | `if` condition is `int` (not `bool`) |
| T13 | Comparing `int` vs `bool` |
| T14 | Reassigning with wrong type |
| T15 | `and` applied to `int` operands |
| T16 | `not` applied to `int` |

---

## Dependencies

### C++ Compiler
- **Standard:** C++17
- **Compiler:** g++ (GCC) or any C++17-compliant compiler
- No external C++ libraries required

### GUI / Python Server
- **Python 3.x** (standard library only — `http.server`, `subprocess`, `json`)
- No additional pip packages required (`requirements.txt` is intentionally empty)

### Browser
- Internet connection required on first load to fetch the **Monaco Editor** and **Inter / Fira Code** fonts from CDN
- Falls back to a plain `<textarea>` editor when offline

---

## Authors

Developed as a Compiler Design project at **ABC Tech Embedded Systems**.

---

## License

This project is for academic/educational use. Refer to your institution's guidelines for redistribution.
