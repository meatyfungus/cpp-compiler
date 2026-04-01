CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET = ccompiler
SRC = src/main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $<

test: $(TARGET) test.c
	./$(TARGET) test.c -o test.s
	gcc -o test_prog test.s
	./test_prog; echo "Exit code: $$?"

clean:
	rm -f $(TARGET) *.s test_prog

.PHONY: all test clean
