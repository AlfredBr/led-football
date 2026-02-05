# Makefile for LED Handheld Football
#
# Usage:
#   make              - Build for current platform (auto-detect)
#   make windows      - Build for Windows (MinGW)
#   make macos        - Build for macOS
#   make linux        - Build for Linux
#   make clean        - Remove built files
#
# Requirements:
#   - GCC or Clang
#   - raylib installed (headers in include path, library in lib path)
#
# If raylib is installed in a custom location, set RAYLIB_PATH:
#   make RAYLIB_PATH=/path/to/raylib

CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99 -O2
TARGET = led_football

SOURCES = main.c game.c render.c sound.c
HEADERS = game.h render.h sound.h
OBJECTS = $(SOURCES:.c=.o)

# Detect OS
UNAME_S := $(shell uname -s 2>/dev/null || echo Windows)

# raylib path (override with RAYLIB_PATH=/path/to/raylib)
ifdef RAYLIB_PATH
    CFLAGS += -I$(RAYLIB_PATH)/include
    LDFLAGS += -L$(RAYLIB_PATH)/lib
endif

# Platform-specific settings
ifeq ($(UNAME_S),Darwin)
    # macOS
    LDFLAGS += -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio -framework AudioToolbox
    TARGET := led_football
else ifeq ($(UNAME_S),Linux)
    # Linux
    LDFLAGS += -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    TARGET := led_football
else
    # Windows (MinGW)
    LDFLAGS += -lraylib -lopengl32 -lgdi32 -lwinmm
    TARGET := led_football.exe
    # Static linking for Windows distribution
    LDFLAGS += -static
endif

# Default target
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Platform-specific targets
windows:
	$(MAKE) CC=gcc LDFLAGS="-lraylib -lopengl32 -lgdi32 -lwinmm -static" TARGET=led_football.exe

macos:
	$(MAKE) CC=clang LDFLAGS="-lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio -framework AudioToolbox" TARGET=led_football

linux:
	$(MAKE) CC=gcc LDFLAGS="-lraylib -lGL -lm -lpthread -ldl -lrt -lX11" TARGET=led_football

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Clean
clean:
	rm -f $(OBJECTS) $(TARGET) led_football led_football.exe

.PHONY: all clean windows macos linux debug
