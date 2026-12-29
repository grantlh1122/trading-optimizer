#todo: make to compile backtest for python binding

CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g
LDLIBS := -lgtest -lgtest_main -pthread

SRCS := tests.cpp backtest.cpp account.cpp strategy.cpp
HEADERS := $(wildcard *.hpp)

PYTHON := .venv/bin/python
EXT_SUFFIX := $(shell $(PYTHON) -c "import sysconfig; print(sysconfig.get_config_var('EXT_SUFFIX'))")
PY_INCLUDES := $(shell $(PYTHON) -m pybind11 --includes)

MODULE := market_module$(EXT_SUFFIX)
MODULE_SRCS := binding.cpp backtest.cpp account.cpp strategy.cpp
MODULE_FLAGS := -std=c++17 -O3 -Wall -shared -fPIC

tests.exe: $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) $(LDLIBS) -o $@

$(MODULE): $(MODULE_SRCS) $(HEADERS)
	$(CXX) $(MODULE_FLAGS) $(PY_INCLUDES) $(MODULE_SRCS) -o $@

module: $(MODULE)

test: tests.exe
	./tests.exe

clean:
	rm -f tests.exe $(MODULE)

.PHONY: test clean module