CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude

TARGET = minijudge
SRC = src/main.cpp src/compiler.cpp src/runner.cpp src/comparator.cpp src/config_loader.cpp

HEADERS = $(wildcard include/*.h)

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
	rm -rf judge_tmp

.PHONY: all clean
