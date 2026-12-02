CC = gcc
CFLAGS = -Wall -Wextra -g
all: parser_demo
parser_demo: parser_demo.c config.c config.h
	$(CC) $(CFLAGS) -o $@ parser_demo.c config.c
clean:
	rm -f parser_demo
