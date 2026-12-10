CC = gcc
CFLAGS = -Wall -Wextra -g

all: main

main: main.c config.c config.h cs3516sock_patched.h log.h log.c
	$(CC) $(CFLAGS) -o $@ main.c

%: %.c cs3516sock_patched.h
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f main received ROUTER_control.txt
