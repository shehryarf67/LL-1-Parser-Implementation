CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -O2
TARGET = ll1_parser
SRC_DIR = src
SOURCES = $(SRC_DIR)/main.cpp $(SRC_DIR)/grammar.cpp $(SRC_DIR)/first_follow.cpp $(SRC_DIR)/parser.cpp $(SRC_DIR)/stack.cpp $(SRC_DIR)/tree.cpp $(SRC_DIR)/error_handler.cpp
OBJECTS = $(SOURCES:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all run clean
