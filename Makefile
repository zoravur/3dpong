BREW_PREFIX := $(shell brew --prefix raylib)

CC := clang
CFLAGS := -I$(BREW_PREFIX)/include -I3dpong -Iinclude/3dpong -Iinclude -Wall -Wextra -Wno-unused-parameter -O2 -g
LDFLAGS := -L$(BREW_PREFIX)/lib -lraylib \
           -framework CoreVideo -framework IOKit -framework Cocoa \
           -framework GLUT -framework OpenGL
FRAMEWORKS = -framework AudioToolbox -framework CoreAudio -framework CoreFoundation

SRC := $(wildcard 3dpong/*.c)
OBJ := $(SRC:3dpong/%.c=build/%.o)
BIN := build/3dpong

.PHONY: all clean run

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $^ -o $@ $(LDFLAGS) $(FRAMEWORKS)

build/%.o: 3dpong/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

run: $(BIN)
	./$(BIN)

clean:
	rm -rf build $(BIN)
