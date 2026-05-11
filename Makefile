CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
TARGET   = luauc
SRCS     = main.cpp lexer.cpp parser.cpp semantic.cpp codegen.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

test-demo: $(TARGET)
	./$(TARGET) demo.luau

test-error: $(TARGET)
	./$(TARGET) type_error.luau || true

test-all: $(TARGET)
	@PASS=0; FAIL=0; \
	run() { \
	  out=$$(./$(TARGET) $$2 2>&1); code=$$?; \
	  if [ "$$code" -eq "$$3" ] && echo "$$out" | grep -q "$$4"; then \
	    echo "  PASS  $$1"; PASS=$$((PASS+1)); \
	  else \
	    echo "  FAIL  $$1"; FAIL=$$((FAIL+1)); \
	  fi; \
	}; \
	echo ""; \
	echo "=== Luau Compiler Test Suite ==="; \
	run "T01 demo program"            demo.luau              0 "Compilation successful"; \
	run "T02 arithmetic"              valid_arithmetic.luau  0 "Compilation successful"; \
	run "T03 logical operators"       valid_logical.luau     0 "Compilation successful"; \
	run "T04 nested if in while"      valid_nested_if.luau   0 "Compilation successful"; \
	run "T05 float literal rejected"  err_float.luau         1 "Floating-point"; \
	run "T06 missing type annotation" err_no_type.luau       1 "Expected ':'"; \
	run "T07 undeclared in expr"      err_no_local.luau      1 "Undeclared variable"; \
	run "T08 undeclared bare assign"  err_undeclared.luau    1 "Undeclared variable"; \
	run "T09 int = bool mismatch"     type_error.luau        1 "Type mismatch"; \
	run "T10 arithmetic on bool"      err_arith_bool.luau    1 "Arithmetic operator"; \
	run "T11 while cond is int"       err_while_int.luau     1 "While condition"; \
	run "T12 if cond is int"          err_if_int_cond.luau   1 "If condition"; \
	run "T13 compare int vs bool"     err_compare_mixed.luau 1 "Cannot compare"; \
	run "T14 reassign wrong type"     err_reassign.luau      1 "Type mismatch"; \
	run "T15 and on int operands"     err_logical_on_int.luau 1 "Logical"; \
	run "T16 not on int"              err_not_on_int.luau    1 "'not' requires"; \
	echo ""; \
	echo "================================"; \
	echo "  Results: $$PASS passed, $$FAIL failed"; \
	echo "================================"

clean:
	rm -f $(TARGET)
