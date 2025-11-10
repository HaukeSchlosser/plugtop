PROJECT_NAME  = plugtop

CC        = gcc
CFLAGS    = -Wall -O2
INCLUDES  = -Iincludes
LDFLAGS   = -lsystemd

SRC_DIR   = src
BUILD_DIR = build
TARGET    = $(BUILD_DIR)/lib$(PROJECT_NAME)

SRC = \
	$(SRC_DIR)/plugtop.c \
	$(SRC_DIR)/demo.c

.PHONY: all clean run
		
all: $(TARGET)

$(TARGET): $(SRC) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $(SRC) $(LDFLAGS)
	@echo "Built $@"

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf "$(BUILD_DIR)"
	@echo "Cleaned build files"

run: $(TARGET)
	$(TARGET)