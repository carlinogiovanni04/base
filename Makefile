CC = clang
SRC = examples/example.c src/renderer.c src/arena.c src/platform/linux/linux_input.c src/platform/linux/linux_memory.c src/platform/linux/linux_renderer.c src/string8.c
OUT = bin_linux/example

all:
	@mkdir -p bin_linux
	$(CC) $(SRC) -Iinclude -o $(OUT) -lSDL3 -lSDL3_ttf
