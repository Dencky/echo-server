CC = gcc
CFLAGS = -std=c11 -D_GNU_SOURCE -Wall -Wextra -pedantic -g -MMD -MP -fsanitize=address,undefined

DIR = ./src/

app: main.o server.o net.o conn.o
	$(CC) $(CFLAGS) -o $@ $^

%.o: $(DIR)%.c
	$(CC) $(CFLAGS) -c $< -o $@

test_net: tests/test_net.c net.o
	$(CC) $(CFLAGS) -I$(DIR) -o $@ $^

.PHONY: test clean
test: app test_net
	./test_net
	sh tests/test_cli.sh

clean:
	rm -f *.o *.d app test_net

-include $(wildcard *.d)
