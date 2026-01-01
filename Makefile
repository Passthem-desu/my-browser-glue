CXX         := g++
CXXFLAGS    := -Iinclude -Wall -std=c++20
LDFLAGS		:= -municode -mwindows -lwininet
SRC_DIR     := src
OBJ_DIR     := obj
TARGET      := glue_browser

SRCS        := $(wildcard $(SRC_DIR)/*.cpp)
OBJS		:= $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

generate: Makefile
	rm compile_commands.json
	compiledb make

.PHONY: all clean generate
