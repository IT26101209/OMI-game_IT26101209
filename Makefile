
CC = gcc

# Flags: warnings ON, C11 standard, headers in include/
CFLAGS = -Wall -Wextra -std=c11 -Iinclude

# All source files in src/
SOURCES = $(wildcard src/*.c)

# Object files (.c to .o)
OBJECTS = $(SOURCES:.c=.o)

# Final program name
TARGET = omi

# Default: what runs when you type 'make'
all: $(TARGET)

# Link all object files into the final program
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

# Wipe all build artifacts
clean:
	rm -f $(OBJECTS) $(TARGET)

# Build then launch the game
run: all
	./$(TARGET)


$(OBJECTS): include/card.h include/game.h
