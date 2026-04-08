CXX = g++
CXXFLAGS = -I include -std=c++17

SRCS = src/main.cpp \
       src/lexer/lexer.cpp \
       src/parser/parser.cpp \
       src/vichislyator/vichislyator.cpp \
       src/proisvonaja/proisvonaja.cpp \
       src/ast_print/ast_print.cpp

LIB_SRCS = src/lexer/lexer.cpp \
           src/parser/parser.cpp \
           src/vichislyator/vichislyator.cpp \
           src/proisvonaja/proisvonaja.cpp \
           src/ast_print/ast_print.cpp

TEST_SRCS = tests/unit/test_main.cpp \
            tests/unit/test_lab3.cpp

all: calc

calc: $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o calc

test: $(LIB_SRCS) $(TEST_SRCS)
	$(CXX) $(CXXFLAGS) $(LIB_SRCS) $(TEST_SRCS) -o tests/unit_tests.exe -static-libgcc -static-libstdc++
	cmd /c tests\unit_tests.exe

.PHONY: all calc test
