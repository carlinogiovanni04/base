CC = gcc
CFLAGS = -Wall -Wextra -Werror


all:
	$(CC) examples/example.c $(CFLAGS) -Iinclude/ -o bin/example

run:
	$(CC) examples/example.c $(CFLAGS) -Iinclude/ -o bin/example && ./bin/example	

clean:
	rm bin/example
