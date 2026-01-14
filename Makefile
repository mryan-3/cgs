CC = g++
CFLAGS = -Wall -Wextra -std=c++11 -I./include -I/usr/local/include -I/opt/homebrew/include
LDFLAGS = -L/usr/local/lib -L/opt/homebrew/lib

# Detect OS
ifeq ($(OS),Windows_NT)
	# Windows (MinGW/Git Bash)
	LDFLAGS += -lglfw3 -lopengl32 -lgdi32 -luser32 -lkernel32
	TARGET_EXT = .exe
	CLEAN_CMD = rm -rf
else
	UNAME_S := $(shell uname -s)
	ifeq ($(UNAME_S),Darwin)
		# MacOS
		LDFLAGS += -lglfw -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
		TARGET_EXT = 
		CLEAN_CMD = rm -rf
	else
		# Linux
		LDFLAGS += -lglfw -lGL -ldl -lpthread
		TARGET_EXT = 
		CLEAN_CMD = rm -rf
	endif
endif

SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SOURCES)) $(OBJ_DIR)/glad.o
TARGET = $(BIN_DIR)/solar_system$(TARGET_EXT)

all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BIN_DIR)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/glad.o: $(SRC_DIR)/glad.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	$(CLEAN_CMD) $(OBJ_DIR) $(BIN_DIR)

run: all
	./$(TARGET)

.PHONY: all clean run
