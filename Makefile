#todo: make to compile backtest for python binding

CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g
LDLIBS := -lgtest -lgtest_main -pthread

SRCS := tests.cpp backtest.cpp account.cpp strategy.cpp
HEADERS := $(wildcard *.hpp)

tests.exe: $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) $(LDLIBS) -o $@

test: tests.exe
	./tests.exe

clean:
	rm -f tests.exe

.PHONY: test clean