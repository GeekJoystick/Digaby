rwildcard=$(wildcard $1$2) $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2))

TARGET := Digaby.exe
SRC := src
SOURCES := $(call rwildcard,$(SRC)/,*.c)
BUILD_DIR := obj
CC := gcc

ERROR_FLAGS = #-Wall -Wextra -pedantic -Wcast-align -Wcast-qual -Wdisabled-optimization -Wformat=2 -Winit-self -Wlogical-op -Wmissing-include-dirs -Wredundant-decls -Wshadow -Wstrict-overflow=5 -Wundef -Wno-unused -Wno-variadic-macros -Wno-parentheses -fdiagnostics-show-option

SRC_CFLAGS := -pedantic -static -static-libgcc -static-libstdc++ -Isrc/.. -O2 -mwindows
TARGET_DIR := bin
INCDIRS := external/include
TGT_LDLIBS := -lSDL3 -lSDL3_mixer
TGT_LDFLAGS = -Lexternal/lib -static -static-libgcc -static-libstdc++ -O2 -mwindows

OUTPUT_DIR = $(abspath $(TARGET_DIR))
export OUTPUT_DIR

all:

files:
	cp "./external/files/." bin -a

run: all
	cd bin; ./$(TARGET)

gdb: all
	cd bin; gdb ./$(TARGET)

clean:
	rm -rf bin/$(TARGET) obj

deps:
	$(foreach DEP,$(shell ldd bin/$(TARGET) | grep '=>' | awk '{print $$3}'),cp "$(DEP)" bin -a;)