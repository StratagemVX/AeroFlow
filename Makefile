CC = gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
SOURCES = desktop/main.c desktop/airport.c
HEADERS = desktop/airport.h desktop/diagrams.h desktop/practice.h
RAYLIB ?= raylib
# Use an unpacked SDK when present, or the system raylib installation.
ifneq ($(wildcard $(RAYLIB)/lib/libraylib.a),)
INCLUDES = -I"$(RAYLIB)/include"
LIB = "$(RAYLIB)/lib/libraylib.a"
else
LIB = -lraylib
endif
ifeq ($(OS),Windows_NT)
EXT = .exe
PLATFORM = -mwindows -static -lopengl32 -lgdi32 -lwinmm -lm
else
PLATFORM = -lm -lpthread -ldl -lrt
endif
APP = AeroFlow$(EXT)
.PHONY: all run test
all: $(APP)
$(APP): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SOURCES) -o $@ $(LIB) $(PLATFORM)
run: $(APP)
	./$(APP)
test:
	$(CC) $(CFLAGS) desktop/tests/engine.c desktop/airport.c -o engine-test$(EXT)
	./engine-test$(EXT)
