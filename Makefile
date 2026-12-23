# Compiler and Flags
CC       := gcc
CFLAGS   := -std=c23 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -g3 -Og
CPPFLAGS := -Isrc -MMD -MP
LDFLAGS  :=
LDLIBS   :=

# Invasive bugs can often leave bacteria, let's sanitize it!
SANITIZE ?=
ifeq ($(SANITIZE),asan)
    SAN_FLAGS := -fsanitize=address -fno-omit-frame-pointer
else ifeq ($(SANITIZE),ubsan)
    SAN_FLAGS := -fsanitize=undefined -fno-omit-frame-pointer
else ifeq ($(SANITIZE),asan-ubsan)
    SAN_FLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer
else
    SAN_FLAGS :=
endif

# Coverage toggle (1 to enable, empty to disable)
COVERAGE ?=
ifeq ($(COVERAGE),1)
    COV_FLAGS := --coverage
else
    COV_FLAGS :=
endif

CFLAGS  += $(SAN_FLAGS) $(COV_FLAGS)
LDFLAGS += $(SAN_FLAGS) $(COV_FLAGS)

# Separate build/target paths when sanitizing or collecting coverage
SRC_DIR := src
ifeq ($(COVERAGE),1)
    OBJ_DIR := build/build-cov
    TARGET  := bin/app-cov
else ifeq ($(strip $(SANITIZE)),)
    OBJ_DIR := build
    TARGET  := bin/app
else
    OBJ_DIR := build/build-$(SANITIZE)
    TARGET  := bin/app-$(SANITIZE)
endif

# Automatically find all .c files in src/ and subdirectories
SRCS     := $(shell find $(SRC_DIR) -name '*.c')
OBJS     := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))
DEPS     := $(OBJS:.o=.d)

# Unit tests (Criterion). Criterion supplies main(), so main.o is left out of the link.
# bin/app -> bin/tests, bin/app-cov -> bin/tests-cov, bin/app-asan -> bin/tests-asan, ...
TEST_DIR     := tests
TEST_SRCS    := $(shell find $(TEST_DIR) -name '*.c')
TEST_OBJ_DIR := $(OBJ_DIR)/tests
TEST_OBJS    := $(patsubst $(TEST_DIR)/%.c, $(TEST_OBJ_DIR)/%.o, $(TEST_SRCS))
TEST_TARGET  := $(patsubst bin/app%,bin/tests%,$(TARGET))
DEPS         += $(TEST_OBJS:.o=.d)

# Default target
.PHONY: all clean run asan ubsan coverage coverage-html
all: $(TARGET)

asan:
	$(MAKE) SANITIZE=asan run

ubsan:
	$(MAKE) SANITIZE=ubsan run

# Coverage = the unit-test run. The report is always produced, then make still
# fails if any test failed (the test binary's exit status is preserved).
coverage:
	$(MAKE) COVERAGE=1 bin/tests-cov
	./bin/tests-cov; rc=$$?; gcovr -r . --filter $(SRC_DIR) $(OBJ_DIR); exit $$rc

coverage-html:
	$(MAKE) COVERAGE=1 bin/tests-cov
	@mkdir -p build/coverage-report
	./bin/tests-cov; rc=$$?; \
	gcovr -r . --filter $(SRC_DIR) --html-details build/coverage-report/index.html $(OBJ_DIR); \
	xdg-open build/coverage-report/index.html; exit $$rc

# Link the final executable
$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Link the unit-test runner (all of src/ except main.o, plus tests/)
$(TEST_TARGET): $(TEST_OBJS) $(filter-out $(OBJ_DIR)/main.o,$(OBJS))
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -lcriterion -o $@

# Compile .c files into .o files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TEST_OBJ_DIR)/%.o: $(TEST_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Run the program
run: all
	./$(TARGET)

# Remove build artifacts
clean:
	rm -rf build build-* bin

# Include automatically generated header dependencies
-include $(DEPS)