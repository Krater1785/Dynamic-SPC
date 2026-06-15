CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude
TARGET   := dsp
SRCS     := src/Graph.cpp src/DijkstraEngine.cpp src/main.cpp
OBJS     := $(SRCS:src/%.cpp=build/%.o)

.PHONY: all clean run

all: $(TARGET)

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@
	@echo "Build successful → ./$(TARGET)"

build:
	mkdir -p build

clean:
	rm -rf build $(TARGET)

run: all
	./$(TARGET)
