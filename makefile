# Compiler and Flags
CC       := gcc
CFLAGS   := -Wall -Wextra -std=c11 -g
CPPFLAGS := -Isrc -MMD -MP
LDFLAGS  := 
LDLIBS   := 

# Directories and Target
TARGET   := bin/app
SRC_DIR  := src
OBJ_DIR  := build

# Automatically find all .c files in src/ and subdirectories
SRCS     := $(shell find $(SRC_DIR) -name '*.c')
OBJS     := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))
DEPS     := $(OBJS:.o=.d)

# Default target
.PHONY: all clean run
all: $(TARGET)

# Link the final executable
$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Compile .c files into .o files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Run the program
run: all
	./$(TARGET)

# Remove build artifacts
clean:
	rm -rf $(OBJ_DIR) $(dir $(TARGET))

# Include automatically generated header dependencies
-include $(DEPS)